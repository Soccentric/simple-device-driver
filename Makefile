# Root Makefile for simple-device-driver

# Default target: build both driver and app
all: driver app

# Target to build the driver
driver:
	$(MAKE) -C driver

# Target to build the application
app:
	$(MAKE) -C app

# Target to clean driver and app
clean:
	$(MAKE) -C driver clean
	$(MAKE) -C app clean

# Target for formatting code
format:
	find . -name '*.[ch]' -exec clang-format -i {} \;

# Target for linting (example using clang-tidy, adjust as needed)
lint: format
	# Add linting commands here, e.g., using clang-tidy or cppcheck
	@echo "Linting checks (placeholder)..."

# Target for generating documentation
docs:
	@echo "Generating Doxygen documentation..."
	doxygen Doxyfile

.PHONY: all driver app clean format lint docs