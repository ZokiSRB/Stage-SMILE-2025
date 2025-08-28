I used a Pi 4 to test this application but any device with Xenomai 4 should be able to run it.

Requirements:
- Xenomai 4 with EVL and Dovetail
- `libevl` installed or accessible via sysroot (for cross-compilation)
- Standard development tools: `gcc`, `make`, `pthread`, etc.

Usage:
./evl_jitter [-p period_ns] [-n loops] [-q]

You can run with the options & in order to use evl ps -l to see the state of the main thread (https://evlproject.org/core/commands/)