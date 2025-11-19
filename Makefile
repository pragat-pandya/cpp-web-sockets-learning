# Makefile for WebSocket Client
# Alternative build method while GN toolchain is being configured

CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS = -lssl -lcrypto

# Auto-detect OpenSSL location (macOS Homebrew)
OPENSSL_PREFIX := $(shell brew --prefix openssl@3 2>/dev/null || brew --prefix openssl 2>/dev/null || echo "")
ifneq ($(OPENSSL_PREFIX),)
	CXXFLAGS += -I$(OPENSSL_PREFIX)/include
	LDFLAGS += -L$(OPENSSL_PREFIX)/lib
endif

# Debug build
DEBUG_FLAGS = -g -O0 -DDEBUG
RELEASE_FLAGS = -O2 -DNDEBUG

# macOS specific
ifeq ($(shell uname), Darwin)
	LDFLAGS += -framework Security
endif

# Source files
SOURCES = src/main.cpp \
          src/websocket_client.cpp \
          src/websocket_frame.cpp \
          src/websocket_handshake.cpp \
          src/ssl_wrapper.cpp \
          src/utils.cpp

TEST_SOURCES = tests/test_main.cpp \
               src/websocket_frame.cpp \
               src/websocket_handshake.cpp \
               src/utils.cpp

OBJECTS = $(SOURCES:.cpp=.o)
TEST_OBJECTS = $(TEST_SOURCES:.cpp=.o)

# Targets
.PHONY: all debug release clean test

all: debug

debug: CXXFLAGS += $(DEBUG_FLAGS)
debug: websocket_client

release: CXXFLAGS += $(RELEASE_FLAGS)
release: websocket_client

websocket_client: $(OBJECTS)
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS)

websocket_client_tests: $(TEST_OBJECTS)
	$(CXX) $(TEST_OBJECTS) -o $@ $(LDFLAGS) $(DEBUG_FLAGS)

test: websocket_client_tests
	./websocket_client_tests

clean:
	rm -f $(OBJECTS) $(TEST_OBJECTS) websocket_client websocket_client_tests

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

