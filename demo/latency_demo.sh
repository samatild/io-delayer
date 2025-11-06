#!/bin/bash

IO_DELAYER_CLI="/usr/local/bin/io-delayer-cli"

echo '=== IO LATENCY DEMONSTRATION ==='
echo 'This script demonstrates the impact of io-delayer on disk I/O latency'
echo

# Function to measure latency
measure_latency() {
    local delay=$1
    echo "Setting delay to ${delay} microseconds..."
    sudo "$IO_DELAYER_CLI" set "$delay" 2>/dev/null || echo "Warning: Could not set delay (module loaded?)"

    echo -n "Latency test: "
    local start=$(date +%s%N)
    dd if=/dev/zero of=/tmp/test_latency bs=4k count=100 conv=fdatasync >/dev/null 2>&1
    local end=$(date +%s%N)
    local elapsed=$(( (end - start) / 1000000 ))  # Convert to milliseconds
    echo "${elapsed}ms for 400KB write"
    rm -f /tmp/test_latency
}

echo '1. Baseline (no delay):'
measure_latency 0
echo

echo '2. With 100 microsecond delay:'
measure_latency 100
echo

echo '3. With 1000 microsecond delay (1ms):'
measure_latency 1000
echo

echo '4. With 10000 microsecond delay (10ms):'
measure_latency 10000
echo

echo 'Notice how each file operation gets delayed!'
echo 'This simulates antivirus scanning or other I/O filtering.'
