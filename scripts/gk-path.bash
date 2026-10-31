# Source this file to define the gkcd function.
# Requires gk-path-calc and gk-path-mgr to be in PATH.

gkcd() {
    # -M: pass remaining arguments to gk-path-mgr.
    if [[ $1 == -M ]]; then
        shift
        gk-path-mgr "$@"
        return $?
    fi

    # No args — behave like cd and go home.
    if [[ $# -eq 0 ]]; then
        if ! cd; then
            printf 'gkcd [error] failed to change to home directory\n' >&2
            return 1
        fi
        pwd
        return 0
    fi

    # Wrong number of args — let gk-path-calc print usage.
    if [[ $# -ne 1 ]]; then
        gk-path-calc "$@"
        return $?
    fi

    # Pass-through options (-h, --help, -v, --version, ...).
    # Uses -?* so that bare '-' (OLDPWD shorthand) is treated as an expression.
    if [[ $1 == -?* ]]; then
        gk-path-calc "$1"
        return $?
    fi

    local dir
    if ! dir=$(gk-path-calc "$1"); then
        printf 'gkcd [error] %s: no such lookup or directory\n' "$1" >&2
        return 1
    fi
    if ! cd -- "$dir"; then
        printf 'gkcd [error] %s: failed to change directory\n' "$dir" >&2
        return 1
    fi
    pwd
}

alias cw=gkcd
