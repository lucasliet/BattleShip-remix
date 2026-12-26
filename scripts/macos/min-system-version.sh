#!/usr/bin/env bash
# Prints the lowest macOS version that can load every Mach-O file under a path: the highest minimum version among them.
# The packaging scripts write it to LSMinimumSystemVersion, so Finder refuses an older system instead of dyld crashing.
#
# Usage: scripts/macos/min-system-version.sh <file or directory>

set -euo pipefail

[[ $# -eq 1 && -e "$1" ]] || { echo "usage: $0 <existing file or directory>" >&2; exit 2; }

min_versions() {
    find "$1" -type f -print0 | while IFS= read -r -d '' path; do
        [[ "$(file -b "$path")" == *Mach-O* ]] || continue
        otool -l "$path" | awk '
            $1 == "cmd" { command = $2 }
            command == "LC_BUILD_VERSION" && $1 == "minos" { print $2 }
            command == "LC_VERSION_MIN_MACOSX" && $1 == "version" { print $2 }'
    done
}

highest="$(min_versions "$1" | sort -t. -k1,1n -k2,2n -k3,3n | tail -1)"
[[ "$highest" =~ ^[0-9]+(\.[0-9]+)*$ ]] || { echo "ERROR: no Mach-O file with a minimum macOS version under $1" >&2; exit 1; }
echo "$highest"
