COVERAGE_DIR := build/coverage
COVERAGE_OUT := coverage
DEBUG_DIR    := build/debug
DOCS_DIR     := docs
RELEASE_DIR  := build/release
PREFIX_DIR   := $(HOME)/ghaki

GCOV ?= gcov

#---------------------------------------------------------------------------
.PHONY: all build
all: build


#---------------------------------------------------------------------------
.PHONY: setup setup-all \
	setup-npm setup-cmake \
	setup-build setup-debug setup-release

setup: setup-all
setup-all: setup-npm setup-cmake
setup-cmake: setup-debug setup-release

setup-npm:
	npm ci --include=dev

setup-build:
	@ mkdir -p build
setup-debug: setup-build
	cmake -S . -B "$(DEBUG_DIR)" -DCMAKE_BUILD_TYPE=DEBUG
setup-release: setup-build
	cmake -S . -B "$(RELEASE_DIR)" -DCMAKE_BUILD_TYPE=Release

#---------------------------------------------------------------------------
.PHONY: build build-all \
	build-debug build-docs build-release

build: build-debug
build-all: \
	build-debug build-docs build-release

build-debug: setup-debug
	cmake --build "$(DEBUG_DIR)"
build-release: setup-release
	cmake --build "$(RELEASE_DIR)"

build-docs:
	doxygen Doxyfile
	@echo "Docs: $(DOCS_DIR)/html/index.html"

#---------------------------------------------------------------------------
PRETTY_CPP := clang-format --style=Chromium -i
PRETTY_MD  := npx prettier -w

.PHONY: pretty pretty-all \
	pretty-cpp pretty-markdown

pretty: pretty-all
pretty-all: \
	pretty-cpp pretty-markdown

pretty-cpp:
	find src tests \( -name '*.cpp' -o -name '*.h' \) -print0 \
		| xargs -0 -- $(PRETTY_CPP)

pretty-markdown:
	$(PRETTY_MD) *.md
	find src -name '*.md' -print0 \
		| xargs -0 -- $(PRETTY_MD)

#---------------------------------------------------------------------------
.PHONY: test test-all \
	test-debug test-release \
	test-shell

test: test-all
test-all: \
	test-debug test-shell

test-debug: build-debug
	ctest --output-on-failure --test-dir="$(DEBUG_DIR)"
test-release: build-release
	ctest --output-on-failure --test-dir="$(RELEASE_DIR)"

test-shell: build-debug
	shellspec

#---------------------------------------------------------------------------
.PHONY: coverage

coverage:
	cmake -S . -B "$(COVERAGE_DIR)" -DCOVERAGE=ON
	cmake --build "$(COVERAGE_DIR)"
	ctest --test-dir="$(COVERAGE_DIR)" --output-on-failure
	mkdir -p "$(COVERAGE_OUT)"
	gcovr -r . "$(COVERAGE_DIR)" \
	      --gcov-executable $(GCOV) \
	      --exclude '.*third_party.*' \
	      --exclude '.*_deps.*' \
	      --exclude '.*tests/.*' \
	      --html-details "$(COVERAGE_OUT)/index.html" \
	      --print-summary
	@echo "Report: $(COVERAGE_OUT)/index.html"

#---------------------------------------------------------------------------
.PHONY: clean clean-all \
	clean-coverage clean-debug clean-docs clean-release
clean: clean-all
clean-all: \
	clean-coverage clean-debug clean-docs clean-release


clean-coverage:
	rm -rf "$(COVERAGE_DIR)/" "$(COVERAGE_OUT)"
clean-debug:
	rm -rf "$(DEBUG_DIR)/"
clean-docs:
	rm -rf "$(DOCS_DIR)/"
clean-release:
	rm -rf "$(RELEASE_DIR)/"


#---------------------------------------------------------------------------
.PHONY: nuke nuke-all nuke-npm

nuke: nuke-all
nuke-all: nuke-npm clean-all
nuke-npm:
	rm -rf node_modules/

#---------------------------------------------------------------------------
INSTALL_BIN_FILES := \
	gkcd-path-expand \
	gkcd-path-manage

INSTALL_ETC_FILES := \
	gkcd-path.bash

prefix-dirs:
	mkdir -p "$(PREFIX_DIR)/bin" "$(PREFIX_DIR)/etc"

install-debug: build-debug prefix-dirs install-scripts
	for PROG_EXE in $(INSTALL_BIN_FILES); do \
		cp "$(DEBUG_DIR)/bin/$${PROG_EXE}" "$(PREFIX_DIR)/bin/"
	done

install-release: build-release prefix-dirs install-scripts
	for PROG_EXE in $(INSTALL_BIN_FILES); do \
		strip "$(RELEASE_DIR)/bin/$${PROG_EXE}"; \
		cp    "$(RELEASE_DIR)/bin/$${PROG_EXE}" "$(PREFIX_DIR)/bin/"; \
	done

install-scripts: prefix-dirs
	for ETC_FILE in $(INSTALL_ETC_FILES); do \
		cp "./scripts/$${ETC_FILE}" "$(PREFIX_DIR)/etc/"; \
	done
