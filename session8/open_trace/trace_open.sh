#!/usr/bin/env bash
# session8/open_trace/trace_open.sh
# Run as: sudo bash trace_open.sh /home/you/probe.txt
set -euo pipefail

if [[ ${EUID} -ne 0 ]]; then
    echo "Run with sudo: sudo bash $0 \"$HOME/probe.txt\"" >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

RUN_USER="${SUDO_USER:-$(id -un)}"
RUN_HOME="$(getent passwd "$RUN_USER" | cut -d: -f6)"
TARGET="${1:-$RUN_HOME/probe.txt}"

TARGET_DIR="$(dirname "$TARGET")"
[[ -d "$TARGET_DIR" ]] || { echo "missing directory: $TARGET_DIR" >&2; exit 1; }
TARGET="$(readlink -f "$TARGET_DIR")/$(basename "$TARGET")"

FSTYPE="$(findmnt -no FSTYPE -T "$TARGET_DIR" 2>/dev/null || echo unknown)"
echo "target=$TARGET fstype=$FSTYPE"
if [[ "$FSTYPE" != "ext4" ]]; then
    echo "WARNING: fstype=$FSTYPE; ext4_file_open may not appear" >&2
fi

TRACE_DIR="/sys/kernel/tracing"
[[ -d "$TRACE_DIR" ]] || TRACE_DIR="/sys/kernel/debug/tracing"
[[ -d "$TRACE_DIR" ]] || { echo "tracefs not found" >&2; exit 1; }

cd "$TRACE_DIR"

echo 0 > tracing_on
echo nop > current_tracer
echo > set_graph_function
echo > set_ftrace_pid
echo > trace

# Pick the best traceable open root symbol
ROOT=""
for sym in do_sys_openat2 __x64_sys_openat __x64_sys_openat2 do_filp_open; do
    if grep -q "^${sym}$" available_filter_functions 2>/dev/null; then
        ROOT="$sym"
        break
    fi
done
[[ -n "$ROOT" ]] || { echo "no traceable open symbol found" >&2; exit 1; }
echo "function_graph root: $ROOT"

echo function_graph > current_tracer
echo "$ROOT" > set_graph_function
if [ -e options/funcgraph-irqs ]; then echo 0 > options/funcgraph-irqs; fi

# Run probe with 2s delay so imports finish before tracing_on
rm -f "$TARGET"
python3 "$SCRIPT_DIR/probe_open.py" "$TARGET" 2.0 &
PY_PID=$!

sleep 1.0

echo "$PY_PID" > set_ftrace_pid
echo 1 > tracing_on
wait "$PY_PID" || true
echo 0 > tracing_on

GRAPH_OUT="$SCRIPT_DIR/function_graph.txt"
cat trace > "$GRAPH_OUT"
echo "saved $GRAPH_OUT ($(wc -l < "$GRAPH_OUT") lines)"

# Restore tracing state
echo 0 > tracing_on || true
echo nop > current_tracer || true
echo > set_graph_function || true
echo > set_ftrace_pid || true
echo > trace || true
echo 1 > tracing_on || true

rm -f "$TARGET"
