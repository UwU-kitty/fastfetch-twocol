#!/bin/sh
set -eu

SCRIPT_PATH=$0
case "$SCRIPT_PATH" in
    */*) DIR=$(cd "${SCRIPT_PATH%/*}" && pwd) ;;
    *)   DIR=$(pwd) ;;
esac

SRC="$DIR/render.c"
BIN="$DIR/render"

if [ ! -x "$BIN" ] || [ "$SRC" -nt "$BIN" ]; then
    if [ -w "$DIR" ]; then
        cc -O2 -Wall -Wextra "$SRC" -o "$BIN"
    else
        BIN="${XDG_CACHE_HOME:-$HOME/.cache}/fastfetch-render"
        mkdir -p "${BIN%/*}"
        if [ ! -x "$BIN" ] || [ "$SRC" -nt "$BIN" ]; then
            cc -O2 -Wall -Wextra "$SRC" -o "$BIN"
        fi
    fi
fi

USER_CFG_DIR="${XDG_CONFIG_HOME:-$HOME/.config}/fastfetch"

if [ -z "${LEFT:-}" ]; then
    if [ -f "$USER_CFG_DIR/fastfetch-left.jsonc" ]; then
        LEFT="$USER_CFG_DIR/fastfetch-left.jsonc"
    else
        LEFT="$DIR/fastfetch-left.jsonc"
    fi
fi

if [ -z "${RIGHT:-}" ]; then
    if [ -f "$USER_CFG_DIR/fastfetch-right.jsonc" ]; then
        RIGHT="$USER_CFG_DIR/fastfetch-right.jsonc"
    else
        RIGHT="$DIR/fastfetch-right.jsonc"
    fi
fi

if [ -z "${LOGO_CFG:-}" ]; then
    if [ -f "$USER_CFG_DIR/fastfetch-logo.jsonc" ]; then
        LOGO_CFG="$USER_CFG_DIR/fastfetch-logo.jsonc"
    else
        LOGO_CFG="$DIR/fastfetch-logo.jsonc"
    fi
fi

if [ -z "${THEME:-}" ]; then
    if [ -f "$USER_CFG_DIR/theme.conf" ]; then
        THEME="$USER_CFG_DIR/theme.conf"
    else
        THEME="$DIR/theme.conf"
    fi
fi

GAP="${GAP:-2}"
FF="${FASTFETCH:-fastfetch}"

TMP_DIR=$(mktemp -d)
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

"$FF" --config "$LOGO_CFG" --logo-type builtin --pipe false > "$TMP_DIR/logo.txt"
"$FF" --config "$LEFT" --pipe true > "$TMP_DIR/left.txt"
"$FF" --config "$RIGHT" --pipe true > "$TMP_DIR/right.txt"

TERM_COLS=$(stty size < /dev/tty 2>/dev/null | awk '{print $2}' || true)
if [ -z "$TERM_COLS" ] || [ "$TERM_COLS" -le 0 ] 2>/dev/null; then
    TERM_COLS=$(tput cols 2>/dev/null || echo 135)
fi

exec "$BIN" "$TMP_DIR/logo.txt" "$TMP_DIR/left.txt" "$TMP_DIR/right.txt" "$TERM_COLS" "$GAP" "$THEME"
