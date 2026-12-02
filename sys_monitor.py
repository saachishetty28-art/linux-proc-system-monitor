import os
import time
import platform

def get_os_info():
    with open("/proc/version", "r") as f:
        kernel_version = f.read().strip()
    return f"{platform.system()} {platform.release()} ({platform.machine()})\nDetails: {kernel_version[:65]}..."

def get_cpu_info():
    model = "Unknown"
    cores = 0
    with open("/proc/cpuinfo", "r") as f:
        for line in f:
            if "model name" in line and model == "Unknown":
                model = line.split(":")[1].strip()
            if line.startswith("processor"):
                cores += 1
    return model, cores

def get_memory_info():
    mem = {}
    with open("/proc/meminfo", "r") as f:
        for line in f:
            parts = line.split(":")
            if len(parts) == 2:
                key = parts[0].strip()
                val = int(parts[1].strip().split()[0])
                mem[key] = val
    total_mb = mem.get("MemTotal", 0) / 1024
    avail_mb = mem.get("MemAvailable", 0) / 1024
    used_mb = total_mb - avail_mb
    percent = (used_mb / total_mb) * 100 if total_mb else 0
    return total_mb, used_mb, avail_mb, percent

def get_uptime():
    with open("/proc/uptime", "r") as f:
        uptime_seconds = float(f.readline().split()[0])
    hours = int(uptime_seconds // 3600)
    minutes = int((uptime_seconds % 3600) // 60)
    seconds = int(uptime_seconds % 60)
    return f"{hours}h {minutes}m {seconds}s"

def get_running_processes(limit=8):
    processes = []
    for pid in os.listdir("/proc"):
        if pid.isdigit():
            try:
                with open(f"/proc/{pid}/comm", "r") as f:
                    name = f.read().strip()
                with open(f"/proc/{pid}/stat", "r") as f:
                    stats = f.read().split()
                    state = stats[2]
                processes.append((int(pid), name, state))
            except (FileNotFoundError, ProcessLookupError, PermissionError):
                continue
    return sorted(processes, key=lambda x: x[0])[:limit]

def display_dashboard():
    try:
        while True:
            os.system("clear")
            cpu_model, cores = get_cpu_info()
            tot_mem, used_mem, avail_mem, mem_pct = get_memory_info()
            procs = get_running_processes()

            print("=" * 65)
            print("        LINUX KERNEL & SYSTEM RESOURCE MONITOR (1BCS304)")
            print("=" * 65)
            print(f"[OS & KERNEL]  {get_os_info()}")
            print(f"[UPTIME]       {get_uptime()}")
            print("-" * 65)
            print(f"[PROCESSOR]    {cpu_model} ({cores} Logical Cores)")
            print(f"[MEMORY]       Used: {used_mem:.1f} MB / {tot_mem:.1f} MB ({mem_pct:.1f}%) | Free: {avail_mem:.1f} MB")
            print("-" * 65)
            print(f"{'PID':<10} {'PROCESS NAME':<30} {'STATE':<10}")
            print("-" * 65)
            for pid, name, state in procs:
                print(f"{pid:<10} {name:<30} {state:<10}")
            print("=" * 65)
            print("Press Ctrl+C to exit. Refreshing every 2 seconds...")
            time.sleep(2)
    except KeyboardInterrupt:
        print("\nExiting System Monitor.")

if __name__ == "__main__":
    display_dashboard()
    