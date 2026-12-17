#define _POSIX_C_SOURCE 200809L
#include "wind_sys.h"
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <unistd.h>

extern int wind_main(void);

static const char *read_line_val(const char *file, const char *prefix, char *out, size_t sz) {
    out[0] = '\0';
    FILE *f = fopen(file, "r");
    if (!f) return out;
    char line[512];
    size_t plen = strlen(prefix);
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, prefix, plen)) {
            char *v = line + plen;
            while (*v == ' ' || *v == '\t' || *v == ':' || *v == '=' || *v == '"') v++;
            char *nl = strpbrk(v, "\r\n\"");
            if (nl) *nl = '\0';
            snprintf(out, sz, "%s", v);
            break;
        }
    }
    fclose(f);
    return out;
}

const char *wsys_os(void) {
    static char buf[256];
    read_line_val("/etc/os-release", "PRETTY_NAME=", buf, sizeof buf);
    return buf[0] ? buf : "Linux";
}

const char *wsys_kernel(void) {
    static char buf[128];
    struct utsname u;
    if (uname(&u) == 0) snprintf(buf, sizeof buf, "%s %s", u.sysname, u.release);
    else snprintf(buf, sizeof buf, "unknown");
    return buf;
}

const char *wsys_arch(void) {
    static char buf[64];
    struct utsname u;
    if (uname(&u) == 0) snprintf(buf, sizeof buf, "%s", u.machine);
    else snprintf(buf, sizeof buf, "unknown");
    return buf;
}

const char *wsys_host(void) {
    static char buf[128];
    if (gethostname(buf, sizeof buf) != 0) snprintf(buf, sizeof buf, "unknown");
    return buf;
}

const char *wsys_user(void) {
    const char *u = getenv("USER");
    return u ? u : "unknown";
}

const char *wsys_shell(void) {
    const char *s = getenv("SHELL");
    return s ? s : "unknown";
}

const char *wsys_uptime(void) {
    static char buf[64];
    FILE *f = fopen("/proc/uptime", "r");
    double up = 0;
    if (f) { (void)fscanf(f, "%lf", &up); fclose(f); }
    long s = (long)up;
    long d = s / 86400; s %= 86400;
    long h = s / 3600;  s %= 3600;
    long m = s / 60;    s %= 60;
    if (d > 0) snprintf(buf, sizeof buf, "%ldd %ldh %ldm %lds", d, h, m, s);
    else snprintf(buf, sizeof buf, "%ldh %ldm %lds", h, m, s);
    return buf;
}

const char *wsys_cpu_model(void) {
    static char buf[256];
    read_line_val("/proc/cpuinfo", "model name", buf, sizeof buf);
    return buf[0] ? buf : "unknown";
}

int wsys_cpu_cores(void) {
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : 1;
}

const char *wsys_loadavg(void) {
    static char buf[64];
    buf[0] = '\0';
    FILE *f = fopen("/proc/loadavg", "r");
    if (f) {
        double a = 0, b = 0, c = 0;
        if (fscanf(f, "%lf %lf %lf", &a, &b, &c) == 3)
            snprintf(buf, sizeof buf, "%.2f %.2f %.2f", a, b, c);
        fclose(f);
    }
    return buf;
}

static long mem_kb(const char *key) {
    char val[64];
    read_line_val("/proc/meminfo", key, val, sizeof val);
    return val[0] ? atol(val) : 0;
}

int wsys_mem_total_mb(void) { return (int)(mem_kb("MemTotal:") / 1024); }
int wsys_mem_avail_mb(void) { return (int)(mem_kb("MemAvailable:") / 1024); }
int wsys_mem_used_mb(void)  { return wsys_mem_total_mb() - wsys_mem_avail_mb(); }
int wsys_swap_total_mb(void){ return (int)(mem_kb("SwapTotal:") / 1024); }
int wsys_swap_used_mb(void) { return (int)((mem_kb("SwapTotal:") - mem_kb("SwapFree:")) / 1024); }

int wsys_disk_total_gb(const char *path) {
    struct statvfs st;
    if (statvfs(path ? path : "/", &st) != 0) return 0;
    return (int)((st.f_blocks * (unsigned long long)st.f_frsize) / (1024ULL * 1024ULL * 1024ULL));
}

int wsys_disk_used_gb(const char *path) {
    struct statvfs st;
    if (statvfs(path ? path : "/", &st) != 0) return 0;
    unsigned long long used = (st.f_blocks - st.f_bfree) * (unsigned long long)st.f_frsize;
    return (int)(used / (1024ULL * 1024ULL * 1024ULL));
}

const char *wsys_gpu(void) {
    static char buf[256];
    buf[0] = '\0';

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
    return buf[0] ? buf : "unknown";
}

const char *wsys_ip(void) {
    static char buf[64];
    buf[0] = '\0';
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
    return buf[0] ? buf : "unknown";
}

int wsys_procs(void) {
    DIR *d = opendir("/proc");
    if (!d) return 0;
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
}

int main(void) {
    return wind_main();
}
