#!/bin/bash

echo "=== IO DELAYER: USERSpace + KERNEL LAYER DEMO ==="
echo "This shows how userspace syscalls become VFS calls in the kernel"
echo "Your io-delayer module intercepts at: syscall → ksys_* → vfs_*"
echo ""

# Check module status
if lsmod | grep -q io_delayer; then
    echo "✓ io-delayer module: ACTIVE (delay: $(cat /sys/kernel/io_delayer/delay_us 2>/dev/null || echo 'unknown')μs)"
else
    echo "✗ io-delayer module: NOT LOADED"
    echo "Run: sudo make load"
    exit 1
fi
echo ""

echo "=== LAYER 1: USERSPACE SYSCALLS ==="
echo "Running: strace -tt -e trace=write dd if=/dev/zero of=/tmp/demo count=2 bs=1k"
echo ""

# Run strace to show userspace syscalls
strace -tt -e trace=write dd if=/dev/zero of=/tmp/demo count=2 bs=1k 2>&1 | head -10

echo ""
echo "=== LAYER 2: KERNEL VFS CALLS (from the dd command above) ==="
echo "Notice how each write() syscall becomes a vfs_write() kernel call"
echo ""

# Setup ftrace to capture the VFS calls from the dd command
echo 0 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null
echo | sudo tee /sys/kernel/debug/tracing/trace >/dev/null
echo "vfs_write" | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter >/dev/null
echo function | sudo tee /sys/kernel/debug/tracing/current_tracer >/dev/null
echo 1 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null

# Run the same I/O operation
dd if=/dev/zero of=/tmp/demo2 count=2 bs=1k >/dev/null 2>&1

# Show the kernel trace
echo "Kernel VFS calls from dd command:"
sudo cat /sys/kernel/debug/tracing/trace | grep vfs_write | tail -5

echo ""
echo "=== CONCLUSION ==="
echo "Every userspace write() → kernel vfs_write() → YOUR MODULE intercepts it!"
echo "The io-delayer sits between the syscall layer and VFS layer."
echo ""
echo "Try: ./latency_demo.sh    # See timing impact"
echo "Try: ./trace_io_layers.sh # Full tracing options"
