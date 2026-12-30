# Vantra

Пользовательская операционная система. Ядро — вендорено из Haiku (MIT), поверх него пишется собственный пользовательский слой: рабочий стол, файловый менеджер, терминал, настройки, браузер.

## Текущее состояние

- Ядро Haiku скопировано в `kernel/` (см. VENDOR.md).
- Пользовательский слой начат: минимальная оболочка `vantra/shell/`
  (`vantra-shell` и ссылка `vshell` в `/boot/system/non-packaged/bin`).
- Поверх оболочки: About (`vantra/about/`), меню-бар (`vantra/menubar/`), бренд (`vantra/brand/`), обои (`vantra/wallpaper/`).
- Ядро `kernel_x86_64` собирается через Jam с кросс-компилятором Haiku и
  загружается в QEMU с UEFI (OVMF) в составе anyboot-образа Haiku; см.
  `AGENTS.md`, `docs/BUILD_LOG.md` и `scripts/run-qemu.sh`.
- Оболочка `vantra-shell` проверена в QEMU-образе: встроенные команды и
  запуск внешних программ работают.

## Документация

- `AGENTS.md` — правила работы для ИИ-агентов (читать первым).
- `docs/ARCHITECTURE.md` — слои системы и как они связаны.
- `docs/FILES.md` — что делает каждый каталог и файл, где править при багах и как добавлять функции.
- `docs/BUILD_LOG.md` — журнал сборки ядра и образа.
- `docs/BOOT_LOG.md` — разбор первого запуска ядра в QEMU.
- `docs/TASKS.md` — разделение задач между Claude и OpenCode.
- `docs/DESIGN.md`, `docs/SERVICES.md`, `docs/SYSTEM_INTERFACE.md`, `docs/INIT_ORDER.md` — дизайн, сервисы, системный интерфейс, порядок инициализации.
- `docs/FORK_CHANGES.md` — отличия от Haiku в дереве сборки (вне kernel/).
- `docs/HANDOFF.md` — передача работы между сессиями.
- `docs/Vantra-Files-Guide.pdf` — то же описание файлов в PDF.
- `TODO.md` — текущие задачи с владельцем.
