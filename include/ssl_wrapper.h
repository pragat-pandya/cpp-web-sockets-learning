#ifndef SSL_WRAPPER_H
#define SSL_WRAPPER_H

#include <string>
#include <vector>
#include <cstdint>

namespace websocket {

class SSLWrapper {
public:
  SSLWrapper();
  ~SSLWrapper();
  
  // Initialize SSL context
  bool Initialize();
  
  // Create SSL connection
  bool Connect(const std::string& host, int port);
  
  // Send data
  ssize_t Send(const void* data, size_t len);
  
  // Receive data
  ssize_t Recv(void* buffer, size_t len);
  
  // Close connection
  void Close();
  
  // Check if connected
  bool IsConnected() const { return connected_; }
  
  // Get file descriptor
  int GetFD() const { return socket_fd_; }
  
  // Get SSL object (for direct access during handshake)
  void* GetSSL() const { return ssl_; }
  
private:
  void* ssl_ctx_;
  void* ssl_;
  int socket_fd_;
  bool connected_;
  
  // Create TCP socket
  bool CreateSocket(const std::string& host, int port);
};

} // namespace websocket

#endif // SSL_WRAPPER_H

