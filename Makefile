# ─────────────────────────────────────────────────────────────────────────────
# SHT — Sound Head Tracker
# ─────────────────────────────────────────────────────────────────────────────

BUILD_DIR   := build
CMAKE_FLAGS := -DCMAKE_BUILD_TYPE=Release

# Optional: vcpkg toolchain file for Windows builds
# Set VCPKG_ROOT environment variable or pass VCPKG_TOOLCHAIN on command line
VCPKG_TOOLCHAIN ?= $(VCPKG_ROOT)/scripts/buildsystems/vcpkg.cmake

# Detect OS
OS := $(shell uname -s 2>/dev/null || echo Windows)

.PHONY: all build test clean run deps deps-linux deps-macos deps-windows help \
        package package-windows-installer

all: build

# ─────────────────────────────────────────────────────────────────────────────
# Dependencies
# ─────────────────────────────────────────────────────────────────────────────

## deps: Install dependencies for the detected OS
deps:
ifeq ($(OS), Darwin)
	@$(MAKE) deps-macos
else ifeq ($(OS), Linux)
	@$(MAKE) deps-linux
else
	@$(MAKE) deps-windows
endif

## deps-linux: Install dependencies on Ubuntu/Debian
deps-linux:
	@echo ">>> Installing dependencies (Ubuntu/Debian)..."
	sudo apt-get update
	sudo apt-get install -y \
		build-essential \
		cmake \
		pkg-config \
		libeigen3-dev \
		libportaudio2 \
		portaudio19-dev \
		nlohmann-json3-dev \
		libfftw3-dev \
		libsndfile1-dev
	@echo ">>> Done."

## deps-macos: Install dependencies on macOS via Homebrew
deps-macos:
	@echo ">>> Installing dependencies (macOS / Homebrew)..."
	@command -v brew >/dev/null 2>&1 || \
		(echo "Homebrew not found. Install it from https://brew.sh" && exit 1)
	brew install cmake eigen portaudio nlohmann-json fftw libsndfile pkg-config
	@echo ">>> Done."

## deps-windows: Print instructions for Windows (vcpkg)
deps-windows:
	@echo ""
	@echo ">>> Windows detected."
	@echo "    Install dependencies via vcpkg:"
	@echo ""
	@echo "    git clone https://github.com/microsoft/vcpkg"
	@echo "    cd vcpkg && bootstrap-vcpkg.bat"
	@echo "    vcpkg install eigen3 portaudio nlohmann-json fftw3 libsndfile"
	@echo ""
	@echo "    Then build with:"
	@echo "    cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg>/scripts/buildsystems/vcpkg.cmake"
	@echo "    cmake --build build --config Release"
	@echo ""
	@echo "    For Windows installer packaging, also install NSIS:"
	@echo "    https://nsis.sourceforge.io/Download"
	@echo "    Then run: make package-windows-installer VCPKG_TOOLCHAIN=<vcpkg>/scripts/buildsystems/vcpkg.cmake"
	@echo ""

# ─────────────────────────────────────────────────────────────────────────────
# Build
# ─────────────────────────────────────────────────────────────────────────────

## build: Configure and compile the project
build:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS)
	cmake --build $(BUILD_DIR) --parallel

## build-debug: Build with debug symbols
build-debug:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug
	cmake --build $(BUILD_DIR) --parallel

# ─────────────────────────────────────────────────────────────────────────────
# Test
# ─────────────────────────────────────────────────────────────────────────────

## test: Build and run all tests
test: build
	cd $(BUILD_DIR) && ctest --output-on-failure

# ─────────────────────────────────────────────────────────────────────────────
# Run
# ─────────────────────────────────────────────────────────────────────────────

## run: Run the application with the default config
run: build
	$(BUILD_DIR)/sht config/config.json

## validate: Validate config without starting the audio engine
validate: build
	$(BUILD_DIR)/sht --validate-only config/config.json

## describe: Print the runtime contract
describe: build
	$(BUILD_DIR)/sht --describe-runtime

# ─────────────────────────────────────────────────────────────────────────────
# Clean
# ─────────────────────────────────────────────────────────────────────────────

## clean: Remove the build directory
clean:
	rm -rf $(BUILD_DIR)

# ─────────────────────────────────────────────────────────────────────────────
# Packaging
# ─────────────────────────────────────────────────────────────────────────────

## package: Build installer for the current OS (Windows only for now)
package:
ifeq ($(OS), Windows)
	@$(MAKE) package-windows-installer
else
	@echo ">>> Packaging is currently only supported on Windows."
	@echo "    Use 'make package-windows-installer' on a Windows system."
endif

## package-windows-installer: Build Windows NSIS installer
package-windows-installer:
	@echo ">>> Building Windows installer..."
	@if [ -n "$(VCPKG_ROOT)" ] || [ -n "$(VCPKG_TOOLCHAIN)" ]; then \
		if [ -f "$(VCPKG_TOOLCHAIN)" ]; then \
			echo "    Using vcpkg toolchain: $(VCPKG_TOOLCHAIN)"; \
			cmake -B $(BUILD_DIR) $(CMAKE_FLAGS) -DCMAKE_TOOLCHAIN_FILE="$(VCPKG_TOOLCHAIN)"; \
		else \
			echo "    Warning: VCPKG_TOOLCHAIN not found, building without vcpkg"; \
			cmake -B $(BUILD_DIR) $(CMAKE_FLAGS); \
		fi; \
	else \
		cmake -B $(BUILD_DIR) $(CMAKE_FLAGS); \
	fi
	cmake --build $(BUILD_DIR) --config Release --parallel
	cd $(BUILD_DIR) && cpack -G NSIS -C Release
	@echo ""
	@echo ">>> Installer created in $(BUILD_DIR)/"
	@echo "    Look for: SHT-*-win64-setup.exe"
	@echo ""

# ─────────────────────────────────────────────────────────────────────────────
# Help
# ─────────────────────────────────────────────────────────────────────────────

## help: Show this help message
help:
	@echo ""
	@echo "SHT — Sound Head Tracker"
	@echo ""
	@echo "Usage: make [target]"
	@echo ""
	@grep -E '^## ' Makefile | sed 's/## /  /'
	@echo ""
