#!/bin/sh
# Fetches the llvm-hypeai release toolchain (clang+llvm built for the
# x86_64-unknown-hypeai target) into tools/llvm-hypeai.
# After extraction the kernel Makefile picks it up automatically.
set -e
cd "$(dirname "$0")/.."

DEST=tools/llvm-hypeai
if [ -x "$DEST/bin/clang++" ]; then
    echo "llvm-hypeai already present at $DEST"
    exit 0
fi

echo "resolving latest llvm-hypeai release asset..."
URL=$(curl -fsSL https://api.github.com/repos/XERCompany/llvm-hypeai/releases/latest \
    | grep -o '"browser_download_url": *"[^"]*linux[^"]*\.zip"' \
    | head -1 | cut -d'"' -f4)
if [ -z "$URL" ]; then
    echo "no linux release asset found yet — check https://github.com/XERCompany/llvm-hypeai/releases" >&2
    exit 1
fi
echo "downloading $URL"
mkdir -p "$DEST"
curl -fsSL "$URL" -o /tmp/llvm-hypeai.zip
unzip -q -o /tmp/llvm-hypeai.zip -d "$DEST"
rm -f /tmp/llvm-hypeai.zip
echo "toolchain ready at $DEST — rebuild with ./build.sh"
