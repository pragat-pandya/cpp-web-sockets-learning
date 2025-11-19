#ifndef WEBSOCKET_HANDSHAKE_H
#define WEBSOCKET_HANDSHAKE_H

#include <string>

namespace websocket {

class WebSocketHandshake {
public:
  // Generate WebSocket upgrade request
  static std::string GenerateRequest(const std::string& host, const std::string& path, int port);
  
  // Parse WebSocket upgrade response
  static bool ParseResponse(const std::string& response, std::string& accept_key);
  
  // Generate expected accept key from client key
  static std::string GenerateAcceptKey(const std::string& client_key);
  
  // Get the last generated client key
  static std::string GetClientKey() { return client_key_; }
  
private:
  static std::string client_key_;
};

} // namespace websocket

#endif // WEBSOCKET_HANDSHAKE_H

