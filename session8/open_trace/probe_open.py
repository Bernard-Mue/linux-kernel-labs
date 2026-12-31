#!/usr/bin/env python3
"""
Session 8 open_trace: perform exactly one open() of a target path.

Usage:
    python3 probe_open.py /home/you/probe.txt
    python3 probe_open.py /home/you/probe.txt 2.0   # delay before open
"""
import os
import sys
import time


def main() -> None:
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/probe.txt")
    delay = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0

    if delay > 0:
        time.sleep(delay)

    with open(path, "w"):
        pass


if __name__ == "__main__":
    main()
