#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

namespace websocket {

// Base64 encoding/decoding
std::string Base64Encode(const std::vector<uint8_t>& data);
std::vector<uint8_t> Base64Decode(const std::string& encoded);

// Generate random string for WebSocket key
std::string GenerateWebSocketKey();

// SHA1 hash
std::vector<uint8_t> SHA1(const std::string& input);

// Extract host and path from URL
bool ParseURL(const std::string& url, std::string& protocol, 
              std::string& host, std::string& path, int& port);

// Convert string to lowercase
std::string ToLower(const std::string& str);

// Trim whitespace
std::string Trim(const std::string& str);

} // namespace websocket

#endif // UTILS_H

