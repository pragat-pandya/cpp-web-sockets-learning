## Loom Walkthrough Script

### 1. Project Overview
- “Hi, this is the WebSocket client assignment. The repo lives in `cppAssignment`. I’ll give a quick tour of the directory and then show code, builds, and runtime.”

### 2. Repository Structure
- “At repo root we have:
  - `include/` – public headers (e.g. `websocket_client.h`, `ssl_wrapper.h`, `websocket_frame.h`).
  - `src/` – implementations with one class/module per file.
  - `tests/` – unit tests.
  - `BUILD.gn`, `.gn`, and `build/` – GN build configuration.
  - `Makefile` – legacy fallback build, but GN is primary per requirements.
  - `README.md` – instructions.”

### 3. Code Walkthrough

#### 3.1 `websocket_client.h / .cpp`
- “Main client: handles URL parsing, TCP/SSL connection, WebSocket handshake, framing, send/receive loops.”
- Show snippet: `src/websocket_client.cpp`
  ```cpp
  bool WebSocketClient::SendText(const std::string& message) {
    std::vector<uint8_t> frame = WebSocketFrameParser::Build(message, true);
    return SendRaw(frame);
  }
  ```
  - Highlight text/binary frame masking (client spec compliance).
  - Show `ReceiveMessage` logic (non-blocking reads, ping/pong handling, close frames).

#### 3.2 `ssl_wrapper.h / .cpp`
- “Wrapper around OpenSSL for SSL/TLS sockets—handles init, connect, read/write, and clean shutdown.”
- Show snippet from `src/ssl_wrapper.cpp` around `SSLWrapper::Recv`: non-blocking/pending logic with `SSL_pending` and fallback non-blocking read.

#### 3.3 `websocket_frame.h / .cpp`
- “Implements RFC6455 frame parsing/building.”
- Show snippet:
  ```cpp
  std::vector<uint8_t> WebSocketFrameParser::Build(const std::string& text, bool masked, uint32_t masking_key);
  ```
  - Note how text frames use opcode 0x1 and auto-mask.

#### 3.4 `websocket_handshake.*`
- “Generates client request and validates server response, including Base64/SHA1 accept key comparison.”

#### 3.5 `utils.*`
- “Contains Base64, SHA1, URL parsing helpers. Uses OpenSSL SHA functions.”

#### 3.6 `src/main.cpp`
- “CLI using select() for non-blocking input; supports text/binary commands, exit commands, and shows received messages.”

### 4. GN Build System

#### 4.1 `.gn` and `build/config/BUILD.gn`
- “`.gn` points to build config, which sets default toolchain.”

#### 4.2 `build/toolchain/BUILD.gn`
- “Defines two Clang toolchains:
  - `//build/toolchain:debug` → `-g -O0 -DDEBUG`
  - `//build/toolchain:release` → `-O2 -DNDEBUG`
  - Includes OpenSSL headers/libs (`openssl_root` overridable via GN args). Adds `Security.framework` on macOS.”

- Show snippet:
  ```gn
  declare_args() {
    openssl_root = "/opt/homebrew/opt/openssl@3"
  }
  compile_flags = "-Wall -Wextra -Wpedantic -I" + include_dir + " -I" + openssl_include_dir + ...
  ```

#### 4.3 `BUILD.gn`
- “Defines `websocket_client_debug`, release variant via release toolchain, and tests.”
- Explain conditional targets per toolchain and `websocket_client_release` alias group.

### 5. Build Demonstration

#### 5.1 Generate build files
- Terminal command:
  ```bash
  ./gn gen out/debug
  ```
  - Mention warning about `is_debug` arg not used (safe to ignore).

#### 5.2 Build debug + release
- Commands:
  ```bash
  ninja -C out/debug websocket_client_debug
  ninja -C out/debug websocket_client_release
  ```
  - Or optionally `./gn gen out/release && ninja -C out/release websocket_client_release`.

#### 5.3 Mention tests
- `ninja -C out/debug websocket_client_tests`

### 6. Runtime Demo

#### 6.1 Run client (debug or release binary)
- Example:
  ```bash
  ./websocket_client wss://echo.websocket.org/
  ```
- Show interactive session:
  - Received greeting from server.
  - Send messages like `Hi!`, `Hello!`, etc.
  - Show echoes (“Received: …”).
  - Type `quit` to close gracefully.

### 7. Submission Notes
- “All code zipped and uploaded to Google Drive (view-only link).”
- “This Loom video demonstrates code, build, and runtime per instructions.”

