#ifndef WEBSOCKET_CLIENT_H
#define WEBSOCKET_CLIENT_H

#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace websocket {

class SSLWrapper;

class WebSocketClient {
public:
  enum class MessageType {
    Text,
    Binary
  };
  
  using MessageCallback = std::function<void(const std::string&)>;
  using BinaryCallback = std::function<void(const std::vector<uint8_t>&)>;
  using ErrorCallback = std::function<void(const std::string&)>;
  
  WebSocketClient();
  ~WebSocketClient();
  
  // Connect to WebSocket server
  bool Connect(const std::string& url);
  
  // Send text message
  bool SendText(const std::string& message);
  
  // Send binary message
  bool SendBinary(const std::vector<uint8_t>& data);
  
  // Receive message (blocking)
  bool ReceiveMessage(std::string& message);
  bool ReceiveBinary(std::vector<uint8_t>& data);
  
  // Check if connected
  bool IsConnected() const { return connected_; }
  
  // Close connection
  void Close();
  
  // Set callbacks
  void SetMessageCallback(MessageCallback callback) { message_callback_ = callback; }
  void SetBinaryCallback(BinaryCallback callback) { binary_callback_ = callback; }
  void SetErrorCallback(ErrorCallback callback) { error_callback_ = callback; }
  
private:
  bool PerformHandshake(const std::string& host, const std::string& path, int port, bool secure);
  bool SendRaw(const std::vector<uint8_t>& data);
  ssize_t RecvRaw(void* buffer, size_t len);
  void HandleError(const std::string& error);
  
  std::unique_ptr<SSLWrapper> ssl_wrapper_;
  int socket_fd_;
  bool connected_;
  bool secure_;
  std::string host_;
  int port_;
  
  MessageCallback message_callback_;
  BinaryCallback binary_callback_;
  ErrorCallback error_callback_;
};

} // namespace websocket

#endif // WEBSOCKET_CLIENT_H

