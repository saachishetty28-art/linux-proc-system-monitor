import os, json, platform
from http.server import BaseHTTPRequestHandler, HTTPServer

HTML_PAGE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>SYS_MON // /PROC KERNEL CONSOLE</title>
<style>
  body { font-family: 'Courier New', Courier, monospace; background: #050505; color: #22c55e; margin: 0; padding: 24px; }
  .container { max-width: 960px; margin: 0 auto; border: 1px solid #22c55e; padding: 20px; box-shadow: 0 0 15px rgba(34,197,94,0.15); }
  header { border-bottom: 1px dashed #22c55e; padding-bottom: 12px; margin-bottom: 20px; display: flex; justify-content: space-between; }
  h1 { margin: 0; font-size: 1.3rem; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(210px, 1fr)); gap: 14px; margin-bottom: 24px; }
  .box { border: 1px solid #15803d; padding: 14px; background: #090d09; }
  .box h3 { margin: 0 0 8px 0; font-size: 0.8rem; color: #86efac; }
  .val { font-size: 1.05rem; font-weight: bold; }
  .sub { font-size: 0.78rem; color: #4ade80; margin-top: 6px; }
  table { width: 100%; border-collapse: collapse; border: 1px solid #15803d; }
  th, td { padding: 10px 14px; text-align: left; border-bottom: 1px dashed #15803d; font-size: 0.88rem; }
  th { background: #090d09; color: #86efac; }
</style>
</head>
<body>
<div class="container">
  <header><h1>[ ROOT@LINUX ] :: /PROC KERNEL MONITOR</h1><span>[ POLLING: 2000ms ]</span></header>
  <div class="grid">
    <div class="box"><h3>&gt; OS_RELEASE</h3><div class="val" id="os">...</div><div class="sub" id="kernel"></div></div>
    <div class="box"><h3>&gt; SYS_UPTIME</h3><div class="val" id="uptime">...</div><div class="sub">/proc/uptime</div></div>
    <div class="box"><h3>&gt; CPU_ARCH</h3><div class="val" id="cpu">...</div><div class="sub" id="cores"></div></div>
    <div class="box"><h3>&gt; MEM_ALLOC</h3><div class="val" id="mem">...</div><div class="sub" id="mem-bar"></div></div>
  </div>
  <table>
    <thead><tr><th>PID</th><th>TASK_COMM</th><th>TASK_STATE</th></tr></thead>
    <tbody id="proc-body"></tbody>
  </table>
</div>
<script>
async function refreshStats() {
  const res = await fetch('/api/stats');
  const d = await res.json();
  document.getElementById('os').textContent = d.os;
  document.getElementById('kernel').textContent = d.kernel;
  document.getElementById('uptime').textContent = d.uptime;
  document.getElementById('cpu').textContent = d.cpu_model;
  document.getElementById('cores').textContent = d.cores + ' LOGICAL CORES';
  document.getElementById('mem').textContent = `${d.used_mb}MB / ${d.total_mb}MB (${d.mem_pct}%)`;
  const filled = Math.round(d.mem_pct / 5);
  document.getElementById('mem-bar').textContent = '[' + '#'.repeat(filled) + '-'.repeat(20 - filled) + ']';
  document.getElementById('proc-body').innerHTML = d.processes.map(p =>
    `<tr><td>${p.pid}</td><td>${p.name}</td><td>[${p.state}]</td></tr>`
  ).join('');
}
refreshStats(); setInterval(refreshStats, 2000);
</script>
</body>
</html>
"""

def collect_stats():
    with open("/proc/version") as f: kernel = f.read().strip()[:55] + "..."
    model, cores = "Unknown", 0
    with open("/proc/cpuinfo") as f:
        for line in f:
            if "model name" in line and model == "Unknown": model = line.split(":")[1].strip()
            if line.startswith("processor"): cores += 1
    mem = {}
    with open("/proc/meminfo") as f:
        for line in f:
            parts = line.split(":")
            if len(parts) == 2: mem[parts[0].strip()] = int(parts[1].strip().split()[0])
    total_mb = round(mem.get("MemTotal", 0) / 1024, 1)
    avail_mb = round(mem.get("MemAvailable", 0) / 1024, 1)
    used_mb = round(total_mb - avail_mb, 1)
    mem_pct = round((used_mb / total_mb) * 100, 1) if total_mb else 0
    with open("/proc/uptime") as f: up = float(f.readline().split()[0])
    uptime = f"{int(up//3600)}h {int((up%3600)//60)}m {int(up%60)}s"
    procs = []
    for pid in os.listdir("/proc"):
        if pid.isdigit():
            try:
                with open(f"/proc/{pid}/comm") as f: name = f.read().strip()
                with open(f"/proc/{pid}/stat") as f: state = f.read().split()[2]
                procs.append({"pid": int(pid), "name": name, "state": state})
            except Exception: continue
    procs.sort(key=lambda x: x["pid"])
    return {"os": f"{platform.system()} {platform.release()}", "kernel": kernel, "uptime": uptime, "cpu_model": model, "cores": cores, "total_mb": total_mb, "used_mb": used_mb, "avail_mb": avail_mb, "mem_pct": mem_pct, "processes": procs[:12]}

class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/api/stats":
            self.send_response(200); self.send_header("Content-Type", "application/json"); self.end_headers()
            self.wfile.write(json.dumps(collect_stats()).encode())
        else:
            self.send_response(200); self.send_header("Content-Type", "text/html"); self.end_headers()
            self.wfile.write(HTML_PAGE.encode())
    def log_message(self, format, *args): pass

if __name__ == "__main__":
    print("Retro Terminal UI live at: http://127.0.0.1:8080")
    HTTPServer(("0.0.0.0", 8080), Handler).serve_forever()
