#include "utils.h"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <openssl/sha.h>
#include <openssl/rand.h>

namespace websocket {

static const std::string base64_chars = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string Base64Encode(const std::vector<uint8_t>& data) {
  std::string ret;
  int i = 0;
  int j = 0;
  uint8_t char_array_3[3];
  uint8_t char_array_4[4];

  for (size_t idx = 0; idx < data.size(); idx++) {
    char_array_3[i++] = data[idx];
    if (i == 3) {
      char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
      char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
      char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
      char_array_4[3] = char_array_3[2] & 0x3f;

      for (i = 0; i < 4; i++)
        ret += base64_chars[char_array_4[i]];
      i = 0;
    }
  }

  if (i) {
    for (j = i; j < 3; j++)
      char_array_3[j] = '\0';

    char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
    char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
    char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
    char_array_4[3] = char_array_3[2] & 0x3f;

    for (j = 0; j < (i + 1); j++)
      ret += base64_chars[char_array_4[j]];

    while ((i++ < 3))
      ret += '=';
  }

  return ret;
}

std::vector<uint8_t> Base64Decode(const std::string& encoded) {
  int in_len = encoded.size();
  int i = 0;
  int j = 0;
  int in = 0;
  uint8_t char_array_4[4], char_array_3[3];
  std::vector<uint8_t> ret;

  while (in_len-- && (encoded[in] != '=') && 
         (isalnum(encoded[in]) || (encoded[in] == '+') || (encoded[in] == '/'))) {
    char_array_4[i++] = encoded[in]; in++;
    if (i == 4) {
      for (i = 0; i < 4; i++)
        char_array_4[i] = base64_chars.find(char_array_4[i]);

      char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
      char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
      char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

      for (i = 0; (i < 3); i++)
        ret.push_back(char_array_3[i]);
      i = 0;
    }
  }

  if (i) {
    for (j = i; j < 4; j++)
      char_array_4[j] = 0;

    for (j = 0; j < 4; j++)
      char_array_4[j] = base64_chars.find(char_array_4[j]);

    char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
    char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
    char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

    for (j = 0; (j < i - 1); j++) ret.push_back(char_array_3[j]);
  }

  return ret;
}

std::string GenerateWebSocketKey() {
  uint8_t random_bytes[16];
  RAND_bytes(random_bytes, 16);
  std::vector<uint8_t> key(random_bytes, random_bytes + 16);
  return Base64Encode(key);
}

std::vector<uint8_t> SHA1(const std::string& input) {
  unsigned char hash[SHA_DIGEST_LENGTH];
  ::SHA1(reinterpret_cast<const unsigned char*>(input.c_str()), input.length(), hash);
  return std::vector<uint8_t>(hash, hash + SHA_DIGEST_LENGTH);
}

bool ParseURL(const std::string& url, std::string& protocol, 
              std::string& host, std::string& path, int& port) {
  std::string url_copy = url;
  
  // Extract protocol
  size_t protocol_end = url_copy.find("://");
  if (protocol_end == std::string::npos) {
    return false;
  }
  
  protocol = url_copy.substr(0, protocol_end);
  url_copy = url_copy.substr(protocol_end + 3);
  
  // Extract host and path
  size_t path_start = url_copy.find('/');
  if (path_start == std::string::npos) {
    host = url_copy;
    path = "/";
  } else {
    host = url_copy.substr(0, path_start);
    path = url_copy.substr(path_start);
  }
  
  // Extract port
  size_t port_start = host.find(':');
  if (port_start != std::string::npos) {
    std::string port_str = host.substr(port_start + 1);
    port = std::stoi(port_str);
    host = host.substr(0, port_start);
  } else {
    if (protocol == "ws") {
      port = 80;
    } else if (protocol == "wss") {
      port = 443;
    } else {
      return false;
    }
  }
  
  return true;
}

std::string ToLower(const std::string& str) {
  std::string result = str;
  std::transform(result.begin(), result.end(), result.begin(), ::tolower);
  return result;
}

std::string Trim(const std::string& str) {
  size_t first = str.find_first_not_of(" \t\n\r");
  if (first == std::string::npos) {
    return "";
  }
  size_t last = str.find_last_not_of(" \t\n\r");
  return str.substr(first, (last - first + 1));
}

} // namespace websocket

