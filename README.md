# gkcd-path-cpp

A shell navigation tool that lets you define short named aliases for directories
and jump to them by name from anywhere.

## How it works

You store **pathway symbols** — a short nickname paired with
a **pathway expression** (e.g. `dl` → `~/Downloads`).
The `gkcd` shell function resolves the pathway expression
to a **pathway product** and changes into it.

```sh
gkcd-path-manage pathway set dl -d Downloads -x ~/Downloads
gkcd dl           # cd ~/Downloads
gkcd dl/projects  # cd ~/Downloads/projects
```

Expressions support environment variables (`$HOME/src`), dot expansion
(`...` → `../..`), `~` (home), `-` (previous directory), and `^` (git repo root).

## Components

| Component | Description |
|---|---|
| `gkcd-path-manage` | Manages pathways and commands in a SQLite database |
| `gkcd-path-expand` | Resolves a pathway expression to an absolute directory path |
| `scripts/gkcd-path.bash` / `.zsh` | Shell wrapper; source to get the `gkcd` function |

## Setup

```sh
# Build
make setup
make build
# Add to PATH
export PATH="$PWD/build/bin:$PATH"

# Source the shell wrapper (bash or zsh)
source scripts/gkcd-path.bash
```

The database defaults to `$HOME/.local/state/gkcd-paths.db`. Override with
`GKCD_DATABASE`.

## gkcd function

```
gkcd [<expression>]   Resolve expression and cd into it; prints the directory
gkcd                  cd $HOME (like bare cd)
gkcd -P               List stored path lookups
gkcd -C               List stored expansion commands
gkcd -M <args>        Pass arguments directly to gkcd-path-manage
```

## Building and testing

```sh
make            # build
make test       # C++ (GoogleTest) + shell (ShellSpec)
make test-cpp   # C++ tests only
make test-shell # ShellSpec tests only
make clean      # remove build/
```

## Development Requirements

| package | explanation |
| :------ | :---------- |
| cmake   | needed for C++ executable building |
| make    | needed for common dev tasks: eg, clean |
| npm     | needed for dev tasks: eg, prettier |
