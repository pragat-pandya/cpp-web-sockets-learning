#include "websocket_client.h"
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <signal.h>
#include <sys/select.h>
#include <unistd.h>
#include <chrono>

using namespace websocket;

std::atomic<bool> running(true);
WebSocketClient* g_client = nullptr;

void signal_handler(int signal) {
  if (signal == SIGINT || signal == SIGTERM) {
    running = false;
    if (g_client) {
      g_client->Close();
    }
  }
}

void print_usage(const char* program_name) {
  std::cout << "Usage: " << program_name << " [OPTIONS] <url>\n";
  std::cout << "\n";
  std::cout << "Options:\n";
  std::cout << "  -h, --help     Show this help message\n";
  std::cout << "  -b, --binary   Send message as binary (default: text)\n";
  std::cout << "\n";
  std::cout << "Examples:\n";
  std::cout << "  " << program_name << " ws://echo.websocket.org/\n";
  std::cout << "  " << program_name << " wss://echo.websocket.events/.ws\n";
  std::cout << "\n";
  std::cout << "Commands (after connection):\n";
  std::cout << "  Type a message and press Enter to send\n";
  std::cout << "  Type 'quit' or 'exit' to disconnect\n";
  std::cout << "  Type 'binary <hex>' to send binary data (e.g., 'binary 48656c6c6f')\n";
}

bool parse_hex_string(const std::string& hex, std::vector<uint8_t>& output) {
  if (hex.length() % 2 != 0) {
    return false;
  }
  
  for (size_t i = 0; i < hex.length(); i += 2) {
    std::string byte_str = hex.substr(i, 2);
    try {
      uint8_t byte = static_cast<uint8_t>(std::stoul(byte_str, nullptr, 16));
      output.push_back(byte);
    } catch (...) {
      return false;
    }
  }
  
  return true;
}

int main(int argc, char* argv[]) {
  // Parse command line arguments
  std::string url;
  bool binary_mode = false;
  
  for (int i = 1; i < argc; i++) {
    std::string arg = argv[i];
    if (arg == "-h" || arg == "--help") {
      print_usage(argv[0]);
      return 0;
    } else if (arg == "-b" || arg == "--binary") {
      binary_mode = true;
    } else if (arg[0] != '-') {
      url = arg;
    }
  }
  
  if (url.empty()) {
    std::cerr << "Error: URL is required\n";
    print_usage(argv[0]);
    return 1;
  }
  
  // Set up signal handlers
  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);
  
  // Create WebSocket client
  WebSocketClient client;
  g_client = &client;
  
  // Set error callback
  client.SetErrorCallback([](const std::string& error) {
    std::cerr << "Error: " << error << std::endl;
  });
  
  // Connect to server
  std::cout << "Connecting to " << url << "..." << std::endl;
  if (!client.Connect(url)) {
    std::cerr << "Failed to connect to WebSocket server" << std::endl;
    return 1;
  }
  
  std::cout << "Connected successfully!" << std::endl;
  std::cout << "Type messages to send (or 'quit' to exit):\n" << std::endl;
  
  // Main loop
  std::string input;
  while (running && client.IsConnected()) {
    // Check for incoming messages first (non-blocking check)
    std::string message;
    if (client.ReceiveMessage(message)) {
      std::cout << "Received: " << message << std::endl;
      // Continue checking for more messages
      continue;
    }
    
    // Check for user input (non-blocking)
    fd_set readfds;
    struct timeval timeout;
    FD_ZERO(&readfds);
    FD_SET(STDIN_FILENO, &readfds);
    timeout.tv_sec = 0;
    timeout.tv_usec = 50000; // 50ms - check more frequently
    
    if (select(STDIN_FILENO + 1, &readfds, nullptr, nullptr, &timeout) > 0) {
      if (std::getline(std::cin, input)) {
        if (input == "quit" || input == "exit") {
          break;
        } else if (input.substr(0, 6) == "binary") {
          std::string hex_data = input.substr(7);
          // Trim whitespace
          hex_data.erase(0, hex_data.find_first_not_of(" \t"));
          hex_data.erase(hex_data.find_last_not_of(" \t") + 1);
          
          std::vector<uint8_t> binary_data;
          if (parse_hex_string(hex_data, binary_data)) {
            if (client.SendBinary(binary_data)) {
              std::cout << "Sent binary data: " << hex_data << std::endl;
            } else {
              std::cerr << "Failed to send binary data" << std::endl;
            }
          } else {
            std::cerr << "Invalid hex string format" << std::endl;
          }
        } else if (!input.empty()) {
          if (binary_mode) {
            std::vector<uint8_t> binary_data(input.begin(), input.end());
            if (client.SendBinary(binary_data)) {
              std::cout << "Sent: " << input << " (as binary)" << std::endl;
            } else {
              std::cerr << "Failed to send message" << std::endl;
            }
          } else {
            if (client.SendText(input)) {
              std::cout << "Sent: " << input << std::endl;
            } else {
              std::cerr << "Failed to send message" << std::endl;
              // Don't disconnect on send failure - might be temporary
              // Only disconnect if connection is actually broken
              if (!client.IsConnected()) {
                std::cerr << "Connection lost" << std::endl;
                break;
              }
            }
          }
        }
      } else {
        // EOF or error
        break;
      }
    }
    
    // Small sleep to prevent CPU spinning
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  
  // Cleanup
  client.Close();
  std::cout << "\nDisconnected. Goodbye!" << std::endl;
  
  return 0;
}

