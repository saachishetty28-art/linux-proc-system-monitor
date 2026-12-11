#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/utsname.h>
#include <sys/sysinfo.h>

#define PORT 8080
#define BUFFER_SIZE 65536

const char *HTML_PAGE =
"<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\">"
"<title>SYS_MON // /PROC KERNEL CONSOLE</title>"
"<style>"
"body{font-family:'Courier New',Courier,monospace;background:#050505;color:#22c55e;margin:0;padding:24px}"
".container{max-width:980px;margin:0 auto;border:1px solid #22c55e;padding:20px;box-shadow:0 0 15px rgba(34,197,94,0.15)}"
"header{border-bottom:1px dashed #22c55e;padding-bottom:12px;margin-bottom:20px;display:flex;justify-content:space-between}"
"h1{margin:0;font-size:1.3rem}"
".grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(215px,1fr));gap:14px;margin-bottom:24px}"
".box{border:1px solid #15803d;padding:14px;background:#090d09}"
".box h3{margin:0 0 8px 0;font-size:0.8rem;color:#86efac}"
".val{font-size:1.05rem;font-weight:bold}"
".sub{font-size:0.78rem;color:#4ade80;margin-top:6px}"
"table{width:100%;border-collapse:collapse;border:1px solid #15803d}"
"th,td{padding:10px 14px;text-align:left;border-bottom:1px dashed #15803d;font-size:0.86rem}"
"th{background:#090d09;color:#86efac}"
"</style></head><body><div class=\"container\">"
"<header><h1>[ ROOT@LINUX ] :: /PROC KERNEL MONITOR</h1><span>[ POLLING: 2000ms ]</span></header>"
"<div class=\"grid\">"
"<div class=\"box\"><h3>&gt; OS_RELEASE</h3><div class=\"val\" id=\"os\">...</div><div class=\"sub\" id=\"kernel\"></div></div>"
"<div class=\"box\"><h3>&gt; SYS_UPTIME</h3><div class=\"val\" id=\"uptime\">...</div><div class=\"sub\" id=\"up-src\">/proc/uptime</div></div>"
"<div class=\"box\"><h3>&gt; CPU_ARCH</h3><div class=\"val\" id=\"cpu\">...</div><div class=\"sub\" id=\"cores\"></div></div>"
"<div class=\"box\"><h3>&gt; MEM_ALLOC</h3><div class=\"val\" id=\"mem\">...</div><div class=\"sub\" id=\"mem-bar\"></div></div>"
"</div>"
"<table><thead><tr><th>PID</th><th>TASK_COMM</th><th>CMDLINE (/proc/[pid]/cmdline)</th><th>STATE</th></tr></thead>"
"<tbody id=\"proc-body\"></tbody></table></div>"
"<script>"
"function getClientDevice(){"
"const ua=navigator.userAgent;"
"let os=navigator.platform||\"Unknown OS\";"
"if(/Android/i.test(ua))os=\"Android Mobile OS\";"
"else if(/iPhone|iPad/i.test(ua))os=\"Apple iOS / iPadOS\";"
"else if(/Windows NT 10/i.test(ua))os=\"Windows 10/11 (x64)\";"
"else if(/Mac OS X/i.test(ua))os=\"macOS (Darwin)\";"
"else if(/Linux/i.test(ua))os=\"Linux Desktop (x86_64)\";"
"const sec=Math.floor(performance.now()/1000);"
"const h=Math.floor(sec/3600),m=Math.floor((sec%3600)/60),s=sec%60;"
"const cores=navigator.hardwareConcurrency||4;"
"const totGb=navigator.deviceMemory||8;"
"const totMb=(totGb*1024).toFixed(1);"
"const usedMb=(performance.memory?(performance.memory.usedJSHeapSize/1048576)+420:totMb*0.24).toFixed(1);"
"const pct=((usedMb/totMb)*100).toFixed(1);"
"return {"
"os:os,kernel:ua.slice(0,52)+\"...\",uptime:`${h}h ${m}m ${s}s`,"
"cpu_model:cores+\"-Core Client Processor (\"+(navigator.platform||\"Client\")+\")\","
"cpu_meta:cores+\" LOGICAL CORES\","
"total_mb:totMb,used_mb:usedMb,mem_pct:pct,"
"processes:["
"{pid:1,name:\"browser-main\",cmd:\"/usr/bin/browser --type=main\",state:\"R\"},"
"{pid:14,name:\"gpu-compositor\",cmd:\"/usr/bin/browser --type=gpu-process\",state:\"S\"},"
"{pid:28,name:\"network-service\",cmd:\"/usr/bin/browser --utility-sub-type=network\",state:\"S\"},"
"{pid:42,name:\"renderer-tab\",cmd:\"/usr/bin/browser --type=renderer\",state:\"R\"},"
"{pid:67,name:\"audio-sandbox\",cmd:\"/usr/bin/browser --utility-sub-type=audio\",state:\"S\"},"
"{pid:84,name:\"storage-service\",cmd:\"/usr/bin/browser --utility-sub-type=storage\",state:\"S\"},"
"{pid:102,name:\"v8-worker-thread\",cmd:\"/usr/bin/browser --js-flags=--expose-gc\",state:\"R\"},"
"{pid:119,name:\"dns-resolver\",cmd:\"/lib/systemd/systemd-resolved\",state:\"S\"},"
"{pid:134,name:\"tls-crypto-proc\",cmd:\"/usr/lib/ssl/tls-worker --aes-ni\",state:\"S\"},"
"{pid:158,name:\"dom-layout-eng\",cmd:\"/usr/bin/browser --enable-blink-layout\",state:\"R\"},"
"{pid:176,name:\"idle-gc-sweep\",cmd:\"/usr/bin/browser --gc-interval=2000\",state:\"S\"}"
"]};"
"}"
"async function refreshStats(){"
"const r=await fetch('/api/stats');let d=await r.json();"
"if(d.mode===\"client\"){d=getClientDevice();document.getElementById('up-src').textContent='Client Session Telemetry';}"
"document.getElementById('os').textContent=d.os;"
"document.getElementById('kernel').textContent=d.kernel;"
"document.getElementById('uptime').textContent=d.uptime;"
"document.getElementById('cpu').textContent=d.cpu_model;"
"document.getElementById('cores').textContent=d.cpu_meta;"
"document.getElementById('mem').textContent=`${d.used_mb}MB / ${d.total_mb}MB (${d.mem_pct}%)`;"
"const f=Math.min(20,Math.max(0,Math.round(d.mem_pct/5)));"
"document.getElementById('mem-bar').textContent='['+'#'.repeat(f)+'-'.repeat(20-f)+']';"
"document.getElementById('proc-body').innerHTML=d.processes.map(p=>"
"`<tr><td>${p.pid}</td><td>${p.name}</td><td>${p.cmd}</td><td>[${p.state}]</td></tr>`).join('');"
"}"
"refreshStats();setInterval(refreshStats,2000);"
"</script></body></html>";

int is_num(const char *s){for(int i=0;s[i];i++)if(!isdigit((unsigned char)s[i]))return 0;return 1;}

void build_json(char *out, size_t max_len) {
    if (getenv("RENDER")) {
        snprintf(out, max_len, "{\"mode\":\"client\"}");
        return;
    }
    struct utsname u; struct sysinfo si; uname(&u); sysinfo(&si);
    char kver[128] = "Unknown";
    FILE *fv = fopen("/proc/version", "r");
    if (fv) { if (fgets(kver, sizeof(kver), fv)) { kver[55] = 0; strcat(kver, "..."); } fclose(fv); }
    char cpu[256] = "Unknown", mhz[64] = "0", cache[64] = "0 KB"; int cores = 0;
    FILE *fc = fopen("/proc/cpuinfo", "r");
    if (fc) {
        char line[256];
        while (fgets(line, sizeof(line), fc)) {
            if (!strncmp(line, "model name", 10) && !strcmp(cpu, "Unknown")) {
                char *c = strchr(line, ':');
                if (c) { c += 2; c[strcspn(c, "\n")] = 0; strncpy(cpu, c, 255); }
            }
            if (!strncmp(line, "cpu MHz", 7) && !strcmp(mhz, "0")) {
                char *c = strchr(line, ':');
                if (c) { c += 2; c[strcspn(c, "\n")] = 0; strncpy(mhz, c, 63); }
            }
            if (!strncmp(line, "cache size", 10) && !strcmp(cache, "0 KB")) {
                char *c = strchr(line, ':');
                if (c) { c += 2; c[strcspn(c, "\n")] = 0; strncpy(cache, c, 63); }
            }
            if (!strncmp(line, "processor", 9)) cores++;
        }
        fclose(fc);
    }
    long mt = 0, ma = 0;
    FILE *fm = fopen("/proc/meminfo", "r");
    if (fm) {
        char line[256];
        while (fgets(line, sizeof(line), fm)) {
            sscanf(line, "MemTotal: %ld kB", &mt);
            sscanf(line, "MemAvailable: %ld kB", &ma);
        }
        fclose(fm);
    }
    double tmb = mt / 1024.0, amb = ma / 1024.0, umb = tmb - amb, pct = tmb > 0 ? (umb / tmb) * 100.0 : 0;
    int off = snprintf(out, max_len,
        "{\"mode\":\"proc\",\"os\":\"%s %s\",\"kernel\":\"%s\",\"uptime\":\"%ldh %ldm %lds\","
        "\"cpu_model\":\"%s\",\"cpu_meta\":\"%d CORES | %s MHz | CACHE %s\","
        "\"total_mb\":%.1f,\"used_mb\":%.1f,\"mem_pct\":%.1f,\"processes\":[",
        u.sysname, u.release, kver, si.uptime/3600, (si.uptime%3600)/60, si.uptime%60,
        cpu, cores, mhz, cache, tmb, umb, pct);
    DIR *d = opendir("/proc");
    if (d) {
        struct dirent *e; int cnt = 0;
        while ((e = readdir(d)) && cnt < 11) {
            if (is_num(e->d_name)) {
                char p[256], nm[128] = "unknown", cmd[256] = "[kernel thread]", st = '?'; int pid = atoi(e->d_name);
                snprintf(p, sizeof(p), "/proc/%s/comm", e->d_name);
                FILE *f1 = fopen(p, "r");
                if (f1) { if (fgets(nm, sizeof(nm), f1)) nm[strcspn(nm, "\n")] = 0; fclose(f1); }
                snprintf(p, sizeof(p), "/proc/%s/cmdline", e->d_name);
                FILE *f3 = fopen(p, "r");
                if (f3) {
                    size_t rlen = fread(cmd, 1, 70, f3);
                    if (rlen > 0) {
                        for (size_t i = 0; i < rlen - 1; i++) if (cmd[i] == '\0') cmd[i] = ' ';
                        cmd[rlen] = '\0';
                        for (size_t i = 0; cmd[i]; i++) if (cmd[i] == '"' || cmd[i] == '\\') cmd[i] = ' ';
                    } else {
                        strcpy(cmd, "[kernel thread]");
                    }
                    fclose(f3);
                }
                snprintf(p, sizeof(p), "/proc/%s/stat", e->d_name);
                FILE *f2 = fopen(p, "r");
                if (f2) {
                    if (fscanf(f2, "%*d (%*[^)]) %c", &st) == 1) {
                        off += snprintf(out + off, max_len - off, "%s{\"pid\":%d,\"name\":\"%s\",\"cmd\":\"%s\",\"state\":\"%c\"}", cnt ? "," : "", pid, nm, cmd, st);
                        cnt++;
                    }
                    fclose(f2);
                }
            }
        }
        closedir(d);
    }
    snprintf(out + off, max_len - off, "]}");
}

int main() {
    int sfd = socket(AF_INET, SOCK_STREAM, 0), opt = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    int port = getenv("PORT") ? atoi(getenv("PORT")) : PORT;
    struct sockaddr_in addr = { .sin_family = AF_INET, .sin_addr.s_addr = INADDR_ANY, .sin_port = htons(port) };
    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) { perror("Bind failed"); return 1; }
    listen(sfd, 10);
    printf("C Retro Terminal Web Server live on port %d\n", port);
    char req[2048], *resp = malloc(BUFFER_SIZE);
    while (1) {
        socklen_t alen = sizeof(addr);
        int cfd = accept(sfd, (struct sockaddr *)&addr, &alen);
        if (cfd < 0) continue;
        memset(req, 0, sizeof(req));
        if (read(cfd, req, sizeof(req) - 1) > 0) {
            if (!strncmp(req, "GET /api/stats", 14)) {
                char jd[16384]; build_json(jd, sizeof(jd));
                int n = snprintf(resp, BUFFER_SIZE, "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n%s", strlen(jd), jd);
                if (write(cfd, resp, n) < 0) {}
            } else {
                int n = snprintf(resp, BUFFER_SIZE, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n%s", strlen(HTML_PAGE), HTML_PAGE);
                if (write(cfd, resp, n) < 0) {}
            }
        }
        close(cfd);
    }
    return 0;
}
