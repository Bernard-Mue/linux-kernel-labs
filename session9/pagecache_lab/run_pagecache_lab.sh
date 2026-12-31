#!/bin/bash
set -e

FILE=/tmp/pagecache_lab_file
SIZE_MB=10
DD_ARGS="bs=4K count=$((SIZE_MB * 1024 / 4))"
PAGE_LAB_DIR="$(cd "$(dirname "$0")" && pwd)"

echo "=== Page Cache Lab ==="

# 1. Create a 10 MB file
dd if=/dev/urandom of="$FILE" bs=1M count="$SIZE_MB" 2>/dev/null
sync

# 2. Drop page cache
echo "Cached before drop:"
grep -E '^Cached:' /proc/meminfo
sudo sync
echo 3 | sudo tee /proc/sys/vm/drop_caches > /dev/null
echo "Cached after drop:"
grep -E '^Cached:' /proc/meminfo
echo

# 3. Cold read (cache dropped)
echo "=== Cold read (page cache dropped) ==="
/usr/bin/time -f 'real=%e user=%U sys=%S' dd if="$FILE" of=/dev/null $DD_ARGS 2>&1
echo "Cached after cold read:"
grep -E '^Cached:' /proc/meminfo
echo

# 4. Warm read (page cache populated)
echo "=== Warm read (page cache populated) ==="
/usr/bin/time -f 'real=%e user=%U sys=%S' dd if="$FILE" of=/dev/null $DD_ARGS 2>&1
echo

# 5. Drop again, pre-warm with posix_fadvise(WILLNEED), then read
sudo sync
echo 3 | sudo tee /proc/sys/vm/drop_caches > /dev/null
echo "=== Pre-warm with posix_fadvise(WILLNEED) ==="
if [ -x "$PAGE_LAB_DIR/fadvise_prewarm" ]; then
    "$PAGE_LAB_DIR/fadvise_prewarm" "$FILE" WILLNEED
else
    echo "(fadvise_prewarm not built; run make in session9/pagecache_lab)"
fi
echo "=== Read after fadvise pre-warm ==="
/usr/bin/time -f 'real=%e user=%U sys=%S' dd if="$FILE" of=/dev/null $DD_ARGS 2>&1
echo

# 6. Cleanup
rm -f "$FILE"
