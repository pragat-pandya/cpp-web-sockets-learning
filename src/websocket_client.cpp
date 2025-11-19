#include "websocket_client.h"
#include "websocket_handshake.h"
#include "websocket_frame.h"
#include "ssl_wrapper.h"
#include "utils.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <cstring>
#include <iostream>
#include <fcntl.h>
#include <cerrno>
#include <openssl/ssl.h>

namespace websocket {

WebSocketClient::WebSocketClient() 
  : socket_fd_(-1), connected_(false), secure_(false), port_(0) {
}

WebSocketClient::~WebSocketClient() {
  Close();
}

bool WebSocketClient::Connect(const std::string& url) {
  std::string protocol, host, path;
  int port;
  
  if (!ParseURL(url, protocol, host, path, port)) {
    HandleError("Failed to parse URL");
    return false;
  }
  
  secure_ = (protocol == "wss");
  host_ = host;
  port_ = port;
  
  // Perform handshake
  if (!PerformHandshake(host, path, port, secure_)) {
    HandleError("Handshake failed");
    return false;
  }
  
  connected_ = true;
  return true;
}

bool WebSocketClient::PerformHandshake(const std::string& host, const std::string& path, int port, bool secure) {
  if (secure) {
    ssl_wrapper_ = std::make_unique<SSLWrapper>();
    if (!ssl_wrapper_->Initialize()) {
      #ifdef DEBUG
      std::cerr << "SSL initialization failed\n";
      #endif
      return false;
    }
    if (!ssl_wrapper_->Connect(host, port)) {
      #ifdef DEBUG
      std::cerr << "SSL connection failed\n";
      #endif
      return false;
    }
    #ifdef DEBUG
    std::cerr << "SSL connection established\n";
    #endif
  } else {
    // Create TCP socket
    struct addrinfo hints, *result, *rp;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    
    std::string port_str = std::to_string(port);
    int ret = getaddrinfo(host.c_str(), port_str.c_str(), &hints, &result);
    if (ret != 0) {
      return false;
    }
    
    for (rp = result; rp != nullptr; rp = rp->ai_next) {
      socket_fd_ = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
      if (socket_fd_ == -1) {
        continue;
      }
      
      if (connect(socket_fd_, rp->ai_addr, rp->ai_addrlen) != -1) {
        break;
      }
      
      close(socket_fd_);
      socket_fd_ = -1;
    }
    
    freeaddrinfo(result);
    
    if (socket_fd_ == -1) {
      return false;
    }
  }
  
  // Send handshake request
  std::string request = WebSocketHandshake::GenerateRequest(host, path, port);
  std::vector<uint8_t> request_bytes(request.begin(), request.end());
  
  if (!SendRaw(request_bytes)) {
    if (!secure) {
      close(socket_fd_);
      socket_fd_ = -1;
    }
    return false;
  }
  
  // Receive handshake response (use blocking mode for handshake)
  char buffer[4096];
  
  // Read until we get the full HTTP response (ends with \r\n\r\n)
  std::string response;
  size_t total_bytes = 0;
  const size_t max_response_size = 8192; // Limit response size
  
  // For handshake, use blocking recv
  while (total_bytes < max_response_size) {
    ssize_t n;
    if (secure && ssl_wrapper_) {
      // For SSL, use blocking read during handshake
      n = SSL_read(static_cast<SSL*>(ssl_wrapper_->GetSSL()), buffer, sizeof(buffer));
    } else {
      // For non-SSL, use blocking recv
      n = recv(socket_fd_, buffer, sizeof(buffer), 0);
    }
    
    if (n <= 0) {
      // Error or connection closed
      if (!secure) {
        close(socket_fd_);
        socket_fd_ = -1;
      }
      return false;
    }
    
    response.append(buffer, n);
    total_bytes += n;
    
    // Check if we have the complete HTTP response
    size_t header_end = response.find("\r\n\r\n");
    if (header_end != std::string::npos) {
      // We have the complete headers, but might have body data
      // For WebSocket handshake, we only need headers
      response = response.substr(0, header_end + 4);
      break;
    }
  }
  
  if (total_bytes >= max_response_size) {
    // Response too large or malformed
    if (!secure) {
      close(socket_fd_);
      socket_fd_ = -1;
    }
    return false;
  }
  
  // Parse response
  std::string accept_key;
  if (!WebSocketHandshake::ParseResponse(response, accept_key)) {
    if (!secure) {
      close(socket_fd_);
      socket_fd_ = -1;
    }
    return false;
  }
  
  // Verify accept key
  std::string client_key = WebSocketHandshake::GetClientKey();
  std::string expected_accept = WebSocketHandshake::GenerateAcceptKey(client_key);
  if (accept_key != expected_accept) {
    if (!secure) {
      close(socket_fd_);
      socket_fd_ = -1;
    }
    return false;
  }
  
  return true;
}

bool WebSocketClient::SendText(const std::string& message) {
  if (!connected_) {
    return false;
  }
  
  std::vector<uint8_t> frame = WebSocketFrameParser::Build(message, true);
  bool result = SendRaw(frame);
  // Don't set connected_ to false on send failure - let it retry or handle gracefully
  return result;
}

bool WebSocketClient::SendBinary(const std::vector<uint8_t>& data) {
  if (!connected_) {
    return false;
  }
  
  std::vector<uint8_t> frame = WebSocketFrameParser::Build(data, true);
  return SendRaw(frame);
}

bool WebSocketClient::ReceiveMessage(std::string& message) {
  if (!connected_) {
    return false;
  }
  
  // Read frame header (at least 2 bytes)
  uint8_t header[14]; // Maximum header size
  ssize_t header_bytes = RecvRaw(header, 2);
  if (header_bytes < 0) {
    // Error occurred - connection is closed or broken
    connected_ = false;
    return false;
  }
  if (header_bytes == 0) {
    // No data available - this is normal, not an error
    return false;
  }
  if (header_bytes != 2) {
    // Partial header - this shouldn't happen, but handle it
    return false;
  }
  
  // Determine full header size
  uint8_t payload_len = header[1] & 0x7F;
  size_t header_size = 2;
  
  if (payload_len == 126) {
    header_size = 4;
  } else if (payload_len == 127) {
    header_size = 10;
  }
  
  bool masked = (header[1] & 0x80) != 0;
  if (masked) {
    header_size += 4;
  }
  
  // Read remaining header bytes
  if (header_size > 2) {
    ssize_t remaining = RecvRaw(header + 2, header_size - 2);
    if (remaining < 0) {
      // Error occurred - don't mark as disconnected yet, might be temporary
      return false;
    }
    if (remaining == 0 || remaining != static_cast<ssize_t>(header_size - 2)) {
      // No data or partial read - wait for more data
      return false;
    }
  }
  
  // Determine payload length
  uint64_t payload_length = payload_len;
  if (payload_len == 126) {
    payload_length = (static_cast<uint64_t>(header[2]) << 8) | header[3];
  } else if (payload_len == 127) {
    payload_length = 0;
    for (int i = 0; i < 8; i++) {
      payload_length = (payload_length << 8) | header[2 + i];
    }
  }
  
  // Read payload
  std::vector<uint8_t> payload(payload_length);
  if (payload_length > 0) {
    ssize_t bytes_read = RecvRaw(payload.data(), payload_length);
    if (bytes_read < 0) {
      // Error occurred - don't mark as disconnected yet
      return false;
    }
    if (bytes_read == 0 || bytes_read != static_cast<ssize_t>(payload_length)) {
      // No data or partial read - wait for more data
      return false;
    }
  }
  
  // Reconstruct frame for parsing
  std::vector<uint8_t> frame_data(header, header + header_size);
  frame_data.insert(frame_data.end(), payload.begin(), payload.end());
  
  WebSocketFrame frame;
  if (!WebSocketFrameParser::Parse(frame_data, frame)) {
    return false;
  }
  
  // Handle different opcodes
  if (frame.opcode == FrameOpcode::Close) {
    // Server sent close frame - mark as disconnected but don't close yet
    // Let the main loop handle the disconnection
    connected_ = false;
    return false;
  } else if (frame.opcode == FrameOpcode::Ping) {
    // Send pong
    std::vector<uint8_t> pong = WebSocketFrameParser::BuildPongFrame();
    SendRaw(pong);
    // Recursively get next message (but limit recursion depth)
    static int ping_depth = 0;
    if (ping_depth < 10) {
      ping_depth++;
      bool result = ReceiveMessage(message);
      ping_depth--;
      return result;
    }
    return false;
  } else if (frame.opcode == FrameOpcode::Text) {
    message = std::string(frame.payload.begin(), frame.payload.end());
    return true;
  } else if (frame.opcode == FrameOpcode::Binary) {
    // For binary, we'll return it as a string representation
    message = std::string(frame.payload.begin(), frame.payload.end());
    return true;
  }
  
  // Unknown opcode - ignore but don't disconnect
  return false;
}

bool WebSocketClient::ReceiveBinary(std::vector<uint8_t>& data) {
  std::string message;
  if (!ReceiveMessage(message)) {
    return false;
  }
  
  data.assign(message.begin(), message.end());
  return true;
}

bool WebSocketClient::SendRaw(const std::vector<uint8_t>& data) {
  // Note: Don't check connected_ here because SendRaw is used during handshake
  // when connected_ is not yet set. The callers (SendText, SendBinary) check connected_.
  
  if (secure_ && ssl_wrapper_) {
    ssize_t sent = ssl_wrapper_->Send(data.data(), data.size());
    if (sent < 0) {
      // Send error - but don't immediately mark as disconnected
      // Let the receive side detect connection issues
      return false;
    }
    if (sent != static_cast<ssize_t>(data.size())) {
      // Partial send - this shouldn't happen in blocking mode, but handle it
      return false;
    }
    return true;
  } else {
    ssize_t sent = send(socket_fd_, data.data(), data.size(), 0);
    if (sent < 0) {
      // Send error - but don't immediately mark as disconnected
      // Let the receive side detect connection issues
      return false;
    }
    if (sent != static_cast<ssize_t>(data.size())) {
      // Partial send - this shouldn't happen in blocking mode, but handle it
      return false;
    }
    return true;
  }
}

ssize_t WebSocketClient::RecvRaw(void* buffer, size_t len) {
  if (secure_ && ssl_wrapper_) {
    // SSL wrapper handles non-blocking internally
    return ssl_wrapper_->Recv(buffer, len);
  } else {
    // For non-SSL, make socket non-blocking temporarily
    int flags = fcntl(socket_fd_, F_GETFL, 0);
    fcntl(socket_fd_, F_SETFL, flags | O_NONBLOCK);
    
    ssize_t result = recv(socket_fd_, buffer, len, 0);
    
    // Restore blocking mode
    fcntl(socket_fd_, F_SETFL, flags);
    
    if (result < 0) {
      if (errno == EAGAIN || errno == EWOULDBLOCK) {
        return 0; // No data available
      }
      return -1; // Error
    }
    
    return result;
  }
}

void WebSocketClient::Close() {
  if (connected_) {
    // Send close frame
    std::vector<uint8_t> close_frame = WebSocketFrameParser::BuildCloseFrame(1000, "Normal closure");
    SendRaw(close_frame);
  }
  
  if (secure_ && ssl_wrapper_) {
    ssl_wrapper_->Close();
    ssl_wrapper_.reset();
  } else if (socket_fd_ != -1) {
    close(socket_fd_);
    socket_fd_ = -1;
  }
  
  connected_ = false;
}

void WebSocketClient::HandleError(const std::string& error) {
  if (error_callback_) {
    error_callback_(error);
  }
}

} // namespace websocket

