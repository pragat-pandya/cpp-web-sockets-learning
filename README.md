# WebSocket Client Application

A C++ WebSocket client implementation demonstrating proficiency in C++ programming, network protocols, and GN build system usage.

## Features

- ✅ WebSocket client with RFC 6455 compliance
- ✅ SSL/TLS support for secure WebSocket connections (wss://)
- ✅ Text and binary message support
- ✅ Command-line interface
- ✅ Graceful error handling and disconnection
- ✅ Unit tests for critical components
- ✅ GN build system with debug/release configurations
- ✅ Support for both GCC and Clang compilers

## Project Structure

```
cppAssignment/
├── .gn                    # GN build configuration
├── BUILD.gn               # Main build file
├── README.md              # This file
├── include/               # Header files
│   ├── websocket_client.h
│   ├── websocket_frame.h
│   ├── websocket_handshake.h
│   ├── ssl_wrapper.h
│   └── utils.h
├── src/                   # Source files
│   ├── main.cpp
│   ├── websocket_client.cpp
│   ├── websocket_frame.cpp
│   ├── websocket_handshake.cpp
│   ├── ssl_wrapper.cpp
│   └── utils.cpp
└── tests/                 # Unit tests
    └── test_main.cpp
```

## Prerequisites

- GN (Generate Ninja) build system
- Ninja build system
- C++17 compatible compiler (GCC 7+ or Clang 5+)
- OpenSSL development libraries
- CMake (optional, for installing GN)

### Installing GN

GN is not available via Homebrew. You can:

1. **Download pre-built binary** (already included in this project):
   - The `gn` binary is included in the project root
   - Or download from: https://chrome-infra-packages.appspot.com/dl/gn/gn/

2. **Build from source**:
   ```bash
   git clone https://gn.googlesource.com/gn
   cd gn
   python build/gen.py
   ninja -C out
   ```

**Note:** The Makefile provides a simpler build method that works immediately without GN toolchain configuration.

### Installing OpenSSL

On macOS:
```bash
brew install openssl
```

On Linux (Ubuntu/Debian):
```bash
sudo apt-get install libssl-dev
```

On Linux (Fedora/RHEL):
```bash
sudo dnf install openssl-devel
```

## Building

### Using Makefile (Recommended - Works Immediately)

The project includes a Makefile that automatically detects OpenSSL and builds the project:

```bash
# Debug build (default)
make debug
# or simply
make

# Release build
make release

# Run unit tests
make test

# Clean build artifacts
make clean
```

### Using GN Build System

**Note:** GN toolchain setup can be complex. The Makefile provides a working alternative.

If you have GN properly configured with a working toolchain:

```bash
# Generate Ninja files for debug build
./gn gen out/debug --args='is_debug=true target_os="mac"'

# Build the application
ninja -C out/debug websocket_client

# Run unit tests
ninja -C out/debug websocket_client_tests
./out/debug/websocket_client_tests
```

For release build:
```bash
./gn gen out/release --args='is_debug=false target_os="mac"'
ninja -C out/release websocket_client
```

### Using Different Compilers

To use Clang instead of GCC (or vice versa), set the `CC` and `CXX` environment variables:

```bash
# Use Clang
export CC=clang
export CXX=clang++
gn gen out/debug
ninja -C out/debug websocket_client

# Use GCC
export CC=gcc
export CXX=g++
gn gen out/debug
ninja -C out/debug websocket_client
```

## Usage

### Basic Usage

Connect to a WebSocket echo server:

**Using Makefile build:**
```bash
./websocket_client wss://echo.websocket.events/.ws
```

**Using GN build:**
```bash
./out/debug/websocket_client wss://echo.websocket.events/.ws
```

Or use a non-secure connection:
```bash
./websocket_client ws://echo.websocket.org/
```

### Command-Line Options

```
Usage: websocket_client [OPTIONS] <url>

Options:
  -h, --help     Show help message
  -b, --binary   Send messages as binary (default: text)

Examples:
  websocket_client ws://echo.websocket.org/
  websocket_client wss://echo.websocket.events/.ws
```

### Interactive Commands

Once connected, you can:

- **Send text messages**: Type a message and press Enter
- **Send binary data**: Type `binary <hex>` (e.g., `binary 48656c6c6f` for "Hello")
- **Disconnect**: Type `quit` or `exit`, or press Ctrl+C

### Example Session

```
$ ./out/debug/websocket_client wss://echo.websocket.events/.ws
Connecting to wss://echo.websocket.events/.ws...
Connected successfully!
Type messages to send (or 'quit' to exit):

Hello, WebSocket!
Sent: Hello, WebSocket!
Received: Hello, WebSocket!

binary 48656c6c6f
Sent binary data: 48656c6c6f
Received: Hello

quit
Disconnected. Goodbye!
```

## Testing

Run the unit tests:

```bash
ninja -C out/debug websocket_client_tests
./out/debug/websocket_client_tests
```

The tests cover:
- Base64 encoding/decoding
- WebSocket key generation
- WebSocket frame building and parsing
- Binary frame handling
- WebSocket handshake generation
- URL parsing

## Implementation Details

### Architecture

The application follows a modular design with separate files for each major component:

- **websocket_client.cpp/h**: Main WebSocket client implementation
- **websocket_frame.cpp/h**: WebSocket frame parsing and building
- **websocket_handshake.cpp/h**: HTTP upgrade handshake handling
- **ssl_wrapper.cpp/h**: SSL/TLS wrapper for secure connections
- **utils.cpp/h**: Utility functions (Base64, SHA1, URL parsing)
- **main.cpp**: Command-line interface and application entry point

### WebSocket Protocol

The implementation follows RFC 6455:
- Proper handshake with Sec-WebSocket-Key/Accept validation
- Frame parsing with support for all opcodes (Text, Binary, Close, Ping, Pong)
- Automatic Pong response to Ping frames
- Proper connection closure with Close frames

### SSL/TLS Support

Secure WebSocket connections (wss://) are supported using OpenSSL:
- TLS 1.2+ support
- Certificate validation
- Proper connection handling

### Binary Message Support

Binary messages can be sent in two ways:
1. Using the `-b` flag to send all messages as binary
2. Using the `binary <hex>` command to send specific binary data

## Build System

The project uses GN (Generate Ninja), the build system used in Chromium:

- **.gn**: Root build configuration
- **BUILD.gn**: Main build file with executable targets
- **build/config/c++/c++.gni**: C++ configuration

### Build Targets

- `websocket_client`: Main application (debug/release)
- `websocket_client_tests`: Unit test executable

### Build Flags

- Debug: `-g -O0 -DDEBUG`
- Release: `-O2 -DNDEBUG`
- Common: `-std=c++17 -Wall -Wextra -Wpedantic`

## Troubleshooting

### Connection Issues

- Ensure the WebSocket server URL is correct
- For wss:// connections, verify SSL certificates are valid
- Check firewall settings if connection fails

### Build Issues

- Ensure GN and Ninja are installed and in PATH
- Verify OpenSSL development libraries are installed
- Check compiler version (C++17 support required)

### SSL/TLS Issues

- Verify OpenSSL is properly installed
- On macOS, you may need to specify OpenSSL path:
  ```bash
  export LDFLAGS="-L/usr/local/opt/openssl/lib"
  export CPPFLAGS="-I/usr/local/opt/openssl/include"
  ```

## References

- [WebSocket Protocol RFC 6455](https://tools.ietf.org/html/rfc6455)
- [GN Build System Documentation](https://gn.googlesource.com/gn/+/master/docs/)
- [WebSocket Echo Test Server](https://www.websocket.org/echo.html)

## License

This project is created for educational/demonstration purposes.

