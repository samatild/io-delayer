#!/bin/bash

# IO Delayer Multi-Layer Tracing Script
# Demonstrates the complete I/O flow: Userspace -> Kernel -> VFS -> Module

echo "=== IO DELAYER MULTI-LAYER TRACING ==="
echo "This script shows I/O operations at all layers"
echo ""

# Function to setup ftrace
setup_ftrace() {
    echo "Setting up ftrace for VFS layer..."
    echo 0 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null
    echo "vfs_read vfs_write do_sys_open" | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter >/dev/null
    echo function | sudo tee /sys/kernel/debug/tracing/current_tracer >/dev/null
    echo 1 | sudo tee /sys/kernel/debug/tracing/options/stacktrace >/dev/null
    echo 1 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null
}

# Function to show current module status
show_module_status() {
    echo "=== MODULE STATUS ==="
    if lsmod | grep -q io_delayer; then
        echo "✓ io-delayer module: LOADED"
        echo "Current delay: $(cat /sys/kernel/io_delayer/delay_us 2>/dev/null || echo 'N/A') microseconds"
    else
        echo "✗ io-delayer module: NOT LOADED"
    fi
    echo ""
}

# Function to demonstrate layer 1: Userspace syscalls
trace_userspace() {
    echo "=== LAYER 1: USERSPACE SYSCALLS ==="
    echo "Running: strace -e trace=read,write,open dd if=/dev/zero of=/tmp/demo bs=4k count=5"
    echo ""

    strace -tt -e trace=read,write,open dd if=/dev/zero of=/tmp/demo bs=4k count=5 2>&1
    echo ""
}

# Function to show layer 2: Kernel VFS calls
trace_kernel() {
    echo "=== LAYER 2: KERNEL VFS LAYER ==="
    echo "Ftrace output (vfs_read, vfs_write, do_sys_open calls):"
    echo ""

    # Clear previous trace
    echo 0 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null
    echo | sudo tee /sys/kernel/debug/tracing/trace >/dev/null
    echo 1 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null

    # Run a simple I/O operation
    echo "Running simple I/O: echo 'test' > /tmp/test.txt && cat /tmp/test.txt > /dev/null"
    echo "test" > /tmp/test.txt
    cat /tmp/test.txt > /dev/null

    # Show the trace
    sudo cat /sys/kernel/debug/tracing/trace | grep -E "(vfs_read|vfs_write|do_sys_open)" | head -20
    echo ""
}

# Function to correlate layers
show_correlation() {
    echo "=== LAYER CORRELATION ==="
    echo "How the layers connect:"
    echo ""
    echo "1. Userspace: write() syscall"
    echo "   ↓"
    echo "2. Kernel: syscall_write() → ksys_write() → vfs_write() ← [IO-DELAY MODULE]"
    echo "   ↓"
    echo "3. VFS Layer: Filesystem-specific write operations"
    echo "   ↓"
    echo "4. Block Layer: I/O submission to disk controller"
    echo ""
    echo "Your module intercepts at the VFS level (step 2→3)"
    echo "Every file read/write must pass through vfs_read/vfs_write!"
    echo ""
}

# Function to show real-time monitoring
monitor_realtime() {
    echo "=== REAL-TIME MONITORING ==="
    echo "Starting real-time ftrace monitoring (Ctrl+C to stop)"
    echo "Run I/O commands in another terminal to see live traces"
    echo ""

    # Setup for real-time monitoring
    echo 0 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null
    echo | sudo tee /sys/kernel/debug/tracing/trace >/dev/null
    echo "vfs_read vfs_write do_sys_open" | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter >/dev/null
    echo function | sudo tee /sys/kernel/debug/tracing/current_tracer >/dev/null
    echo 0 | sudo tee /sys/kernel/debug/tracing/options/stacktrace >/dev/null  # Disable for cleaner output
    echo 1 | sudo tee /sys/kernel/debug/tracing/tracing_on >/dev/null

    echo "Monitoring for 30 seconds... (run 'echo test > file.txt' in another terminal)"
    timeout 30 sudo cat /sys/kernel/debug/tracing/trace_pipe | grep -E "(vfs_read|vfs_write|do_sys_open)" || true

    echo ""
    echo "Real-time monitoring complete."
}

# Main menu
case "${1:-demo}" in
    "status")
        show_module_status
        ;;
    "userspace")
        trace_userspace
        ;;
    "kernel")
        setup_ftrace
        trace_kernel
        ;;
    "correlation")
        show_correlation
        ;;
    "monitor")
        monitor_realtime
        ;;
    "demo")
        show_module_status
        show_correlation
        echo "Choose a tracing mode:"
        echo "  $0 userspace  - Show userspace syscalls"
        echo "  $0 kernel     - Show kernel VFS calls"
        echo "  $0 monitor    - Real-time monitoring"
        echo "  $0 status     - Show module status"
        echo ""
        ;;
    *)
        echo "Usage: $0 [demo|status|userspace|kernel|monitor|correlation]"
        echo ""
        echo "Examples:"
        echo "  $0 demo        - Show overview and options"
        echo "  $0 monitor     - Start real-time I/O monitoring"
        echo "  $0 userspace   - Trace userspace syscalls"
        echo ""
        ;;
esac
