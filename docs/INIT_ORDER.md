# Порядок инициализации ядра

Документ описывает точки входа и порядок вызовов при загрузке ядра Haiku,
которое используется в Vantra. Номера строк соответствуют файлам в `kernel/`.

## Точка входа

| Что | Где | Примечание |
|---|---|---|
| `ENTRY(_start)` | `src/system/ldscripts/x86_64/kernel.ld` (Haiku upstream, в Vantra не вендорен) | Компоновщик ставит `_start` точкой входа ELF-образа ядра. |
| `_start(kernel_args* bootKernelArgs, int currentCPU)` | `kernel/main.cpp:98` | Принимает аргументы загрузчика и номер текущего CPU. Для не-x86_64 архитектур точка входа и передача аргументов могут отличаться. |
| `main2(void*)` | `kernel/main.cpp:292` | Кернельный поток, создаётся в `_start` и продолжает инициализацию после запуска планировщика. |
| `platform_start_kernel()` | `src/system/boot/platform/efi/start.cpp` (Haiku upstream, в Vantra не вендорен) | Загрузчик EFI передаёт управление ядру. Сам загрузчик в `kernel/` не входит. |

## Этап 1: `_start` до запуска планировщика

1. Проверка версии и размера `kernel_args` (`kernel/main.cpp:100-112`).
2. `smp_set_num_cpus()` и рандеву CPU (`kernel/main.cpp:114-123`).
3. `cpu_preboot_init_percpu()` и `thread_preboot_init_percpu()` (`kernel/main.cpp:126-127`).
4. `arch_platform_init()`, `debug_init()`, `set_dprintf_enabled(true)` — вывод в отладочную консоль (`kernel/main.cpp:132-139`).
5. `cpu_init()`, `cpu_init_percpu()`, `interrupts_init()` (`kernel/main.cpp:143-146`).
6. `vm_init()`, `boot_item_init()`, `debug_init_post_vm()`, `low_resource_manager_init()` (`kernel/main.cpp:149-154`).
7. `arch_platform_init_post_vm()`, `lock_debug_init()`, `driver_settings_init()`, `debug_init_post_settings()` (`kernel/main.cpp:157-161`).
8. `notifications_init()`, `team_init()`, `elf_init()`, `module_init()`, `haiku_sem_init()` (`kernel/main.cpp:163-171`).
9. `interrupts_init_post_vm()`, `cpu_init_post_vm()`, `commpage_init()` (`kernel/main.cpp:173-175`).
10. `call_all_cpus_sync(non_boot_cpu_init, ...)` (`kernel/main.cpp:179`).
11. `system_info_init()`, `smp_init()`, `cpu_build_topology_tree()` (`kernel/main.cpp:182-186`).
12. `timer_init()`, `rtc_init()`, `timer_init_post_rtc()`, `condition_variable_init()` (`kernel/main.cpp:188-194`).
13. `vm_init_post_sem()`, `generic_syscall_init()`, `smp_init_post_generic_syscalls()` (`kernel/main.cpp:198-201`).
14. `scheduler_init()`, `thread_init()`, `kernel_daemon_init()`, `stack_protector_init()` (`kernel/main.cpp:203-209`).
15. `arch_platform_init_post_thread()`, `interrupts_init_io()`, `vm_init_post_thread()`, `low_resource_manager_init_post_thread()` (`kernel/main.cpp:210-216`).
16. `dpc_init()`, `vfs_init()`, при `ENABLE_SWAP_SUPPORT` — `swap_init()` (`kernel/main.cpp:218-224`).
17. `realtime_sem_init()`, `xsi_sem_init()`, `xsi_msg_init()` (`kernel/main.cpp:226-228`).
18. Создаётся поток `main2` (`spawn_kernel_thread`, `resume_thread`) (`kernel/main.cpp:233-235`).
19. `scheduler_enable_scheduling()`, пробуждение AP CPU через `smp_wake_up_non_boot_cpus()`, `smp_cpu_rendezvous()` (`kernel/main.cpp:238-244`).
20. `gKernelStartup = false`, `scheduler_start()`, `enable_interrupts()` (`kernel/main.cpp:248-255`).

Не-загрузочные CPU после пробуждения проходят ветку `kernel/main.cpp:256-273`:
`arch_cpu_global_tlb_invalidate()`, `smp_per_cpu_init()`, два рандеву и
`arch_cpu_global_tlb_invalidate()` → `scheduler_start()` → `enable_interrupts()`.

## Этап 2: поток `main2`

| Вызов | Файл:строка |
|---|---|
| `start_system_profiler()` (при `SYSTEM_PROFILER`) | `kernel/debug/system_profiler.cpp:1469` |
| `boot_splash_init()` | `kernel/boot_splash.cpp:45` |
| `commpage_init_post_cpus()` | `kernel/commpage.cpp:106` |
| `port_init()` | `kernel/port.cpp:932` |
| `user_mutex_init()` | `kernel/locks/user_mutex.cpp:214` |
| `system_notifications_init()` | `kernel/system_info.cpp:560` |
| `scheduler_loadavg_init()` | `kernel/scheduler/scheduler_load.cpp:39` |
| `module_init_post_threads()` | `kernel/module.cpp:1838` |
| `init_user_debug()` | `kernel/debug/user_debugger.cpp:515` |
| `init_messaging_service()` | `kernel/messaging/MessagingService.cpp:528` |
| `vfs_bootstrap_file_systems()` | `kernel/fs/vfs_boot.cpp:437` |
| `device_manager_init()` | `kernel/device_manager/device_manager.cpp:2477` |
| `legacy_driver_add_preloaded()` | `kernel/device_manager/legacy_drivers.cpp` |
| `interrupts_init_post_device_manager()` | `kernel/interrupts.cpp:238` |
| `vfs_mount_boot_file_system()` | `kernel/fs/vfs_boot.cpp:470` |
| `swap_init_post_modules()` (при `ENABLE_SWAP_SUPPORT`) | `kernel/vm/VMAnonymousCache.cpp:1599` |
| `cpu_init_post_modules()` | `kernel/cpu.cpp:132` |
| `vm_init_post_modules()` | `kernel/vm/vm.cpp:3719` |
| `debug_init_post_modules()` | `kernel/debug/debug.cpp:1793` |
| `device_manager_init_post_modules()` | `kernel/device_manager/device_manager.cpp:2501` |
| `boot_splash_uninit()` | `kernel/boot_splash.cpp:60` |
| `vm_free_kernel_args()` | `kernel/vm/vm.cpp` |
| `__find_directory(B_SYSTEM_SERVERS_DIRECTORY, ...)` | `src/system/libroot/os/find_directory.cpp:274` (вне `kernel/`) |
| `load_image()` + `resume_thread()` для `launch_daemon` | `kernel/team.cpp:3768`, `kernel/thread.cpp:3640` |

`main2` не инициализирует новые подсистемы ядра напрямую после запуска
`launch_daemon`: дальнейшая загрузка пользовательского окружения выполняется
процессом `/system/servers/launch_daemon`.

## Инициализация подсистем: сводная таблица

| Подсистема | Функция инициализации | Файл:строка | Где вызывается |
|---|---|---|---|
| Отладочная консоль | `debug_init()` | `kernel/debug/debug.cpp:1723` | `_start` |
| Платформа x86 | `arch_platform_init()` | `kernel/arch/x86/arch_platform.cpp:23` | `_start` |
| CPU | `cpu_init()` | `kernel/cpu.cpp:41` | `_start` |
| Прерывания | `interrupts_init()` | `kernel/interrupts.cpp:178` | `_start` |
| Виртуальная память | `vm_init()` | `kernel/vm/vm.cpp:3598` | `_start` |
| Элементы загрузки | `boot_item_init()` | `kernel/boot_item.cpp:69` | `_start` |
| Настройки драйверов | `driver_settings_init()` | `src/system/libroot/os/driver_settings.cpp:637` (вне `kernel/`) | `_start` |
| Уведомления | `notifications_init()` | `kernel/events/Notifications.cpp:612` | `_start` |
| Команды (процессы) | `team_init()` | `kernel/team.cpp:2876` | `_start` |
| ELF-загрузчик | `elf_init()` | `kernel/elf.cpp:2856` | `_start` |
| Модули | `module_init()` | `kernel/module.cpp:1795` | `_start` |
| Семафоры | `haiku_sem_init()` | `kernel/sem.cpp:404` | `_start` |
| Commpage | `commpage_init()` | `kernel/commpage.cpp:75` | `_start` |
| Системная информация | `system_info_init()` | `kernel/system_info.cpp:551` | `_start` |
| SMP | `smp_init()` | `kernel/smp.cpp:1323` | `_start` |
| Таймер | `timer_init()` | `kernel/timer.cpp:209` | `_start` |
| Часы реального времени | `rtc_init()` | `kernel/real_time_clock.cpp:106` | `_start` |
| Условные переменные | `condition_variable_init()` | `kernel/condition_variable.cpp:530` | `_start` |
| Универсальные системные вызовы | `generic_syscall_init()` | `kernel/syscalls.cpp:221` | `_start` |
| Планировщик | `scheduler_init()` | `kernel/scheduler/scheduler.cpp:836` | `_start` |
| Потоки | `thread_init()` | `kernel/thread.cpp:2849` | `_start` |
| Фоновые задачи ядра | `kernel_daemon_init()` | `kernel/kernel_daemon.cpp:299` | `_start` |
| Защита стека | `stack_protector_init()` | `kernel/lib/stack_protector.cpp:30` | `_start` |
| DPC | `dpc_init()` | `kernel/DPC.cpp:315` | `_start` |
| VFS | `vfs_init()` | `kernel/fs/vfs.cpp:5368` | `_start` |
| POSIX семафоры | `realtime_sem_init()` | `kernel/posix/realtime_sem.cpp:646` | `_start` |
| POSIX XSI IPC | `xsi_sem_init()`, `xsi_msg_init()` | `kernel/posix/xsi_semaphore.cpp:618`, `kernel/posix/xsi_message_queue.cpp:468` | `_start` |
| Порты IPC | `port_init()` | `kernel/port.cpp:932` | `main2` |
| Пользовательские мьютексы | `user_mutex_init()` | `kernel/locks/user_mutex.cpp:214` | `main2` |
| Загрузка драйверов | `device_manager_init()` | `kernel/device_manager/device_manager.cpp:2477` | `main2` |
| Сеть загрузки | `vfs_mount_boot_file_system()` | `kernel/fs/vfs_boot.cpp:470` | `main2` |
| Запуск пользовательского пространства | `load_image()` для `launch_daemon` | `kernel/team.cpp:3768` | `main2` |

## Замечания для Vantra x86-64 EFI

- `kernel/platform/efi/platform.cpp` в вендоренной копии — заглушка; платформенная
  инициализация x86-64 выполняется в `kernel/arch/x86/arch_platform.cpp`.
- Загрузчик и его передача управления (`src/system/boot/platform/efi/`) в
  репозиторий Vantra пока не входят; при сборке из Haiku upstream используется
  загрузчик оттуда же.
- `_start` рассчитан на SMP: до `smp_trap_non_boot_cpus()` не-загрузочные CPU
  ждут, а после `smp_wake_up_non_boot_cpus()` входят в общий планировщик.
