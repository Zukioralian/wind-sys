#define _POSIX_C_SOURCE 200809L
#include "wind_sys.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#else
#  include <arpa/inet.h>
#  include <ifaddrs.h>
#  include <netinet/in.h>
#  include <sys/statvfs.h>
#  include <sys/utsname.h>
#  include <unistd.h>
#endif

#if defined(__linux__)
#  include <dirent.h>
#endif

#if defined(__APPLE__)
#  include <mach/mach.h>
#  include <sys/sysctl.h>
#  include <sys/time.h>
#  include <sys/types.h>
#endif

#define WSYS_MB (1024ULL * 1024ULL)
#define WSYS_GB (1024ULL * 1024ULL * 1024ULL)


/* ------------------------------------------------------------------ */
/* argv: Wind has no argv API, so the native side keeps it.            */
/* ------------------------------------------------------------------ */

static int   g_argc = 0;
static char **g_argv = NULL;

int wsys_argc(void) { return g_argc; }

const char *wsys_arg(int i) {
    if (i < 0 || i >= g_argc || !g_argv || !g_argv[i]) return "";
    return g_argv[i];
}

#if defined(__linux__)
static int read_line_val(const char *file, const char *prefix, char *out, size_t sz) {
    out[0] = '\0';
    FILE *f = fopen(file, "r");
    if (!f) return 0;
    char line[512];
    size_t plen = strlen(prefix);
    int found = 0;
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, prefix, plen)) {
            char *v = line + plen;
            while (*v == ' ' || *v == '\t' || *v == ':' || *v == '=' || *v == '"') v++;
            char *nl = strpbrk(v, "\r\n\"");
            if (nl) *nl = '\0';
            snprintf(out, sz, "%s", v);
            found = 1;
            break;
        }
    }
    fclose(f);
    return found;
}
#endif

/* ------------------------------------------------------------------ */
/* Identity and OS                                                     */
/* ------------------------------------------------------------------ */

const char *wsys_os(void) {
    static char buf[256];
    buf[0] = '\0';
#if defined(__linux__)
    if (read_line_val("/etc/os-release", "PRETTY_NAME=", buf, sizeof buf) && buf[0])
        return buf;
    return "Linux";
#elif defined(__APPLE__)
    char ver[64] = {0};
    size_t len = sizeof ver;
    if (sysctlbyname("kern.osproductversion", ver, &len, NULL, 0) == 0 && ver[0])
        snprintf(buf, sizeof buf, "macOS %s", ver);
    else
        snprintf(buf, sizeof buf, "macOS");
    return buf;
#elif defined(_WIN32)
    return "Windows";
#else
    return "n/a";
#endif
}

const char *wsys_kernel(void) {
    static char buf[256];
    buf[0] = '\0';
#if defined(_WIN32)
    snprintf(buf, sizeof buf, "n/a");
#else
    struct utsname u;
    if (uname(&u) == 0) snprintf(buf, sizeof buf, "%s %s", u.sysname, u.release);
    else snprintf(buf, sizeof buf, "n/a");
#endif
    return buf;
}

const char *wsys_arch(void) {
    static char buf[128];
    buf[0] = '\0';
#if defined(_WIN32)
    const char *a = getenv("PROCESSOR_ARCHITECTURE");
    snprintf(buf, sizeof buf, "%s", a && a[0] ? a : "n/a");
#else
    struct utsname u;
    if (uname(&u) == 0) snprintf(buf, sizeof buf, "%s", u.machine);
    else snprintf(buf, sizeof buf, "n/a");
#endif
    return buf;
}

const char *wsys_host(void) {
    static char buf[128];
    buf[0] = '\0';
#if defined(_WIN32)
    DWORD sz = (DWORD)sizeof buf;
    if (!GetComputerNameA(buf, &sz)) snprintf(buf, sizeof buf, "n/a");
#else
    if (gethostname(buf, sizeof buf) != 0) snprintf(buf, sizeof buf, "n/a");
#endif
    return buf;
}

const char *wsys_user(void) {
#if defined(_WIN32)
    const char *u = getenv("USERNAME");
#else
    const char *u = getenv("USER");
#endif
    return u && u[0] ? u : "n/a";
}

const char *wsys_shell(void) {
#if defined(_WIN32)
    const char *s = getenv("COMSPEC");
#else
    const char *s = getenv("SHELL");
#endif
    return s && s[0] ? s : "n/a";
}

/* ------------------------------------------------------------------ */
/* Uptime                                                              */
/* ------------------------------------------------------------------ */

static int read_uptime_secs(double *out) {
#if defined(__linux__)
    FILE *f = fopen("/proc/uptime", "r");
    if (!f) return 0;
    double up = 0;
    int ok = fscanf(f, "%lf", &up) == 1;
    fclose(f);
    if (!ok || up < 0) return 0;
    *out = up;
    return 1;
#elif defined(__APPLE__)
    struct timeval boot;
    size_t len = sizeof boot;
    if (sysctlbyname("kern.boottime", &boot, &len, NULL, 0) != 0) return 0;
    double up = difftime(time(NULL), boot.tv_sec) + (double)boot.tv_usec / 1000000.0;
    if (up < 0) return 0;
    *out = up;
    return 1;
#else
    (void)out;
    return 0;
#endif
}

double wsys_uptime_secs(void) {
    double up = 0;
    if (!read_uptime_secs(&up)) return -1.0;
    return up;
}

const char *wsys_uptime(void) {
    static char buf[64];
    double up = wsys_uptime_secs();
    if (up < 0) {
        snprintf(buf, sizeof buf, "n/a");
        return buf;
    }
    long s = (long)up;
    long d = s / 86400; s %= 86400;
    long h = s / 3600;  s %= 3600;
    long m = s / 60;    s %= 60;
    if (d > 0) snprintf(buf, sizeof buf, "%ldd %ldh %ldm %lds", d, h, m, s);
    else snprintf(buf, sizeof buf, "%ldh %ldm %lds", h, m, s);
    return buf;
}

const char *wsys_uptime_short(void) {
    static char buf[48];
    double up = wsys_uptime_secs();
    if (up < 0) {
        snprintf(buf, sizeof buf, "n/a");
        return buf;
    }
    long s = (long)up;
    long d = s / 86400; s %= 86400;
    long h = s / 3600;  s %= 3600;
    long m = s / 60;
    if (d > 0) snprintf(buf, sizeof buf, "%ldd %ldh %ldm", d, h, m);
    else if (h > 0) snprintf(buf, sizeof buf, "%ldh %ldm", h, m);
    else if (m > 0) snprintf(buf, sizeof buf, "%ldm", m);
    else snprintf(buf, sizeof buf, "%lds", s % 60);
    return buf;
}

/* ------------------------------------------------------------------ */
/* CPU and load                                                        */
/* ------------------------------------------------------------------ */

const char *wsys_cpu_model(void) {
    static char buf[256];
    buf[0] = '\0';
#if defined(__linux__)
    static const char *keys[] = { "model name", "Hardware", "Processor", "cpu model" };
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (read_line_val("/proc/cpuinfo", keys[i], buf, sizeof buf) && buf[0])
            return buf;
    }
    snprintf(buf, sizeof buf, "n/a");
#elif defined(__APPLE__)
    size_t len = sizeof buf;
    if (sysctlbyname("machdep.cpu.brand_string", buf, &len, NULL, 0) != 0 || !buf[0])
        snprintf(buf, sizeof buf, "n/a");
#elif defined(_WIN32)
    const char *c = getenv("PROCESSOR_IDENTIFIER");
    snprintf(buf, sizeof buf, "%s", c && c[0] ? c : "n/a");
#else
    snprintf(buf, sizeof buf, "n/a");
#endif
    return buf;
}

int wsys_cpu_cores(void) {
#if defined(_WIN32)
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return si.dwNumberOfProcessors > 0 ? (int)si.dwNumberOfProcessors : -1;
#else
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : -1;
#endif
}

const char *wsys_loadavg(void) {
    static char buf[64];
    buf[0] = '\0';
#if defined(__linux__)
    FILE *f = fopen("/proc/loadavg", "r");
    if (f) {
        double a = 0, b = 0, c = 0;
        if (fscanf(f, "%lf %lf %lf", &a, &b, &c) == 3)
            snprintf(buf, sizeof buf, "%.2f %.2f %.2f", a, b, c);
        fclose(f);
    }
#elif defined(__APPLE__)
    double load[3];
    if (getloadavg(load, 3) == 3)
        snprintf(buf, sizeof buf, "%.2f %.2f %.2f", load[0], load[1], load[2]);
#endif
    if (!buf[0]) snprintf(buf, sizeof buf, "n/a");
    return buf;
}

/* ------------------------------------------------------------------ */
/* Memory and swap                                                     */
/* ------------------------------------------------------------------ */

#if defined(__linux__)
static int meminfo_kb(const char *key, long *out) {
    char val[64];
    if (!read_line_val("/proc/meminfo", key, val, sizeof val) || !val[0]) return 0;
    char *end = NULL;
    long kb = strtol(val, &end, 10);
    if (end == val || kb < 0) return 0;
    *out = kb;
    return 1;
}
#endif

#if defined(__APPLE__)
static int apple_mem_avail_mb(void) {
    mach_port_t host = mach_host_self();
    vm_statistics64_data_t vmstat;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&vmstat, &count) != KERN_SUCCESS)
        return -1;
    vm_size_t page = 0;
    size_t plen = sizeof page;
    if (sysctlbyname("hw.pagesize", &page, &plen, NULL, 0) != 0 || page == 0)
        return -1;
    uint64_t pages = (uint64_t)vmstat.free_count + (uint64_t)vmstat.inactive_count;
    return (int)(pages * (uint64_t)page / WSYS_MB);
}
#endif

int wsys_mem_total_mb(void) {
#if defined(__linux__)
    long kb = 0;
    if (!meminfo_kb("MemTotal:", &kb)) return -1;
    return (int)(kb / 1024);
#elif defined(__APPLE__)
    uint64_t bytes = 0;
    size_t len = sizeof bytes;
    if (sysctlbyname("hw.memsize", &bytes, &len, NULL, 0) != 0) return -1;
    return (int)(bytes / WSYS_MB);
#elif defined(_WIN32)
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof ms;
    if (!GlobalMemoryStatusEx(&ms)) return -1;
    return (int)(ms.ullTotalPhys / WSYS_MB);
#else
    return -1;
#endif
}

int wsys_mem_avail_mb(void) {
#if defined(__linux__)
    long kb = 0;
    if (meminfo_kb("MemAvailable:", &kb)) return (int)(kb / 1024);
    long fre = 0, buf = 0, cached = 0;
    if (meminfo_kb("MemFree:", &fre) &&
        meminfo_kb("Buffers:", &buf) &&
        meminfo_kb("Cached:", &cached))
        return (int)((fre + buf + cached) / 1024);
    return -1;
#elif defined(__APPLE__)
    return apple_mem_avail_mb();
#elif defined(_WIN32)
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof ms;
    if (!GlobalMemoryStatusEx(&ms)) return -1;
    return (int)(ms.ullAvailPhys / WSYS_MB);
#else
    return -1;
#endif
}

int wsys_mem_used_mb(void) {
    int total = wsys_mem_total_mb();
    int avail = wsys_mem_avail_mb();
    if (total < 0 || avail < 0) return -1;
    return total - avail;
}

int wsys_swap_total_mb(void) {
#if defined(__linux__)
    long kb = 0;
    if (!meminfo_kb("SwapTotal:", &kb)) return -1;
    return (int)(kb / 1024);
#elif defined(__APPLE__)
    struct xsw_usage xsw;
    size_t len = sizeof xsw;
    if (sysctlbyname("vm.swapusage", &xsw, &len, NULL, 0) != 0) return -1;
    return (int)(xsw.xsu_total / WSYS_MB);
#else
    return -1;
#endif
}

int wsys_swap_used_mb(void) {
#if defined(__linux__)
    long total = 0, free_kb = 0;
    if (!meminfo_kb("SwapTotal:", &total) || !meminfo_kb("SwapFree:", &free_kb)) return -1;
    return (int)((total - free_kb) / 1024);
#elif defined(__APPLE__)
    struct xsw_usage xsw;
    size_t len = sizeof xsw;
    if (sysctlbyname("vm.swapusage", &xsw, &len, NULL, 0) != 0) return -1;
    return (int)(xsw.xsu_used / WSYS_MB);
#else
    return -1;
#endif
}

/* ------------------------------------------------------------------ */
/* Disk                                                                */
/* ------------------------------------------------------------------ */

int wsys_disk_total_gb(const char *path) {
#if defined(_WIN32)
    ULARGE_INTEGER avail, total, total_free;
    const char *p = path && path[0] ? path : "C:\\";
    if (!GetDiskFreeSpaceExA(p, &avail, &total, &total_free)) return -1;
    return (int)(total.QuadPart / WSYS_GB);
#else
    struct statvfs st;
    if (statvfs(path && path[0] ? path : "/", &st) != 0) return -1;
    return (int)((st.f_blocks * (unsigned long long)st.f_frsize) / WSYS_GB);
#endif
}

int wsys_disk_used_gb(const char *path) {
#if defined(_WIN32)
    ULARGE_INTEGER avail, total, total_free;
    const char *p = path && path[0] ? path : "C:\\";
    if (!GetDiskFreeSpaceExA(p, &avail, &total, &total_free)) return -1;
    return (int)((total.QuadPart - total_free.QuadPart) / WSYS_GB);
#else
    struct statvfs st;
    if (statvfs(path && path[0] ? path : "/", &st) != 0) return -1;
    unsigned long long used = (st.f_blocks - st.f_bfree) * (unsigned long long)st.f_frsize;
    return (int)(used / WSYS_GB);
#endif
}

/* ------------------------------------------------------------------ */
/* GPU                                                                 */
/* ------------------------------------------------------------------ */

const char *wsys_gpu(void) {
    static char buf[256];
    buf[0] = '\0';
#if defined(__linux__)
    FILE *p = popen("lspci 2>/dev/null", "r");
    if (p) {
        char line[512];
        while (fgets(line, sizeof line, p)) {
            char *tag = strstr(line, "VGA compatible controller:");
            if (!tag) tag = strstr(line, "3D controller:");
            if (!tag) tag = strstr(line, "Display controller:");
            if (tag) {
                char *v = strchr(tag, ':');
                if (v) {
                    v++;
                    while (*v == ' ' || *v == '\t') v++;
                    char *nl = strpbrk(v, "\r\n");
                    if (nl) *nl = '\0';
                    snprintf(buf, sizeof buf, "%s", v);
                    break;
                }
            }
        }
        pclose(p);
    }
    if (buf[0]) return buf;

    DIR *d = opendir("/sys/class/drm");
    if (d) {
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            if (strncmp(ent->d_name, "card", 4) != 0 || strchr(ent->d_name, '-') != NULL)
                continue;
            char path[512];
            snprintf(path, sizeof path, "/sys/class/drm/%s/device/uevent", ent->d_name);
            char drv[128] = {0}, pci[128] = {0};
            read_line_val(path, "DRIVER=", drv, sizeof drv);
            read_line_val(path, "PCI_ID=", pci, sizeof pci);
            if (drv[0] || pci[0]) {
                if (drv[0] && pci[0]) snprintf(buf, sizeof buf, "%s (%s)", drv, pci);
                else snprintf(buf, sizeof buf, "%s", drv[0] ? drv : pci);
                break;
            }
        }
        closedir(d);
    }
#endif
    if (!buf[0]) snprintf(buf, sizeof buf, "n/a");
    return buf;
}

/* ------------------------------------------------------------------ */
/* IP and processes                                                    */
/* ------------------------------------------------------------------ */

const char *wsys_ip(void) {
    static char buf[64];
    buf[0] = '\0';
#if !defined(_WIN32)
    struct ifaddrs *ifaddr = NULL;
    if (getifaddrs(&ifaddr) == 0) {
        for (struct ifaddrs *ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
            if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
            struct sockaddr_in *sa = (struct sockaddr_in *)ifa->ifa_addr;
            if (ntohl(sa->sin_addr.s_addr) == INADDR_LOOPBACK) continue;
            if (inet_ntop(AF_INET, &sa->sin_addr, buf, sizeof buf)) break;
        }
        freeifaddrs(ifaddr);
    }
#endif
    if (!buf[0]) snprintf(buf, sizeof buf, "n/a");
    return buf;
}

int wsys_procs(void) {
#if defined(__linux__)
    DIR *d = opendir("/proc");
    if (!d) return -1;
    int count = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        const char *s = ent->d_name;
        if (!*s) continue;
        int all_digits = 1;
        for (; *s; s++) {
            if (!isdigit((unsigned char)*s)) { all_digits = 0; break; }
        }
        if (all_digits) count++;
    }
    closedir(d);
    return count;
#elif defined(__APPLE__)
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
    size_t len = 0;
    if (sysctl(mib, 4, NULL, &len, NULL, 0) != 0) return -1;
    return (int)(len / sizeof(struct kinfo_proc));
#else
    return -1;
#endif
}

/* ------------------------------------------------------------------ */
/* JSON                                                                */
/* ------------------------------------------------------------------ */

static char   g_json[8192];
static size_t g_json_len = 0;
static int    g_json_first = 1;

static void jb_raw_char(char c) {
    if (g_json_len + 1 < sizeof g_json) {
        g_json[g_json_len++] = c;
        g_json[g_json_len] = '\0';
    }
}

static void jb_raw(const char *s) {
    while (s && *s) jb_raw_char(*s++);
}

static void jb_escaped(const char *s) {
    jb_raw_char('"');
    for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) {
        switch (*p) {
        case '"':  jb_raw("\\\""); break;
        case '\\': jb_raw("\\\\"); break;
        case '\b': jb_raw("\\b");  break;
        case '\f': jb_raw("\\f");  break;
        case '\n': jb_raw("\\n");  break;
        case '\r': jb_raw("\\r");  break;
        case '\t': jb_raw("\\t");  break;
        default:
            if (*p < 0x20) {
                char tmp[8];
                snprintf(tmp, sizeof tmp, "\\u%04x", *p);
                jb_raw(tmp);
            } else {
                jb_raw_char((char)*p);
            }
        }
    }
    jb_raw_char('"');
}

static void jb_key(const char *key) {
    if (!g_json_first) jb_raw_char(',');
    g_json_first = 0;
    jb_escaped(key);
    jb_raw_char(':');
}

static void jb_str(const char *key, const char *val) {
    jb_key(key);
    jb_escaped(val);
}

static void jb_int(const char *key, long val) {
    jb_key(key);
    if (val < 0) {
        jb_raw("null");
        return;
    }
    char tmp[32];
    snprintf(tmp, sizeof tmp, "%ld", val);
    jb_raw(tmp);
}

static void jb_frac(const char *key, double val) {
    jb_key(key);
    if (val < 0) {
        jb_raw("null");
        return;
    }
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%.3f", val);
    jb_raw(tmp);
}

const char *wsys_json(void) {
    g_json_len = 0;
    g_json_first = 1;
    g_json[0] = '\0';
    jb_raw_char('{');

    jb_str("user", wsys_user());
    jb_str("host", wsys_host());
    jb_str("os", wsys_os());
    jb_str("arch", wsys_arch());
    jb_str("kernel", wsys_kernel());
    jb_str("shell", wsys_shell());
    jb_str("uptime", wsys_uptime());
    jb_frac("uptime_secs", wsys_uptime_secs());
    jb_str("uptime_short", wsys_uptime_short());
    jb_str("cpu_model", wsys_cpu_model());
    jb_int("cpu_cores", wsys_cpu_cores());
    jb_str("loadavg", wsys_loadavg());
    jb_int("mem_total_mb", wsys_mem_total_mb());
    jb_int("mem_used_mb", wsys_mem_used_mb());
    jb_int("mem_avail_mb", wsys_mem_avail_mb());
    jb_int("swap_total_mb", wsys_swap_total_mb());
    jb_int("swap_used_mb", wsys_swap_used_mb());
    jb_int("disk_total_gb", wsys_disk_total_gb("/"));
    jb_int("disk_used_gb", wsys_disk_used_gb("/"));
    jb_str("gpu", wsys_gpu());
    jb_str("ip", wsys_ip());
    jb_int("procs", wsys_procs());

    jb_raw_char('}');
    return g_json;
}

/* ------------------------------------------------------------------ */

/* glibc passes the process arguments to ELF constructors. */
__attribute__((constructor))
static void capture_args(int argc, char **argv, char **envp) {
    (void)envp;
    g_argc = argc;
    g_argv = argv;
}
