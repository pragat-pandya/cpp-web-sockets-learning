#include "websocket_frame.h"
#include <cstring>
#include <random>

namespace websocket {

bool WebSocketFrameParser::Parse(const std::vector<uint8_t>& data, WebSocketFrame& frame) {
  if (data.size() < 2) {
    return false;
  }
  
  size_t offset = 0;
  
  // Parse first byte
  uint8_t byte1 = data[offset++];
  frame.fin = (byte1 & 0x80) != 0;
  frame.rsv1 = (byte1 & 0x40) != 0;
  frame.rsv2 = (byte1 & 0x20) != 0;
  frame.rsv3 = (byte1 & 0x10) != 0;
  frame.opcode = static_cast<FrameOpcode>(byte1 & 0x0F);
  
  // Parse second byte
  uint8_t byte2 = data[offset++];
  frame.masked = (byte2 & 0x80) != 0;
  uint8_t payload_len = byte2 & 0x7F;
  
  // Parse payload length
  if (payload_len < 126) {
    frame.payload_length = payload_len;
  } else if (payload_len == 126) {
    if (data.size() < offset + 2) {
      return false;
    }
    frame.payload_length = (static_cast<uint64_t>(data[offset]) << 8) | data[offset + 1];
    offset += 2;
  } else if (payload_len == 127) {
    if (data.size() < offset + 8) {
      return false;
    }
    frame.payload_length = 0;
    for (int i = 0; i < 8; i++) {
      frame.payload_length = (frame.payload_length << 8) | data[offset + i];
    }
    offset += 8;
  }
  
  // Parse masking key
  if (frame.masked) {
    if (data.size() < offset + 4) {
      return false;
    }
    frame.masking_key = (static_cast<uint32_t>(data[offset]) << 24) |
                        (static_cast<uint32_t>(data[offset + 1]) << 16) |
                        (static_cast<uint32_t>(data[offset + 2]) << 8) |
                        static_cast<uint32_t>(data[offset + 3]);
    offset += 4;
  }
  
  // Parse payload
  if (data.size() < offset + frame.payload_length) {
    return false;
  }
  
  frame.payload.assign(data.begin() + offset, data.begin() + offset + frame.payload_length);
  
  // Remove masking if present
  if (frame.masked) {
    RemoveMasking(frame.payload, frame.masking_key);
  }
  
  return true;
}

std::vector<uint8_t> WebSocketFrameParser::Build(const std::string& text, bool masked, uint32_t masking_key) {
  std::vector<uint8_t> payload(text.begin(), text.end());
  std::vector<uint8_t> frame;
  
  // First byte: FIN=1, RSV=0, Opcode=Text(1)
  uint8_t byte1 = 0x81; // FIN=1, Opcode=Text(1)
  frame.push_back(byte1);
  
  // Second byte: MASK flag and payload length
  uint64_t payload_len = payload.size();
  uint8_t byte2 = masked ? 0x80 : 0x00;
  
  if (masked && masking_key == 0) {
    // Generate random masking key if not provided
    std::random_device rd;
    std::mt19937 gen(rd());
    masking_key = gen();
  }
  
  if (masked) {
    ApplyMasking(payload, masking_key);
  }
  
  if (payload_len < 126) {
    byte2 |= static_cast<uint8_t>(payload_len);
    frame.push_back(byte2);
  } else if (payload_len < 65536) {
    byte2 |= 126;
    frame.push_back(byte2);
    frame.push_back(static_cast<uint8_t>((payload_len >> 8) & 0xFF));
    frame.push_back(static_cast<uint8_t>(payload_len & 0xFF));
  } else {
    byte2 |= 127;
    frame.push_back(byte2);
    for (int i = 7; i >= 0; i--) {
      frame.push_back(static_cast<uint8_t>((payload_len >> (i * 8)) & 0xFF));
    }
  }
  
  // Add masking key if masked
  if (masked) {
    frame.push_back(static_cast<uint8_t>((masking_key >> 24) & 0xFF));
    frame.push_back(static_cast<uint8_t>((masking_key >> 16) & 0xFF));
    frame.push_back(static_cast<uint8_t>((masking_key >> 8) & 0xFF));
    frame.push_back(static_cast<uint8_t>(masking_key & 0xFF));
  }
  
  // Add payload
  frame.insert(frame.end(), payload.begin(), payload.end());
  
  return frame;
}

std::vector<uint8_t> WebSocketFrameParser::Build(const std::vector<uint8_t>& binary, bool masked, uint32_t masking_key) {
  std::vector<uint8_t> frame;
  
  // First byte: FIN=1, RSV=0, Opcode=Binary(2)
  uint8_t byte1 = 0x82; // FIN=1, Opcode=Binary(2)
  frame.push_back(byte1);
  
  // Second byte: MASK flag and payload length
  uint64_t payload_len = binary.size();
  uint8_t byte2 = masked ? 0x80 : 0x00;
  
  std::vector<uint8_t> payload = binary;
  
  if (masked) {
    // Generate random masking key if not provided
    if (masking_key == 0) {
      std::random_device rd;
      std::mt19937 gen(rd());
      masking_key = gen();
    }
    ApplyMasking(payload, masking_key);
  }
  
  if (payload_len < 126) {
    byte2 |= static_cast<uint8_t>(payload_len);
    frame.push_back(byte2);
  } else if (payload_len < 65536) {
    byte2 |= 126;
    frame.push_back(byte2);
    frame.push_back(static_cast<uint8_t>((payload_len >> 8) & 0xFF));
    frame.push_back(static_cast<uint8_t>(payload_len & 0xFF));
  } else {
    byte2 |= 127;
    frame.push_back(byte2);
    for (int i = 7; i >= 0; i--) {
      frame.push_back(static_cast<uint8_t>((payload_len >> (i * 8)) & 0xFF));
    }
  }
  
  // Add masking key if masked
  if (masked) {
    frame.push_back(static_cast<uint8_t>((masking_key >> 24) & 0xFF));
    frame.push_back(static_cast<uint8_t>((masking_key >> 16) & 0xFF));
    frame.push_back(static_cast<uint8_t>((masking_key >> 8) & 0xFF));
    frame.push_back(static_cast<uint8_t>(masking_key & 0xFF));
  }
  
  // Add payload
  frame.insert(frame.end(), payload.begin(), payload.end());
  
  return frame;
}

std::vector<uint8_t> WebSocketFrameParser::BuildCloseFrame(uint16_t status_code, const std::string& reason) {
  std::vector<uint8_t> payload;
  payload.push_back(static_cast<uint8_t>((status_code >> 8) & 0xFF));
  payload.push_back(static_cast<uint8_t>(status_code & 0xFF));
  
  for (char c : reason) {
    payload.push_back(static_cast<uint8_t>(c));
  }
  
  std::vector<uint8_t> frame;
  frame.push_back(0x88); // FIN=1, Opcode=Close(8)
  frame.push_back(static_cast<uint8_t>(payload.size()));
  frame.insert(frame.end(), payload.begin(), payload.end());
  
  return frame;
}

std::vector<uint8_t> WebSocketFrameParser::BuildPingFrame() {
  std::vector<uint8_t> frame;
  frame.push_back(0x89); // FIN=1, Opcode=Ping(9)
  frame.push_back(0x00); // No payload
  return frame;
}

std::vector<uint8_t> WebSocketFrameParser::BuildPongFrame() {
  std::vector<uint8_t> frame;
  frame.push_back(0x8A); // FIN=1, Opcode=Pong(10)
  frame.push_back(0x00); // No payload
  return frame;
}

void WebSocketFrameParser::ApplyMasking(std::vector<uint8_t>& payload, uint32_t masking_key) {
  uint8_t key[4] = {
    static_cast<uint8_t>((masking_key >> 24) & 0xFF),
    static_cast<uint8_t>((masking_key >> 16) & 0xFF),
    static_cast<uint8_t>((masking_key >> 8) & 0xFF),
    static_cast<uint8_t>(masking_key & 0xFF)
  };
  
  for (size_t i = 0; i < payload.size(); i++) {
    payload[i] ^= key[i % 4];
  }
}

void WebSocketFrameParser::RemoveMasking(std::vector<uint8_t>& payload, uint32_t masking_key) {
  ApplyMasking(payload, masking_key); // XOR is symmetric
}

} // namespace websocket

