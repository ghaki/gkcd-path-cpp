# How To Build

## Build Requirements

| Name           | Version | Description                                                                                                   |
| :------------- | :------ | :------------------------------------------------------------------------------------------------------------ |
| cmake          | ≥ 3.16  | Configures and drives the build; fetches spdlog and GoogleTest via `FetchContent`                             |
| C++17 compiler | —       | GCC ≥ 7, Clang ≥ 5, or any compiler with C++17 support; also needs a C99 compiler for the SQLite amalgamation |
| make           | —       | Thin wrapper around cmake; provides `build`, `test`, `clean`, and `pretty` targets                            |
| git            | —       | Required by cmake `FetchContent` to clone spdlog and GoogleTest at configure time                             |

These should be be installed using your system package manager.  (e.g. `apt install git`, `brew install git`)

**Usage:**

```sh
make configure
make build
```

## Tests Requirements

| Name      | Version  | Description                                                  |
| :-------- | :------- | :----------------------------------------------------------- |
| shellspec | ≥ 0.28.1 | Runs the ShellSpec test suite in `spec/` (`make test-shell`) |
| bash      | ≥ 4.0    | Shell interpreter for `scripts/gkcd-path.bash` and ShellSpec |

**Usage:**

```sh
make test-shell
```

## Coverage Requirements

| Name            | Version | Description                                                                                      |
| :-------------- | :------ | :----------------------------------------------------------------------------------------------- |
| gcovr           | ≥ 7.0   | Collects gcov data and generates an HTML report in `coverage/`; install with `pip install gcovr` |
| gcov / llvm-cov | —       | Reads `.gcno`/`.gcda` files produced by `--coverage`; GCC ships `gcov`, Clang ships `llvm-cov`   |

Coverage is compiler-agnostic. The `GCOV` Makefile variable selects the tool gcovr calls (default `gcov`):

**Usage:**

```sh
make coverage                        # GCC
make coverage GCOV="llvm-cov gcov"   # Clang
```

## Documentation (Optional)

| Name    | Version | Description                                                           |
| :------ | :------ | :-------------------------------------------------------------------- |
| doxygen | —       | Generates HTML docs from `///` comments in source files (`make docs`) |

Install via your system package manager (e.g. `apt install doxygen`, `brew install doxygen`).
Configuration is in `Doxyfile`; output goes to `docs/html/index.html`.

```sh
make docs        # generate HTML docs
make clean-docs  # remove docs/
```

## Code and Document Formatting (Optional)

| Name          | Version | Description                                                                           |
| :------------ | :------ | :------------------------------------------------------------------------------------ |
| clang-format  | —       | Formats C++ source files using the Chromium style (`make pretty-cpp`)                 |
| prettier      | —       | See "NodeJS Package" section |

**Tool clang-format:**

Install `clang-format` via your system package manager (e.g. `apt install clang-format`, `brew install clang-format`).
The style is passed on the command line (`--style=Chromium`); no `.clang-format` file is needed.

**Usage:**

```sh
make pretty-cpp       # format all *.cpp and *.h under src/ and tests/
make pretty-markdown  # format all *.md files
make pretty           # format C++ and Markdown together
```

## NodeJS Packages (Optional)

| Name     | Version | Description                                                               |
| :------- | :------ | :------------------------------------------------------------------------ |
| Node.js  | ≥ 16    | JavaScript runtime required by npm/npx                                    |
| npm      | —       | Installs dev dependencies (`npm install`); used by `make pretty`          |
| prettier | 3.9.10  | Formats Markdown files (`make pretty-markdown`); pinned in `package.json` |

**Usage:**

```sh
npm install --include=dev
```

## Python Packages (Optional)

| Name            | Version | Description                                                                                                   |
| :-------------- | :------ | :------------------------------------------------------------------------------------------------------------ |
| bump-my-version | —       | Updates the version string in `CMakeLists.txt` and `package.json`; install with `pip install bump-my-version` |

**Usage:**

```sh
bump-my-version bump patch   # 0.1.0 → 0.1.1
bump-my-version bump minor   # 0.1.0 → 0.2.0
bump-my-version bump major   # 0.1.0 → 1.0.0
```

Configuration is in `.bumpversion.toml`. Each bump commits and tags the repo.

## Vendor Dependencies (no install required)

| Name                | Version | Description                                                    |
| :------------------ | :------ | :------------------------------------------------------------- |
| SQLite amalgamation | 3.53.1  | Bundled in `third_party/sqlite/`; compiled as a static library |
| spdlog              | 1.15.3  | Fetched automatically by cmake at configure time               |
| GoogleTest          | 1.14.0  | Fetched automatically by cmake at configure time               |
| CLI11               | 2.4.2   | Header-only; bundled in `third_party/CLI11.hpp`                |
