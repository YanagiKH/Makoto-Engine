#!/bin/sh
set -eu

if [ "$#" -ne 3 ]; then
    printf '%s\n' "Usage: $0 STAGING_DIRECTORY OUTPUT_FILE VERSION" >&2
    exit 2
fi

staging=$1
output=$2
version=$3

[ -d "$staging" ] || { printf '%s\n' "Staging directory does not exist: $staging" >&2; exit 2; }
case "$output" in
    ""|/|.) printf '%s\n' "Unsafe output path: $output" >&2; exit 2 ;;
esac

temporary_directory=$(mktemp -d)
trap 'rm -rf "$temporary_directory"' EXIT HUP INT TERM
header="$temporary_directory/header.sh"
archive="$temporary_directory/payload.tar.gz"

sed "s/@VERSION@/$version/g" packaging/linux/installer-header.sh > "$header"
tar -C "$staging" -czf "$archive" .
mkdir -p "$(dirname "$output")"
cat "$header" "$archive" > "$output"
chmod 0755 "$output"
printf '%s\n' "Created $output"

