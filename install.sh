#!/bin/bash

# IO Delayer Installation Script

set -e

echo "IO Delayer Installation Script"
echo "=============================="

# Check if running as root
if [[ $EUID -ne 0 ]]; then
   echo "This script must be run as root (use sudo)" >&2
   exit 1
fi

# Check if kernel headers are available
if [[ ! -d "/lib/modules/$(uname -r)/build" ]]; then
    echo "Error: Kernel headers not found. Please install kernel development packages."
    echo "On Debian/Ubuntu: sudo apt-get install linux-headers-$(uname -r)"
    exit 1
fi

echo "Building kernel module and CLI tool..."
make clean
make all

echo "Installing kernel module..."
make install

echo "Loading kernel module..."
make load

echo ""
echo "Installation completed successfully!"
echo ""
echo "Usage:"
echo "  - Check current delay: sudo ./io-delayer-cli get"
echo "  - Set delay to 1000us (1ms): sudo ./io-delayer-cli set 1000"
echo "  - Disable delays: sudo ./io-delayer-cli set 0"
echo ""
echo "The module is now active and will add delays to file operations."
echo "Use 'sudo make unload' to temporarily disable, or 'sudo make uninstall' to remove completely."
