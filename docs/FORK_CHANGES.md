# Отличия от Haiku

Пока отличий нет. Каждое изменение в kernel/ записывается сюда: файл, что поменяли, зачем, ID задачи.

## app_server: курсор по умолчанию (T-051)

- Файл: `src/servers/app/CursorData.cpp` в дереве Haiku (сборочная копия,
  не этот репозиторий).
- Что меняем: массив `kCursorSystemDefault` (стрелка по умолчанию). Новый
  HVIF-блоб лежит в `vantra/brand/cursor/vantra-pointer.inc`, генерируется
  `vantra/brand/cursor/gen_pointer.py`.
- Зачем: стрелка Haiku заменена на собственную (белая заливка, чёрный
  контур, пропорции классической стрелки), чтобы курсор был Vantra.
- Как применяется: `scripts/patch_app_server_cursor.py <haiku>/src/servers/app/CursorData.cpp`.
  Скрипт запускать перед сборкой `app_server`. Идемпотентен.
- Остальные стандартные курсоры (текст, ресайз, копирование) не меняются.
- Ядро (`kernel/`) не затронуто.
