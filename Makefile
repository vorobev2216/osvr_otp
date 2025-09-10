# Makefile for OTP (One Time Pad) project

CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -pthread -O2
TARGET = otp
SOURCES = main.cpp args.cpp file_ops.cpp lcg.cpp worker.cpp utils.cpp barrier_macos.cpp
OBJECTS = $(SOURCES:.cpp=.o)

# Default target
all: $(TARGET)

# Build the main executable
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS)

# Compile source files
%.o: %.cpp otp.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(OBJECTS) $(TARGET) test_input.txt test_output.txt test_decrypted.txt

# Install (copy to /usr/local/bin)
install: $(TARGET)
	sudo cp $(TARGET) /usr/local/bin/

# Uninstall
uninstall:
	sudo rm -f /usr/local/bin/$(TARGET)

# Create test files and run tests
test: $(TARGET)
	@echo "Creating test input file..."
	@echo "This is a test message for OTP encryption. It contains various characters: 123456789, special symbols !@#$$%^&*(), and unicode: αβγδε." > test_input.txt
	@echo "\nOriginal file:"
	@cat test_input.txt
	@echo "\n\n=== ENCRYPTION ==="
	./$(TARGET) -i test_input.txt -o test_output.txt -x 4212 -a 84589 -c 45989 -m 217728
	@echo "\nEncrypted file (hex dump):"
	@xxd test_output.txt | head -5
	@echo "\n=== DECRYPTION ==="
	./$(TARGET) -i test_output.txt -o test_decrypted.txt -x 4212 -a 84589 -c 45989 -m 217728
	@echo "\nDecrypted file:"
	@cat test_decrypted.txt
	@echo "\n\n=== VERIFICATION ==="
	@if diff test_input.txt test_decrypted.txt > /dev/null; then \
		echo "✓ SUCCESS: Files are identical!"; \
	else \
		echo "✗ FAILURE: Files differ!"; \
		echo "Differences:"; \
		diff test_input.txt test_decrypted.txt; \
	fi
	@echo "\nFile sizes:"
	@ls -la test_input.txt test_output.txt test_decrypted.txt

# Performance test with larger file
perf-test: $(TARGET)
	@echo "Creating large test file (1MB)..."
	@dd if=/dev/urandom of=large_test.txt bs=1024 count=1024 2>/dev/null
	@echo "Testing performance with 1MB file..."
	./$(TARGET) -i large_test.txt -o large_encrypted.txt -x 4212 -a 84589 -c 45989 -m 217728
	./$(TARGET) -i large_encrypted.txt -o large_decrypted.txt -x 4212 -a 84589 -c 45989 -m 217728
	@if diff large_test.txt large_decrypted.txt > /dev/null; then \
		echo "✓ Large file test passed!"; \
	else \
		echo "✗ Large file test failed!"; \
	fi
	@rm -f large_test.txt large_encrypted.txt large_decrypted.txt

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: $(TARGET)

# Show help
help:
	@echo "Available targets:"
	@echo "  all       - Build the project (default)"
	@echo "  clean     - Remove build artifacts"
	@echo "  test      - Run basic functionality tests"
	@echo "  perf-test - Run performance test with large file"
	@echo "  debug     - Build with debug symbols"
	@echo "  install   - Install to /usr/local/bin"
	@echo "  uninstall - Remove from /usr/local/bin"
	@echo "  help      - Show this help message"

.PHONY: all clean test perf-test debug install uninstall help
