#!/usr/bin/env bash
set -euo pipefail

brew install create-dmg
# Homebrew no longer bottles ccache for Intel Macs. Use the universal release.
archive="$RUNNER_TEMP/ccache.tar.gz"
curl --fail --location --retry 3 -o "$archive" \
    https://github.com/ccache/ccache/releases/download/v4.14.4/ccache-4.14.4-darwin.tar.gz
echo "de1429cbcd37d761c5b01153aa99f6f7df7b9a6796d0bd6661bea72782954c72  $archive" | shasum -a 256 -c -
tar -xzf "$archive" -C "$RUNNER_TEMP" ccache-4.14.4-darwin/ccache
bin="$RUNNER_TEMP/ccache-4.14.4-darwin"
echo "$bin" >> "$GITHUB_PATH"
export PATH="$bin:$PATH"
ccache --version
ccache --set-config=compiler_check=content
