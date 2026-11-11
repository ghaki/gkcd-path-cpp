BUILD_DIR    := build
COVERAGE_DIR := build-coverage
COVERAGE_OUT := coverage
GCOV         ?= gcov

.PHONY: all build configure setup setup-cmake \
	test test-cpp test-shell \
	coverage clean-build clean-coverage \
	docs clean-docs \
	pretty pretty-cpp pretty-markdown \
	clean


all: build

#---------------------------------------------------------------------------
configure: setup
setup: setup-cmake
setup-cmake:
	cmake -S . -B $(BUILD_DIR)

build: setup
	cmake --build $(BUILD_DIR)

#---------------------------------------------------------------------------
PRETTY_CPP := clang-format --style=Chromium -i
PRETTY_MD := npx prettier -w

pretty: pretty-cpp pretty-markdown

pretty-cpp:
	find src tests \( -name '*.cpp' -o -name '*.h' \) -print0 \
		| xargs -0 -- $(PRETTY_CPP)

pretty-markdown:
	$(PRETTY_MD) *.md
	find src -name '*.md' -print0 \
		| xargs -0 -- $(PRETTY_MD)

#---------------------------------------------------------------------------
test: test-cpp test-shell

test-cpp:
	ctest --test-dir $(BUILD_DIR) --output-on-failure

test-shell:
	shellspec

#---------------------------------------------------------------------------
coverage:
	cmake -S . -B $(COVERAGE_DIR) -DCOVERAGE=ON
	cmake --build $(COVERAGE_DIR)
	ctest --test-dir $(COVERAGE_DIR) --output-on-failure
	mkdir -p $(COVERAGE_OUT)
	gcovr -r . $(COVERAGE_DIR) \
	      --gcov-executable $(GCOV) \
	      --exclude '.*third_party.*' \
	      --exclude '.*_deps.*' \
	      --exclude '.*tests/.*' \
	      --html-details $(COVERAGE_OUT)/index.html \
	      --print-summary
	@echo "Report: $(COVERAGE_OUT)/index.html"

#---------------------------------------------------------------------------
docs:
	doxygen Doxyfile
	@echo "Docs: docs/html/index.html"

clean-docs:
	rm -rf docs/

#---------------------------------------------------------------------------
clean: clean-coverage clean-docs
clean-coverage:
	rm -rf $(COVERAGE_DIR) $(COVERAGE_OUT)

clean-build:
	rm -rf $(BUILD_DIR)
