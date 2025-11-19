#include <iostream>
#include <cassert>
#include "websocket_frame.h"
#include "websocket_handshake.h"
#include "utils.h"

using namespace websocket;

void test_base64_encode_decode() {
  std::cout << "Testing Base64 encode/decode...\n";
  
  std::string original = "Hello, World!";
  std::vector<uint8_t> original_bytes(original.begin(), original.end());
  
  std::string encoded = Base64Encode(original_bytes);
  std::vector<uint8_t> decoded = Base64Decode(encoded);
  std::string decoded_str(decoded.begin(), decoded.end());
  
  assert(decoded_str == original);
  std::cout << "  ✓ Base64 encode/decode test passed\n";
}

void test_websocket_key_generation() {
  std::cout << "Testing WebSocket key generation...\n";
  
  std::string key1 = GenerateWebSocketKey();
  std::string key2 = GenerateWebSocketKey();
  
  assert(key1.length() == 24); // Base64 encoded 16 bytes = 24 chars
  assert(key1 != key2); // Keys should be different
  std::cout << "  ✓ WebSocket key generation test passed\n";
}

void test_websocket_frame_build_parse() {
  std::cout << "Testing WebSocket frame build/parse...\n";
  
  std::string test_message = "Hello, WebSocket!";
  std::vector<uint8_t> frame = WebSocketFrameParser::Build(test_message, false);
  
  WebSocketFrame parsed_frame;
  assert(WebSocketFrameParser::Parse(frame, parsed_frame));
  assert(parsed_frame.fin == true);
  assert(parsed_frame.opcode == FrameOpcode::Text);
  assert(parsed_frame.masked == false);
  
  std::string parsed_message(parsed_frame.payload.begin(), parsed_frame.payload.end());
  assert(parsed_message == test_message);
  std::cout << "  ✓ WebSocket frame build/parse test passed\n";
}

void test_websocket_frame_binary() {
  std::cout << "Testing WebSocket binary frame...\n";
  
  std::vector<uint8_t> binary_data = {0x48, 0x65, 0x6C, 0x6C, 0x6F}; // "Hello" in hex
  std::vector<uint8_t> frame = WebSocketFrameParser::Build(binary_data, false);
  
  WebSocketFrame parsed_frame;
  assert(WebSocketFrameParser::Parse(frame, parsed_frame));
  assert(parsed_frame.opcode == FrameOpcode::Binary);
  assert(parsed_frame.payload == binary_data);
  std::cout << "  ✓ WebSocket binary frame test passed\n";
}

void test_websocket_handshake() {
  std::cout << "Testing WebSocket handshake...\n";
  
  std::string request = WebSocketHandshake::GenerateRequest("echo.websocket.org", "/", 80);
  assert(request.find("GET / HTTP/1.1") != std::string::npos);
  assert(request.find("Upgrade: websocket") != std::string::npos);
  assert(request.find("Sec-WebSocket-Key:") != std::string::npos);
  
  std::string client_key = WebSocketHandshake::GetClientKey();
  assert(!client_key.empty());
  
  std::string accept_key = WebSocketHandshake::GenerateAcceptKey(client_key);
  assert(!accept_key.empty());
  std::cout << "  ✓ WebSocket handshake test passed\n";
}

void test_url_parsing() {
  std::cout << "Testing URL parsing...\n";
  
  std::string protocol, host, path;
  int port;
  
  assert(ParseURL("ws://echo.websocket.org/", protocol, host, path, port));
  assert(protocol == "ws");
  assert(host == "echo.websocket.org");
  assert(path == "/");
  assert(port == 80);
  
  assert(ParseURL("wss://echo.websocket.org:443/path", protocol, host, path, port));
  assert(protocol == "wss");
  assert(host == "echo.websocket.org");
  assert(path == "/path");
  assert(port == 443);
  
  std::cout << "  ✓ URL parsing test passed\n";
}

int main() {
  std::cout << "Running unit tests...\n\n";
  
  try {
    test_base64_encode_decode();
    test_websocket_key_generation();
    test_websocket_frame_build_parse();
    test_websocket_frame_binary();
    test_websocket_handshake();
    test_url_parsing();
    
    std::cout << "\nAll tests passed!\n";
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "Test failed: " << e.what() << std::endl;
    return 1;
  }
}

