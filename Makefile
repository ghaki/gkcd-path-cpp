BUILD_DIR := build

.PHONY: all build configure test test-cpp test-shell clean

all: build

configure:
	cmake -S . -B $(BUILD_DIR)

build:
	cmake --build $(BUILD_DIR)

test: test-cpp test-shell

test-cpp:
	ctest --test-dir $(BUILD_DIR) --output-on-failure

test-shell:
	shellspec

clean:
	rm -rf $(BUILD_DIR)
