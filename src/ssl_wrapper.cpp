#include "ssl_wrapper.h"
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <cstring>
#include <stdexcept>
#include <iostream>
#include <cerrno>
#include <fcntl.h>
#include <sys/select.h>

namespace websocket {

SSLWrapper::SSLWrapper() : ssl_ctx_(nullptr), ssl_(nullptr), socket_fd_(-1), connected_(false) {
}

SSLWrapper::~SSLWrapper() {
  Close();
}

bool SSLWrapper::Initialize() {
  SSL_library_init();
  SSL_load_error_strings();
  OpenSSL_add_all_algorithms();
  
  ssl_ctx_ = SSL_CTX_new(TLS_client_method());
  if (!ssl_ctx_) {
    return false;
  }
  
  SSL_CTX_set_options(static_cast<SSL_CTX*>(ssl_ctx_), SSL_OP_NO_SSLv2 | SSL_OP_NO_SSLv3);
  
  // For development: disable certificate verification
  // In production, proper certificate verification should be enabled
  SSL_CTX_set_verify(static_cast<SSL_CTX*>(ssl_ctx_), SSL_VERIFY_NONE, nullptr);
  
  return true;
}

bool SSLWrapper::CreateSocket(const std::string& host, int port) {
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
  
  return socket_fd_ != -1;
}

bool SSLWrapper::Connect(const std::string& host, int port) {
  if (!CreateSocket(host, port)) {
    return false;
  }
  
  ssl_ = SSL_new(static_cast<SSL_CTX*>(ssl_ctx_));
  if (!ssl_) {
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  
  SSL_set_fd(static_cast<SSL*>(ssl_), socket_fd_);
  
  // Set SNI (Server Name Indication) for TLS
  SSL_set_tlsext_host_name(static_cast<SSL*>(ssl_), host.c_str());
  
  int ret = SSL_connect(static_cast<SSL*>(ssl_));
  if (ret <= 0) {
    SSL_free(static_cast<SSL*>(ssl_));
    ssl_ = nullptr;
    close(socket_fd_);
    socket_fd_ = -1;
    return false;
  }
  
  connected_ = true;
  return true;
}

ssize_t SSLWrapper::Send(const void* data, size_t len) {
  if (!connected_ || !ssl_) {
    return -1;
  }
  
  return SSL_write(static_cast<SSL*>(ssl_), data, len);
}

ssize_t SSLWrapper::Recv(void* buffer, size_t len) {
  if (!connected_ || !ssl_) {
    return -1;
  }
  
  // Check if there's pending data in SSL buffer first
  int pending = SSL_pending(static_cast<SSL*>(ssl_));
  if (pending > 0) {
    // There's data available in SSL buffer, read it
    size_t to_read = (pending < static_cast<int>(len)) ? pending : len;
    int result = SSL_read(static_cast<SSL*>(ssl_), buffer, to_read);
    if (result == 0) {
      // Connection closed by peer
      connected_ = false;
      return -1;
    }
    if (result < 0) {
      int ssl_error = SSL_get_error(static_cast<SSL*>(ssl_), result);
      if (ssl_error == SSL_ERROR_WANT_READ || ssl_error == SSL_ERROR_WANT_WRITE) {
        // Shouldn't happen when we have pending data, but handle it
        return 0;
      }
      // Real error
      connected_ = false;
      return -1;
    }
    return result;
  }
  
  // No pending data - try to read (non-blocking) to allow SSL to read from socket
  // Make socket non-blocking temporarily
  int flags = fcntl(socket_fd_, F_GETFL, 0);
  fcntl(socket_fd_, F_SETFL, flags | O_NONBLOCK);
  
  int result = SSL_read(static_cast<SSL*>(ssl_), buffer, len);
  
  // Restore blocking mode immediately
  fcntl(socket_fd_, F_SETFL, flags);
  
  if (result > 0) {
    // Successfully read data
    return result;
  }
  
  if (result == 0) {
    // Connection closed by peer
    connected_ = false;
    return -1;
  }
  
  // result < 0 - check the error
  int ssl_error = SSL_get_error(static_cast<SSL*>(ssl_), result);
  if (ssl_error == SSL_ERROR_WANT_READ || ssl_error == SSL_ERROR_WANT_WRITE) {
    // No data available - this is normal, not an error
    return 0;
  }
  
  // Real SSL error
  connected_ = false;
  return -1;
}

void SSLWrapper::Close() {
  if (ssl_) {
    SSL_shutdown(static_cast<SSL*>(ssl_));
    SSL_free(static_cast<SSL*>(ssl_));
    ssl_ = nullptr;
  }
  
  if (socket_fd_ != -1) {
    close(socket_fd_);
    socket_fd_ = -1;
  }
  
  connected_ = false;
  
  if (ssl_ctx_) {
    SSL_CTX_free(static_cast<SSL_CTX*>(ssl_ctx_));
    ssl_ctx_ = nullptr;
  }
}

} // namespace websocket

