# shellcheck shell=bash
############################################################################
# Source this file to define the gkcd function.
# Requires gkcd-path-expand and gkcd-path-manage to be in PATH.
############################################################################


#---------------------------------------------------------------------------
gkcd_log() {
    local sev="$1"; shift
    printf 'gkcd [%s] %s\n' "${sev^^}" "$*" >&2
    return 0
}

#---------------------------------------------------------------------------
gkcd_usage() {
    local usage
    usage=$(cat <<'HELP_END'
GKCD Path Changer
Usage: gkcd [<options>] [<expression>]

Options:
    -C    List available command expansions.
    -E    Run gkcd-path-expand passing along any following arguments.
    -M    Run gkcd-path-manage passing along any following arguments.
    -P    List available path expansions.
    -x    Show the directory expansion, but do NOT change into it.

    -D    Turn on debugging logging.
    -h    Show this help and exit.
    -v    Show versioning information and exit.

HELP_END
)
    if [ $# -gt 0 ]; then
        printf '%s\n' "$usage" >&2
        gkcd_log ERROR "$*"
        return 1
    fi
    printf '%s\n' "$usage"
}


#---------------------------------------------------------------------------
gkcd() {
    # No args — behave like cd and go home.
    if [ $# -eq 0 ]; then
        if ! cd; then
            gkcd_log ERROR 'failed to change to home directory'
            return 1
        fi
        pwd
        return 0
    fi

    # Handle long options before getopts (which only handles single-char options).
    case "$1" in
        --help)    gkcd_usage; return $? ;;
        --version) gkcd-path-expand --version; return $? ;;
    esac

    local show_only=0
    OPTIND=1
    while getopts ':CEMPxDhv' OPTCUR; do case "$OPTCUR" in
        D) export LOG_LEVEL=debug ;;

        E) shift $((OPTIND - 1)); gkcd-path-expand "$@"; return $? ;;
        M) shift $((OPTIND - 1)); gkcd-path-manage "$@"; return $? ;;

        C) shift $((OPTIND - 1)); gkcd-path-manage command ls "$@"; return $? ;;
        P) shift $((OPTIND - 1)); gkcd-path-manage path ls "$@"; return $? ;;

        x) show_only=1 ;;
        v) gkcd-path-expand --version; return $? ;;
        h) gkcd_usage; return $? ;;
        *) gkcd_usage "Invalid Option: '-$OPTARG'"; return 1 ;;
    esac; done
    shift $((OPTIND - 1))

    if [ $# -ne 1 ]; then
        gkcd_usage "wrong number of arguments"
        return 1
    fi

    local expression="$1"

    local product
    if ! product=$(gkcd-path-expand "$expression"); then
        gkcd_log ERROR "$expression: no such lookup or directory"
        return 1
    fi

    if [ $show_only -gt 0 ]; then
        printf 'gkcd [info] "%s" -> "%s"\n' "$expression" "$product" >&2
        pwd
        return 0
    fi

    if ! cd -- "$product"; then
        gkcd_log ERROR "$product: failed to change directory"
        pwd
        return 1
    fi

    pwd
}

alias cw=gkcd
