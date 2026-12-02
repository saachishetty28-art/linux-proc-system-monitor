# Linux `/proc` System & Kernel Telemetry Monitor

A lightweight, zero-dependency Linux system resource monitor built in **C** (with a **Python** prototype) that reads kernel telemetry directly from the Linux `/proc` virtual filesystem and serves a real-time web dashboard over POSIX TCP sockets.

## Features
- **OS & Kernel Telemetry (`/proc/version`, `uname()`):** Displays Linux kernel release and host architecture.
- **System Uptime (`/proc/uptime`, `sysinfo()`):** Tracks continuous uptime since boot.
- **CPU Architecture (`/proc/cpuinfo`):** Identifies processor model and logical core count.
- **Memory Allocation (`/proc/meminfo`):** Computes active vs. available RAM with a live load bar.
- **Active Process Table (`/proc/[PID]/comm`, `/proc/[PID]/stat`):** Lists running kernel/user tasks with PIDs and scheduling states (`R`, `S`, `D`, `Z`, `T`).
- **Live Web UI:** Auto-refreshes every 2 seconds via an asynchronous `GET /api/stats` JSON endpoint.

## Build & Run (C Implementation)
    gcc -Wall web_monitor.c -o web_monitor
    ./web_monitor

Open `http://127.0.0.1:8080` in your browser to view the dashboard.

## Alternative Run (Python Prototype)
    python3 web_monitor.py
