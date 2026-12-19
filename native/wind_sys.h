#ifndef WIND_SYS_H
#define WIND_SYS_H

const char *wsys_os(void);
const char *wsys_kernel(void);
const char *wsys_arch(void);
const char *wsys_host(void);
const char *wsys_user(void);
const char *wsys_shell(void);
const char *wsys_uptime(void);
const char *wsys_uptime_short(void);
double      wsys_uptime_secs(void);
const char *wsys_cpu_model(void);
int         wsys_cpu_cores(void);
const char *wsys_loadavg(void);
int         wsys_mem_total_mb(void);
int         wsys_mem_used_mb(void);
int         wsys_mem_avail_mb(void);
int         wsys_swap_total_mb(void);
int         wsys_swap_used_mb(void);
int         wsys_disk_total_gb(const char *path);
int         wsys_disk_used_gb(const char *path);
const char *wsys_gpu(void);
const char *wsys_ip(void);
int         wsys_procs(void);

const char *wsys_json(void);
int         wsys_argc(void);
const char *wsys_arg(int i);

#endif
