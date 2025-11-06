#!/bin/bash

# IO Delayer Uninstallation Script

set -e

echo "IO Delayer Uninstallation Script"
echo "================================"

# Check if running as root
if [[ $EUID -ne 0 ]]; then
   echo "This script must be run as root (use sudo)" >&2
   exit 1
fi

echo "Unloading kernel module..."
make unload 2>/dev/null || echo "Module was not loaded"

echo "Uninstalling kernel module and CLI tool..."
make uninstall

echo "Cleaning build files..."
make clean

echo ""
echo "Uninstallation completed successfully!"
echo "The IO delayer has been completely removed from the system."
