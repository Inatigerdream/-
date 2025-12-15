BUILD_DIR = build
TARGET = security-tui

.PHONY: all build clean run install help

all: build

build:
	@mkdir -p $(BUILD_DIR)
	@cd $(BUILD_DIR) && cmake .. && cmake --build .

clean:
	rm -rf $(BUILD_DIR)

run: build
	./$(BUILD_DIR)/$(TARGET)

install: build
	@cd $(BUILD_DIR) && sudo cmake --install .

help:
	@echo "Available targets:"
	@echo "  all     - Build the application (default)"
	@echo "  build   - Build the application using CMake"
	@echo "  clean   - Remove build directory"
	@echo "  run     - Build and run the application"
	@echo "  install - Install to system (requires sudo)"
	@echo "  help    - Show this help message"
