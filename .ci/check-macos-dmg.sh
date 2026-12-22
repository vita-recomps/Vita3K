#!/usr/bin/env bash
set -euo pipefail

arch="$1"
mount="$(mktemp -d)"
hdiutil attach -readonly -nobrowse -mountpoint "$mount" "$2"
trap 'hdiutil detach "$mount"' EXIT
app="$mount/Vita3K.app/Contents"
lipo -info "$app/MacOS/Vita3K"
lipo "$app/MacOS/Vita3K" -verify_arch "$arch"
count=0
while IFS= read -r -d '' file; do
    if [[ "$(file -b "$file")" == *Mach-O* ]]; then
        lipo "$file" -verify_arch "$arch" || { echo "Missing $arch in $file"; exit 1; }
        count=$((count + 1))
    fi
done < <(find "$app" -type f -print0)
echo "Verified $arch in $count Mach-O files"
test "$count" -gt 1
