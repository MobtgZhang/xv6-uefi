#!/bin/bash
set -e

ARCH="${1:-x86_64}"

echo "Building for architecture: $ARCH"
make ARCH="$ARCH" all

echo ""
echo "Starting QEMU for $ARCH with UEFI firmware..."
echo "Press Ctrl-A X to exit QEMU"
echo ""

make ARCH="$ARCH" run
