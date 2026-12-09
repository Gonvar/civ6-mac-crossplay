#!/bin/sh
# Adds local loopback aliases (127.0.0.2 - 127.0.0.5) on lo0 so civ6-eos-bridge
# and Civ VI can coexist on UDP port 62056 without colliding.
# Run once after each reboot (requires sudo).
set -e

for i in 2 3 4 5; do
    ip="127.0.0.$i"
    if ! ifconfig lo0 | grep -q "inet $ip "; then
        echo "Adding loopback alias $ip on lo0..."
        sudo ifconfig lo0 alias "$ip" up
    else
        echo "Loopback alias $ip already active."
    fi
done
echo "Done."
