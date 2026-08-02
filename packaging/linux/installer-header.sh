#!/bin/sh
set -eu

product="Makoto Engine"
version="@VERSION@"
prefix="/usr/local"
mode="install"

usage() {
    printf '%s\n' "Makoto Engine ${version} setup"
    printf '%s\n' "Usage: $0 [--prefix PATH] [--uninstall]"
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --prefix)
            [ "$#" -ge 2 ] || { printf '%s\n' "--prefix requires a path" >&2; exit 2; }
            prefix=$2
            shift 2
            ;;
        --uninstall)
            mode="uninstall"
            shift
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        *)
            printf '%s\n' "Unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

case "$prefix" in
    ""|/|.|..)
        printf '%s\n' "Refusing unsafe installation prefix: $prefix" >&2
        exit 2
        ;;
esac

manifest="$prefix/share/makoto-engine/install-manifest.txt"

if [ "$mode" = "uninstall" ]; then
    if [ ! -f "$manifest" ]; then
        printf '%s\n' "No Makoto Engine installation manifest found under $prefix" >&2
        exit 1
    fi
    while IFS= read -r entry; do
        [ -n "$entry" ] && rm -f "$prefix/$entry"
    done < "$manifest"
    rm -f "$manifest"
    rmdir "$prefix/share/makoto-engine" 2>/dev/null || true
    printf '%s\n' "$product ${version} was removed from $prefix"
    exit 0
fi

archive_line=$(awk '/^__MAKOTO_ARCHIVE_BELOW__$/ { print NR + 1; exit }' "$0")
[ -n "$archive_line" ] || { printf '%s\n' "Installer payload is missing" >&2; exit 1; }

temporary_directory=$(mktemp -d)
trap 'rm -rf "$temporary_directory"' EXIT HUP INT TERM
archive="$temporary_directory/payload.tar.gz"
tail -n "+$archive_line" "$0" > "$archive"

if tar -tzf "$archive" | grep -Eq '(^/|(^|/)\.\.(/|$))'; then
    printf '%s\n' "Installer payload contains an unsafe path" >&2
    exit 1
fi

mkdir -p "$prefix" "$prefix/share/makoto-engine"
tar -tzf "$archive" | sed -e 's#^\./##' -e '/\/$/d' > "$manifest.tmp"
tar -xzf "$archive" -C "$prefix"
mv "$manifest.tmp" "$manifest"
printf '%s\n' "$product ${version} installed under $prefix"
printf '%s\n' "Run: $prefix/bin/makoto-doctor doctor"
exit 0

__MAKOTO_ARCHIVE_BELOW__
