#!/bin/bash
set -e

MOD_DIR="$(cd "$(dirname "$0")" && pwd)"
FILE="/var/tmp/page_cache_lab_test"
PREWARM="$MOD_DIR/../pagecache_lab/fadvise_prewarm"

echo "=== Page Cache Kernel Module Lab ==="

# Ensure module is not already loaded
sudo rmmod page_cache_lab 2>/dev/null || true

# 1. Create a 4-page (16 KiB) test file on disk-backed fs (/var/tmp)
dd if=/dev/zero of="$FILE" bs=4K count=4 2>/dev/null
sync

# 2. Drop caches and load module pointing at $FILE
sudo sync
echo 3 | sudo tee /proc/sys/vm/drop_caches > /dev/null
sudo insmod "$MOD_DIR/page_cache_lab.ko" path="$FILE"

echo
echo "=== 1. After drop_caches (file should NOT be cached) ==="
cat /proc/page_cache_lab

# 3. Read the file to populate the page cache
echo
echo "=== 2. Reading file via dd (populates page cache) ==="
dd if="$FILE" of=/dev/null bs=4K count=4 2>/dev/null

echo
echo "=== 3. After read (pages 0..3 should be cached) ==="
cat /proc/page_cache_lab

# 4. Drop caches again
echo
echo "=== 4. Dropping caches again ==="
sudo sync
echo 3 | sudo tee /proc/sys/vm/drop_caches > /dev/null

echo
echo "=== 5. After second drop_caches (pages gone again) ==="
cat /proc/page_cache_lab

# 5. Pre-warm using fadvise(WILLNEED) if built, else mmap/dd read
echo
echo "=== 6. Pre-warming with fadvise(WILLNEED) ==="
if [ -x "$PREWARM" ]; then
    "$PREWARM" "$FILE" WILLNEED
    sleep 0.2
else
    echo "(fadvise_prewarm not built; using dd read instead)"
    dd if="$FILE" of=/dev/null bs=4K count=4 2>/dev/null
fi

echo
echo "=== 7. After pre-warm (pages should be cached again) ==="
cat /proc/page_cache_lab

# 6. Cleanup
sudo rmmod page_cache_lab
rm -f "$FILE"
echo
echo "=== Done ==="
