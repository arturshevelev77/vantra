# Системный интерфейс Vantra

Документ описывает границу между ядром и пользовательским слоем: системные
вызовы Haiku и порты IPC, которые нужны Vantra. Список составлен по исходникам
Haiku `ebf0ff7`; в самом репозитории Vantra заголовки и таблица вызовов пока не
вендорены.

## Как устроен системный вызов

- На x86-64 пользовательская обёртка делает инструкцию `syscall`: номер вызова
  кладётся в `RAX`, аргументы — в регистры по AMD64 ABI (4-й аргумент
  передаётся через `R10`, потому что `RCX` перезаписывается инструкцией).
  См. `src/system/libroot/os/arch/x86_64/syscalls.inc`.
- Ядро принимает вызов в `syscall_dispatcher()` (`kernel/syscalls.cpp:197`,
  диспетчер `syscall_dispatcher.h` и таблица номеров генерируются из
  `headers/private/system/syscalls.h` утилитой `src/tools/gensyscalls`).
- В `headers/private/system/syscalls.h` на коммите `ebf0ff7` объявлено 303
  функции `_kern_*`.
- Кроме обычных вызовов есть `_kern_generic_syscall(subsystem, function, ...)`:
  подсистемы регистрируются через `register_generic_syscall()`. Пример —
  подсистема `"cache"` (`CACHE_SYSCALLS`, `kernel/cache/file_cache.cpp:1290`).
  Версию подсистемы можно узнать через `B_SYSCALL_INFO`
  (`kernel/syscalls.cpp:108-156`).

## Минимальный набор для оболочки, терминала и файлового менеджера

| Группа | Системные вызовы (`_kern_*`) | Зачем Vantra |
|---|---|---|
| Процессы и потоки | `find_thread`, `spawn_thread`, `resume_thread`, `suspend_thread`, `exit_thread`, `wait_for_thread_etc`, `get_thread_info`, `get_next_thread_info`, `load_image`, `exec`, `fork`, `exit_team`, `wait_for_team`, `kill_team`, `get_current_team`, `get_team_info`, `get_next_team_info`, `process_info` | запуск shell, терминала, файлового менеджера и сервисов как отдельных команд/потоков |
| Память | `create_area`, `delete_area`, `clone_area`, `resize_area`, `map_file`, `unmap_memory`, `set_memory_protection`, `area_for`, `get_area_info`, `get_next_area_info`, `reserve_address_range`, `unreserve_address_range` | куча libroot, общие буферы, загрузка ELF |
| Синхронизация | `create_sem`, `delete_sem`, `acquire_sem`, `acquire_sem_etc`, `release_sem`, `release_sem_etc`, `get_sem_count`, `get_sem_info`, `get_next_sem_info`, `set_sem_owner`, `mutex_lock`, `mutex_unblock` | потоки внутри приложений и сервисов |
| Файлы и каталоги | `open`, `open_dir`, `open_entry_ref`, `open_parent_dir`, `read`, `readv`, `write`, `writev`, `seek`, `close`, `dup`, `dup2`, `read_stat`, `write_stat`, `read_dir`, `rewind_dir`, `create_dir`, `create_dir_entry_ref`, `remove_dir`, `read_link`, `create_symlink`, `create_link`, `unlink`, `rename`, `access`, `entry_ref_to_path`, `normalize_path`, `getcwd`, `setcwd`, `fsync`, `fcntl`, `flock`, `ioctl`, `sync`, `read_fs_info`, `write_fs_info`, `mount`, `unmount`, `next_device`, `get_next_fd_info`, `create_fifo`, `create_pipe`, `select`, `poll` | работа с файлами и каталогами для shell (`ls`, `cat`, `cd`), терминала и файлового менеджера |
| Атрибуты и уведомления ФС | `open_attr`, `open_attr_dir`, `read_attr`, `write_attr`, `stat_attr`, `remove_attr`, `rename_attr`, `start_watching`, `stop_watching` | атрибуты Haiku и слежение за изменениями файлов |
| Время и таймеры | `system_time`, `get_clock`, `set_clock`, `get_timezone`, `set_timezone`, `snooze_etc`, `create_timer`, `set_timer`, `get_timer`, `delete_timer` | часы, задержки, периодические задачи |
| Сигналы | `send_signal`, `set_signal_mask`, `sigaction`, `sigwait`, `sigsuspend`, `sigpending`, `set_signal_stack`, `restore_signal_frame` | Ctrl-C в терминале, завершение процессов |
| Системная информация | `get_system_info`, `get_cpu_info`, `get_cpu_topology_info`, `get_cpuid`, `get_loadavg`, `getresuid`, `getresgid`, `getgroups`, `is_computer_on`, `debug_output` | настройки, статистика, отладочный вывод |
| Общие вызовы | `generic_syscall` | доступ к подсистемам вроде кэша без новых номеров вызовов |

## Порты IPC

Порты — основной механизм обмена сообщениями между процессами Haiku (не путать
с TCP/UDP-портами). Сообщение состоит из целочисленного кода и буфера байтов;
порт имеет ограничение длины очереди, операции чтения и записи поддерживают
таймаут.

| Системный вызов (`_kern_*`) | Назначение |
|---|---|
| `create_port(queueLength, name)` | создать порт с очередью и именем |
| `delete_port(id)` | удалить порт |
| `close_port(id)` | закрыть дескриптор порта |
| `find_port(name)` | найти порт по имени |
| `port_count(id)` | число сообщений в очереди |
| `port_buffer_size_etc(id, flags, timeout)` | размер следующего сообщения |
| `read_port_etc(id, &code, buffer, size, flags, timeout)` | принять сообщение |
| `write_port_etc(id, code, buffer, size, flags, timeout)` | отправить сообщение |
| `writev_port_etc(id, code, vecs, count, size, flags, timeout)` | отправить сообщение из нескольких буферов |
| `get_port_info(id, info)`, `get_next_port_info(team, &cookie, info)` | информация о портах |
| `set_port_owner(id, team)` | передать порт другой команде |
| `get_port_message_info_etc(...)` | информация о следующем сообщении |

Реализация: `kernel/port.cpp`, заголовок `headers/private/kernel/port.h`,
пользовательский API — `headers/os/kernel/OS.h` (`create_port`, `read_port_etc`
и т. д.).

### Что строить поверх портов

- Сервис сеанса Vantra: один именованный порт, запросы `code` + буфер.
- Сервис настроек: чтение/запись параметров, подписка на изменения.
- Сервис уведомлений: события `code` + полезная нагрузка.
- Обмен между shell и терминалом, файловым менеджером и рабочим столом.

Для прикладного уровня можно использовать `BMessenger`/`BMessage` из
libbe, если решим вендорить kits Haiku; они всё равно опираются на эти вызовы
портов.

## Что понадобится позже для браузера и рабочего стола

- Сеть: `socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`,
  `sendto`, `recvfrom`, `sendmsg`, `recvmsg`, `shutdown_socket`,
  `getsockopt`, `setsockopt`, `getpeername`, `getsockname`, `socketpair`,
  `get_next_socket_stat`.
- Графика: пока интерфейс не спроектирован. В ядре есть
  `_kern_frame_buffer_update` (`kernel/frame_buffer_console.cpp`) и
  `get_cpu_info`/`get_system_info`, но полноценный оконный интерфейс требует
  отдельного решения (app_server Haiku или собственный сервис поверх
  разделяемой памяти и портов).
- Управление дисками: `get_next_disk_device_id`, `get_disk_device_data`,
  `get_disk_system_info` и остальные `_kern_*` из `DiskDeviceDefs.h` — по мере
  появления собственного файлового менеджера/установщика.

## Правило для Vantra

Пользовательский слой не вызывает внутренние функции ядра напрямую. Если
нужного вызова нет, сначала ищем существующий `_kern_*` в
`headers/private/system/syscalls.h` или подсистему `generic_syscall`, а затем
регистрируем новый вызов или подсистему через задачу в `TODO.md`.

## Данные для About (T-046)

- Память и общая информация о системе: `_user_get_system_info()` в
  `kernel/system_info.cpp` (строка ~578), пользовательский вызов
  `system_info()`. Поля для About: физическая память, свободный блок.
- Список программ (team) и их память: `fill_team_info()` в
  `kernel/team.cpp` (строка ~2692), наружу через `get_next_team_info()`.
  Для полосы занятости нужны имя и занятая память; занятую память по
  команде уточнить через `get_team_usage_info()` (проверить наличие в ABI).
- Вывод: отдельного системного вызова в ядро добавлять не нужно, всё
  есть. Отметка Claude: T-046 выполнена проверкой, код About берёт
  данные из этих вызовов.
