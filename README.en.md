[Русский](README.md)

# wind-sys

Detailed system information in the terminal, written in Wind.

## Dependencies

Builds for Linux x86_64 with glibc:

- Wind 4.0.0 (`wind`, `wndpkg`), `bubblewrap`, `binutils`
- `gcc`, `make`

## Build and run

```sh
make check
make
./wind-sys
```

## Flags

| Flag | What it does |
| --- | --- |
| no flags | Detailed human readable output |
| `--json` | A JSON object, the same fields as keys |
| `--short` | One line: `user@host`, OS, uptime, memory |
| `--version` | Version |
| `--help` | Help |

## Examples

```sh
./wind-sys
./wind-sys --short
./wind-sys --json | python3 -m json.tool
./wind-sys --json | jq .mem_used_mb
```

`--short` output:

```text
loth@void | Void Linux | up 3d 4h 12m | mem 4449/7815 MiB
```

## JSON fields

`user`, `host`, `os`, `arch`, `kernel`, `shell`, `uptime`, `uptime_secs`,
`uptime_short`, `cpu_model`, `cpu_cores`, `loadavg`, `mem_total_mb`,
`mem_used_mb`, `mem_avail_mb`, `swap_total_mb`, `swap_used_mb`,
`disk_total_gb`, `disk_used_gb`, `gpu`, `ip`, `procs`.

When a value is not available, the number is `null` in JSON and `n/a`
in the human readable output.

## Platforms

Linux reads `/proc` and `/etc/os-release`. On macOS it uses `sysctl`,
`getloadavg` and `getifaddrs`. On Windows some fields return `n/a`.

> [!NOTE]
> Experimental project. It may not work reliably.
