BUILD_DIR    := build
COVERAGE_DIR := build-coverage
COVERAGE_OUT := coverage

.PHONY: all build configure setup setup-cmake \
	test test-cpp test-shell \
	coverage coverage-clean \
	pretty pretty-cpp pretty-markdown pretty-shell \
	clean


all: build

configure: setup
setup: setup-cmake
setup-cmake:
	cmake -S . -B $(BUILD_DIR)

pretty: pretty-cpp pretty-markdown pretty-shell

pretty-markdown:
	npx prettier -w README.md GLOSSARY.md

build: setup
	cmake --build $(BUILD_DIR)

test: test-cpp test-shell

test-cpp:
	ctest --test-dir $(BUILD_DIR) --output-on-failure

test-shell:
	shellspec

coverage:
	cmake -S . -B $(COVERAGE_DIR) -DCOVERAGE=ON
	cmake --build $(COVERAGE_DIR)
	ctest --test-dir $(COVERAGE_DIR) --output-on-failure
	mkdir -p $(COVERAGE_OUT)
	gcovr -r . $(COVERAGE_DIR) \
	      --exclude '.*third_party.*' \
	      --exclude '.*_deps.*' \
	      --exclude '.*tests/.*' \
	      --html-details $(COVERAGE_OUT)/index.html \
	      --print-summary
	@echo "Report: $(COVERAGE_OUT)/index.html"

coverage-clean:
	rm -rf $(COVERAGE_DIR) $(COVERAGE_OUT)

clean:
	rm -rf $(BUILD_DIR) $(COVERAGE_DIR) $(COVERAGE_OUT)
