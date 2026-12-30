# Передача работы (статус на 30.12.2026, ~11:40)

Цель: Vantra на Haiku с видом Mac OS 8 (About, курсор, окна, меню, обои).

## Сделано и собрано
- Меню Vantra: логотип-текст, Programs > Terminal (Haiku Terminal), About Vantra.
- About: баннер из фото обоев, монохромный логотип, платиновый фон, память из system_info.
- Курсор: классическая стрелка Mac (сетка 16x16, чёрный контур, белая заливка), генератор
  `vantra/brand/cursor/gen_pointer.py`, подстановка в app_server скриптом `scripts/patch_app_server_cursor.py`.
- Вход: Deskbar и ярлык Installer убраны (`scripts/patch_haiku_launch.py`).
- Проверка: `scripts/check-vantra.sh` (статическая; с `--boot` грузит QEMU, но первая загрузка
  долгая, маркер ожидания ещё не сделан).

## Не сделано
- Декорация окон Mac OS 8 (сейчас Haiku). Нужен свой декоратор app_server.
- Иконки рабочего стола Haiku/home/Trash (ресурсы Tracker), см. T-054.
- Контур окна при перетаскивании (T-052), патч app_server, см. промпт в opencode-logs/mimo.
- Обои на рабочем столе не применяются автоматически.
- Логотип в верхней панели — текст.

## Что проверить глазами после сборки
- Курсор (форма и размер), About (баннер, логотип), меню (Programs > Terminal).

## Команды
- Сборка образа: `cd $BUILD_DIR/generated.vantra && jam -q -sHAIKU_REVISION=hrev66666 @nightly-anyboot`
- Проверка: `scripts/check-vantra.sh` (или `--boot`).
