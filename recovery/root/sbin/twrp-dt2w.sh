#!/sbin/sh
# tap_to_wake appears when the touch driver finishes probing.
node=/sys/devices/virtual/input/lge_touch/tap_to_wake
try=0
while [ "$try" -lt 30 ]; do
    if [ -e "$node" ]; then
        echo 1 > "$node"
        exit 0
    fi
    try=$((try + 1))
    sleep 1
done
exit 0
