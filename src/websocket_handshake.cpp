#include "websocket_handshake.h"
#include "utils.h"
#include <sstream>

namespace websocket {

std::string WebSocketHandshake::client_key_;

std::string WebSocketHandshake::GenerateRequest(const std::string& host, const std::string& path, int port) {
  client_key_ = GenerateWebSocketKey();
  
  std::ostringstream request;
  request << "GET " << path << " HTTP/1.1\r\n";
  request << "Host: " << host;
  if ((port != 80 && port != 443)) {
    request << ":" << port;
  }
  request << "\r\n";
  request << "Upgrade: websocket\r\n";
  request << "Connection: Upgrade\r\n";
  request << "Sec-WebSocket-Key: " << client_key_ << "\r\n";
  request << "Sec-WebSocket-Version: 13\r\n";
  request << "\r\n";
  
  return request.str();
}

bool WebSocketHandshake::ParseResponse(const std::string& response, std::string& accept_key) {
  // Check for HTTP/1.1 101 Switching Protocols
  if (response.find("HTTP/1.1 101") == std::string::npos &&
      response.find("HTTP/1.0 101") == std::string::npos) {
    return false;
  }
  
  // Extract Sec-WebSocket-Accept header (case-insensitive)
  std::string response_lower = ToLower(response);
  size_t accept_pos = response_lower.find("sec-websocket-accept:");
  if (accept_pos == std::string::npos) {
    return false;
  }
  
  // Find the actual position in the original response
  size_t actual_pos = response.find("Sec-WebSocket-Accept:");
  if (actual_pos == std::string::npos) {
    // Try case variations
    actual_pos = response.find("sec-websocket-accept:");
    if (actual_pos == std::string::npos) {
      actual_pos = response.find("SEC-WEBSOCKET-ACCEPT:");
    }
  }
  
  if (actual_pos == std::string::npos) {
    return false;
  }
  
  // Skip the header name and colon, find the value
  size_t value_start = response.find(':', actual_pos);
  if (value_start == std::string::npos) {
    return false;
  }
  value_start++; // Skip the colon
  
  // Skip whitespace after colon
  while (value_start < response.length() && 
         (response[value_start] == ' ' || response[value_start] == '\t')) {
    value_start++;
  }
  
  size_t value_end = response.find("\r\n", value_start);
  if (value_end == std::string::npos) {
    return false;
  }
  
  accept_key = Trim(response.substr(value_start, value_end - value_start));
  return true;
}

std::string WebSocketHandshake::GenerateAcceptKey(const std::string& client_key) {
  const std::string magic_string = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
  std::string combined = client_key + magic_string;
  
  std::vector<uint8_t> hash = SHA1(combined);
  return Base64Encode(hash);
}

} // namespace websocket

