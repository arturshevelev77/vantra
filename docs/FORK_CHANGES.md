# Отличия от Haiku

Каждое отличие от Haiku записывается сюда: файл, что поменяли, зачем, ID задачи. Во всех записях ниже kernel/ не меняется.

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

## data/launch/user: вход в систему (T-047, T-051)

- Файл: `data/launch/user` в дереве Haiku (сборочная копия).
- Убрано: служба Deskbar (правая панель Haiku), задание
  `create-installer-link` (ярлык «Installer» на рабочем столе),
  зависимость `first-login` от Deskbar (без неё задание не запускалось бы).
- Меню Vantra (`vantra/menubar`) запускается через `boot/launch` ярлык.
- Применяется: `scripts/patch_haiku_launch.py <haiku>/data/launch/user`.
- Курсор по умолчанию: масштаб геометрии под 32-единичное пространство
  Haiku (видимый размер ~22 px), см. `vantra/brand/cursor/gen_pointer.py`.

## Декоратор окон: MacDecorator по умолчанию (T-055)

- Файлы в дереве Haiku (сборочная копия, не этот репозиторий):
  `build/jam/packages/HaikuExtras`, `src/servers/app/decorator/DecorManager.cpp`.
- Что меняем:
  1. `HaikuExtras` — аддон `MacDecorator` добавлен в пакет `haiku_extras`
     (Haiku не ставил его в образ: комментарий про stack-and-tile устарел,
     аддон уже сидит на `SATDecorator`; `WinDecorator` по-прежнему вне образа).
  2. `DecorManager.cpp` — в конструкторе, если настройка декоратора не
     сохранена, вместо встроенного `Default` (SATDecorator) загружается
     `/boot/system/add-ons/decorators/MacDecorator`.
- Зачем: окна Vantra должны выглядеть как в Mac OS 8.1 — полосатый заголовок,
  квадратные кнопки close/minimize/zoom, чёрная рамка. Это штатный декоратор
  Haiku «resembling Mac OS 8 and 9», свои код отрисовки не пишем.
- Как применяется: `scripts/patch_haiku_mac_decorator.py <haiku-src>`.
  Идемпотентен; запускать перед сборкой образа.
- Ядро (`kernel/`) не затронуто.

## Канонические патчи (T-062)

Все изменения в дереве Haiku ниже лежат в `vantra/patches/` и снимаются с базы
ebf0ff724d4ba69c3e15a16014430325eb391234. Проверено: накладываются на чистую базу
(`git apply --check`) и распознаются как применённые (`git apply -R --check`).

- `0001-app_server-vantra-default-pointer.patch` — курсор по умолчанию (T-051), `src/servers/app/CursorData.cpp`.
- `0002-launch-no-deskbar-no-installer-link.patch` — вход без Deskbar и ссылки Installer (T-047, T-051), `data/launch/user`.
- `0003-mac-decorator-default.patch` — MacDecorator по умолчанию (T-055), `build/jam/packages/HaikuExtras`, `src/servers/app/decorator/DecorManager.cpp`.

Скрипты `scripts/patch_*.py` пока оставлены: `check-vantra.sh` на них опирается.
Удалить их можно после перевода проверок на патчи.
