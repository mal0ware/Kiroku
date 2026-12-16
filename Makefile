CXX      ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic
LDFLAGS  ?=

# Vendored single-header nlohmann/json lives in third_party/, so a fresh clone
# builds without a system json package. Added last on the include path, so a
# system-installed copy (apt/brew/MSYS2) still takes precedence when present.
CXXFLAGS += -Ithird_party

UNAME_S := $(shell uname -s 2>/dev/null)

# ─── macOS ────────────────────────────────────────────────────────────────
ifeq ($(UNAME_S),Darwin)
  BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
  ifneq ($(BREW_PREFIX),)
    NLOHMANN := $(shell brew --prefix nlohmann-json 2>/dev/null)
    # `brew --prefix X` returns a path even if X isn't installed; verify the
    # header actually exists before adding -I.
    ifneq ($(wildcard $(NLOHMANN)/include/nlohmann/json.hpp),)
      CXXFLAGS += -I$(NLOHMANN)/include
    endif
  endif
  # Always the libcurl that ships with macOS (/usr/lib/libcurl.4.dylib), never
  # Homebrew's: a binary linked against /opt/homebrew/opt/curl won't start on
  # a Mac that doesn't have that formula installed.
  LDFLAGS += -lcurl -lpthread
endif

# ─── Linux ────────────────────────────────────────────────────────────────
ifeq ($(UNAME_S),Linux)
  CXX := g++
  # pkg-config is the canonical way to find libcurl on Linux distros.
  CXXFLAGS += $(shell pkg-config --cflags libcurl 2>/dev/null)
  LDFLAGS  += $(shell pkg-config --libs   libcurl 2>/dev/null)
  # If pkg-config didn't find anything, fall back to -lcurl from default lib paths.
  ifeq ($(strip $(LDFLAGS)),)
    LDFLAGS += -lcurl
  endif
  LDFLAGS += -lpthread
  # nlohmann-json is usually at /usr/include/nlohmann/json.hpp (apt/dnf default).
endif

# ─── Windows (MSYS2 / mingw-w64) ──────────────────────────────────────────
# Detect MSYS/MINGW build environment. Compile with g++ from mingw-w64;
# clipboard uses Win32 API so we link user32. libcurl + nlohmann-json come
# from MSYS2 packages: mingw-w64-ucrt-x86_64-{curl,nlohmann-json}.
ifneq (,$(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S)))
  CXX := g++
  CXXFLAGS += $(shell pkg-config --cflags libcurl 2>/dev/null)
  LDFLAGS  += $(shell pkg-config --libs   libcurl 2>/dev/null)
  LDFLAGS  += -luser32 -lpthread
endif

BIN      := kiroku
SRC      := src/kiroku.cpp
TEST_BIN := kiroku_tests
TEST_SRC := tests/test_core.cpp tests/test_v2.cpp tests/test_json.cpp

all: $(BIN)

$(BIN): $(SRC) src/core.hpp src/cli.hpp src/deps.hpp src/doc.hpp src/proc.hpp src/record.hpp src/transcript.hpp src/ytdlp.hpp
	$(CXX) $(CXXFLAGS) -o $@ $(SRC) $(LDFLAGS)

# The unit tests cover only the pure logic in src/core.hpp, so they need
# neither libcurl nor any platform LDFLAGS — just the C++ standard library and
# the vendored headers. This target builds anywhere `make` and a compiler exist.
# Absolute fixture path baked into the tests so they pass from any working
# directory. `pwd -W` gives a C:/... path under MSYS2, which the native
# compiler's std::filesystem understands; elsewhere it fails and pwd is used.
FIXTURE_DIR := $(shell pwd -W 2>/dev/null || pwd)/tests/fixtures

$(TEST_BIN): $(TEST_SRC) src/core.hpp src/transcript.hpp src/doc.hpp src/record.hpp src/ytdlp.hpp src/proc.hpp src/deps.hpp src/cli.hpp tests/doctest.h
	$(CXX) $(CXXFLAGS) -DKIROKU_FIXTURE_DIR='"$(FIXTURE_DIR)"' -o $@ $(TEST_SRC)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -f $(BIN) $(BIN).exe $(TEST_BIN) $(TEST_BIN).exe

install: $(BIN)
	mkdir -p $(HOME)/.local/bin
	cp $(BIN) $(HOME)/.local/bin/$(BIN)
	chmod +x $(HOME)/.local/bin/$(BIN)

.PHONY: all test clean install
