# IO Delayer

A Linux kernel module that demonstrates IO delays for performance testing, similar to how antivirus software can impact system performance.

## Overview

The IO Delayer kernel module intercepts file operations (open, read, write) and adds configurable delays to simulate the performance impact of security software or other filtering systems. This is useful for:

- Performance testing and benchmarking
- Demonstrating the impact of security software on IO operations
- Educational purposes to understand kernel module development

## Features

- **Configurable delays**: Set delays from 0 to millions of microseconds
- **Runtime configuration**: Change delay values without unloading the module

## Installation

### Quick Installation

```bash
# Clone or download the project
cd io-delayer

# Run the installation script (requires root)
sudo ./install.sh
```

### Manual Installation

```bash
# Build the module and CLI tool
make all

# Install (requires root)
sudo make install

# Load the module
sudo make load
```

## Usage

### Using the CLI Tool

The `io-delayer-cli` tool allows you to view and modify the delay settings:

```bash
# Check current delay setting
sudo ./io-delayer-cli get
# Output: Current IO delay: 0 microseconds

# Set a 1 millisecond delay for each IO operation
sudo ./io-delayer-cli set 1000

# Set a 10 microsecond delay
sudo ./io-delayer-cli set 10

# Disable delays (default)
sudo ./io-delayer-cli set 0
```

### Using Sysfs Directly

You can also interact with the module directly via sysfs:

```bash
# Check current delay
cat /sys/kernel/io_delayer/delay_us

# Set new delay (in microseconds)
echo 500 > /sys/kernel/io_delayer/delay_us
```

## How It Works

The module uses kprobes to intercept file operations at the VFS layer:

1. Hooks functions: **`vfs_read`**, **`vfs_write`**, **`do_sys_open`**
2. Each hook adds an optional `udelay(io_delay_us)` before returning

This simulates an antivirus-like filter sitting between syscalls and the filesystem.

## Module Parameters

When loading the module, you can set the initial delay:

```bash
# Load with 100 microsecond delay
sudo insmod io_delayer.ko io_delay_us=100
```

## Uninstallation

### Quick Uninstallation

```bash
sudo ./uninstall.sh
```

### Manual Uninstallation

```bash
# Unload the module
sudo make unload

# Uninstall
sudo make uninstall

# Clean build files
make clean
```

## Troubleshooting / Testing / Study Guide

This section focuses on proving that the module sits in the I/O path and how to observe it with standard Linux tooling.

### 1) Verify module is loaded and delay is set

```bash
lsmod | grep io_delayer
cat /sys/kernel/io_delayer/delay_us
```

### 2) Verify io-delayer functions are exposed to ftrace

```bash
# List filterable functions and grep for our module
cat /sys/kernel/debug/tracing/available_filter_functions | grep io_delayer

# Expected examples:
# pre_handler_vfs_read [io_delayer]
# pre_handler_vfs_write [io_delayer]
# pre_handler_do_sys_open [io_delayer]
# delay_show [io_delayer]
# delay_store [io_delayer]
```

### 3) Trace only the module’s handlers with ftrace

```bash
# Set the ftrace filter to our handlers
echo "pre_handler_vfs_read pre_handler_vfs_write pre_handler_do_sys_open" | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter

# Use the simple function tracer
echo function | sudo tee /sys/kernel/debug/tracing/current_tracer

# Turn tracing on and watch live
sudo cat /sys/kernel/debug/tracing/trace_pipe

# In another terminal, generate I/O:
#   echo test > /tmp/t
#   cat /tmp/t > /dev/null
```

You should see entries for our `pre_handler_*` functions whenever I/O happens.

### 4) Trace the VFS layer (where the module hooks)

```bash
# Filter to VFS functions
echo "vfs_read vfs_write do_sys_open" | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter
echo function | sudo tee /sys/kernel/debug/tracing/current_tracer
echo 1 | sudo tee /sys/kernel/debug/tracing/tracing_on

# Trigger some I/O
echo test > /tmp/test.txt
cat /tmp/test.txt > /dev/null

# View captured events
sudo cat /sys/kernel/debug/tracing/trace | grep -E "(vfs_read|vfs_write|do_sys_open)"
```

This shows the exact kernel functions your module intercepts.

### 5) Add stack traces to see call origins

```bash
# Enable stack traces with the function tracer
echo 1 | sudo tee /sys/kernel/debug/tracing/options/stacktrace

# Run something that triggers I/O
ls -la /usr/bin/ | head -5

# Inspect stacks around VFS calls
sudo cat /sys/kernel/debug/tracing/trace | grep -A10 "vfs_"

# Optional: include per-function stack traces
echo 1 | sudo tee /sys/kernel/debug/tracing/options/func_stack_trace

# Optional (function graph): show only tail of long graphs
echo 1 | sudo tee /sys/kernel/debug/tracing/options/funcgraph-tail
```

With stack traces enabled, you can correlate userspace syscalls to kernel VFS functions.

### 6) Verify module symbols via kallsyms

```bash
grep "delayer" /proc/kallsyms

# Example output (addresses will differ):
# ffffffffc0xxxxxx t pre_handler_vfs_read     [io_delayer]
# ffffffffc0xxxxxx t pre_handler_vfs_write    [io_delayer]
# ffffffffc0xxxxxx t pre_handler_do_sys_open  [io_delayer]
# ffffffffc0xxxxxx d kp_vfs_read              [io_delayer]
# ffffffffc0xxxxxx d kp_vfs_write             [io_delayer]
# ffffffffc0xxxxxx d kp_do_sys_open           [io_delayer]
# ffffffffc0xxxxxx b io_delay_us              [io_delayer]
# ffffffffc0xxxxxx t io_delayer_init          [io_delayer]
# ffffffffc0xxxxxx t io_delayer_exit          [io_delayer]
```

This proves the module is loaded and its symbols are registered.

### 7) Userspace vs Kernel correlation (optional quick demos)

```bash
# Userspace: see read/write syscalls
strace -tt -e trace=read,write,open dd if=/dev/zero of=/tmp/demo bs=4k count=5 2>&1 | head -15

# Kernel: correlate with VFS layer
echo "vfs_read vfs_write do_sys_open" | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter
echo function | sudo tee /sys/kernel/debug/tracing/current_tracer
echo 1 | sudo tee /sys/kernel/debug/tracing/tracing_on
dd if=/dev/zero of=/tmp/demo2 bs=4k count=5 >/dev/null 2>&1
sudo cat /sys/kernel/debug/tracing/trace | grep -E "(vfs_read|vfs_write|do_sys_open)" | tail -20
```

### 8) Cleanup / disable tracing

```bash
echo nop | sudo tee /sys/kernel/debug/tracing/current_tracer
echo | sudo tee /sys/kernel/debug/tracing/set_ftrace_filter
echo 0 | sudo tee /sys/kernel/debug/tracing/tracing_on
echo | sudo tee /sys/kernel/debug/tracing/trace
cat /sys/kernel/debug/tracing/current_tracer
```

### Code Structure

- `io_delayer.c`: Main kernel module with kprobes on VFS functions
- `io-delayer-cli.c`: Userspace CLI tool
- `Makefile`: Build system for both kernel and userspace components
- `install.sh`/`uninstall.sh`: Installation scripts

## Security Considerations

- This module is for testing purposes only
- Adding delays to file operations can impact system performance and responsiveness
- Use with caution in production environments
- The module requires root privileges to load/unload

## License

MIT License - see `LICENSE` for full text.

Note: The kernel build may require declaring a GPL-compatible module license string to access GPL-only kernel symbols. This repository's code is licensed under MIT; module taint/exports are a kernel policy detail and do not change the repository license.

## Contributing

This is an educational project. Feel free to:

- Report bugs or issues
- Suggest improvements
- Submit patches for additional features

## Disclaimer

This software is provided as-is for educational and testing purposes. The author is not responsible for any performance degradation, system instability, or data loss caused by the use of this module.
