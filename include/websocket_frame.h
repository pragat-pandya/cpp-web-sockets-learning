#ifndef WEBSOCKET_FRAME_H
#define WEBSOCKET_FRAME_H

#include <vector>
#include <string>
#include <cstdint>

namespace websocket {

enum class FrameOpcode {
  Continuation = 0x0,
  Text = 0x1,
  Binary = 0x2,
  Close = 0x8,
  Ping = 0x9,
  Pong = 0xA
};

struct WebSocketFrame {
  bool fin;
  bool rsv1;
  bool rsv2;
  bool rsv3;
  FrameOpcode opcode;
  bool masked;
  uint64_t payload_length;
  uint32_t masking_key;
  std::vector<uint8_t> payload;
  
  WebSocketFrame() 
    : fin(true), rsv1(false), rsv2(false), rsv3(false),
      opcode(FrameOpcode::Text), masked(false),
      payload_length(0), masking_key(0) {}
};

class WebSocketFrameParser {
public:
  // Parse a WebSocket frame from raw bytes
  static bool Parse(const std::vector<uint8_t>& data, WebSocketFrame& frame);
  
  // Build a WebSocket frame from data
  static std::vector<uint8_t> Build(const std::string& text, bool masked = false, uint32_t masking_key = 0);
  static std::vector<uint8_t> Build(const std::vector<uint8_t>& binary, bool masked = false, uint32_t masking_key = 0);
  static std::vector<uint8_t> BuildCloseFrame(uint16_t status_code = 1000, const std::string& reason = "");
  static std::vector<uint8_t> BuildPingFrame();
  static std::vector<uint8_t> BuildPongFrame();
  
  // Apply masking to payload
  static void ApplyMasking(std::vector<uint8_t>& payload, uint32_t masking_key);
  
  // Remove masking from payload
  static void RemoveMasking(std::vector<uint8_t>& payload, uint32_t masking_key);
};

} // namespace websocket

#endif // WEBSOCKET_FRAME_H

