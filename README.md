[English](README.en.md)

# wind-sys

Подробный CLI-вывод информации о системе на Wind.

Проект заморожен. Репозиторий оставлен как пример вызова нативного кода из Wind через FFI.

## Зависимости

Сборка для Linux x86_64 с glibc:

- Wind 4.0.0 (`wind`, `wndpkg`), `bubblewrap`, `binutils`
- `gcc`, `make`

## Сборка и запуск

```sh
make check
make
./wind-sys
```

## Флаги

| Флаг | Что делает |
| --- | --- |
| без флагов | Подробный человекочитаемый вывод |
| `--json` | JSON-объект, те же поля ключами |
| `--short` | Одна строка: `user@host`, ОС, аптайм, память |
| `--version` | Версия |
| `--help` | Справка |

## Примеры

```sh
./wind-sys
./wind-sys --short
./wind-sys --json | python3 -m json.tool
./wind-sys --json | jq .mem_used_mb
```

Вывод `--short`:

```text
loth@void | Void Linux | up 3d 4h 12m | mem 4449/7815 MiB
```

## Поля JSON

`user`, `host`, `os`, `arch`, `kernel`, `shell`, `uptime`, `uptime_secs`,
`uptime_short`, `cpu_model`, `cpu_cores`, `loadavg`, `mem_total_mb`,
`mem_used_mb`, `mem_avail_mb`, `swap_total_mb`, `swap_used_mb`,
`disk_total_gb`, `disk_used_gb`, `gpu`, `ip`, `procs`.

Если значение недоступно, вместо числа стоит `null`, в человекочитаемом
выводе - `n/a`.

## Платформы

Поддерживается только Linux x86_64 с glibc: данные читаются из `/proc`
и `/etc/os-release`. Сборка для macOS и Windows не поддерживается.

> [!NOTE]
> Экспериментальный проект, может работать не стабильно.
