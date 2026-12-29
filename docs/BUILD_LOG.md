# Журнал сборки ядра

## 2026-12-29 — T-002, первая сборка `kernel_x86_64`

Собрано ядро Vantra из `kernel/` без изменений исходников (каталог
идентичен `src/system/kernel` Haiku на коммите
`ebf0ff724d4ba69c3e15a16014430325eb391234`).

### Окружение

- Хост: Arch Linux x86_64.
- Кросс-компилятор: GCC 15.3.0 (`x86_64-unknown-haiku`), собран из
  buildtools Haiku в `/mnt/sandbox_data/vantra-build`.
- Buildtools: `git clone https://github.com/haiku/buildtools`, Jam
  2.5-haiku-20211029.
- `nasm` 3.02 и `xorriso` 1.5.8 — локальные сборки/распаковка в
  `/mnt/sandbox_data/vantra-build/tools`.
- Дерево Haiku: `/home/programmer/projects/haiku-kernel-base`, коммит
  `ebf0ff724d4ba69c3e15a16014430325eb391234`. В worktree
  `/mnt/sandbox_data/vantra-build/haiku-src` каталог `src/system/kernel`
  заменён симлинком на `kernel/` Vantra.
- Выходной каталог: `/mnt/sandbox_data/vantra-build/generated.vantra`,
  конфигурация через
  `haiku-src/configure --cross-tools-source ... --cross-tools-prefix .../x86_64-unknown-haiku-`.

### Команда

```sh
cd /mnt/sandbox_data/vantra-build/generated.vantra
PATH=/mnt/sandbox_data/vantra-build/tools/bin:/mnt/sandbox_data/vantra-build/buildtools/jam/bin.linuxx86:$PATH \
  jam -q -sHAIKU_OUTPUT_DIR=/mnt/sandbox_data/vantra-build/generated.vantra kernel_x86_64
```

Полный вывод сохранён в `/mnt/sandbox_data/vantra-build/kernel-build.log`
(2608 строк).

### Результат

- Код возврата: 0, `...updated 862 target(s)...`.
- Артефакт:
  `/mnt/sandbox_data/vantra-build/generated.vantra/objects/haiku/x86_64/release/system/kernel/kernel_x86_64`
- Размер: 2,3 МиБ; тип: `ELF 64-bit LSB executable, x86-64, dynamically linked`.
- SHA-256: `ba4cb2cf71697b2b2d0aa752cc3c994f5669d3f7140cd199aad85810bd185a8c`.
- Предупреждения компилятора: 285 строк с `warning` в логе, все — в
  исходниках Haiku (`src/kits/package`, `src/build/libbe` и т. п.), не в
  `kernel/`. Ошибок сборки нет.

### Выводы для следующих задач

- Ядро Vantra собирается как штатное ядро Haiku x86-64 без правок `kernel/`
  и без изменений `docs/FORK_CHANGES.md`.
- Для проверки загрузки в QEMU загрузочный образ (`@nightly-anyboot`) с
  этим ядром собран в T-004 (см. ниже).

## 2026-12-29 — T-004, сборка anyboot-образа с ядром Vantra

### Команда

```sh
cd /mnt/sandbox_data/vantra-build/generated.vantra
PATH=/mnt/sandbox_data/vantra-build/tools/bin:/mnt/sandbox_data/vantra-build/buildtools/jam/bin.linuxx86:$PATH \
  jam -q -sHAIKU_REVISION=hrev66666 \
  -sHAIKU_OUTPUT_DIR=/mnt/sandbox_data/vantra-build/generated.vantra \
  @nightly-anyboot
```

### Особенности сборки

- `HAIKU_REVISION=hrev66666` нужен, потому что в shallow-клоне Haiku нет
  тегов `hrev*` и `determine_haiku_revision` иначе завершается ошибкой.
- Загрузка пакетов HaikuPorts с `eu.hpkg.haiku-os.org` дважды срывалась по
  TLS (`GnuTLS: The TLS connection was non-properly terminated`); повторный
  запуск `jam` докачивал пакеты.
- После сбоя загрузки `*_devel`-пакета Jam иногда не извлекал его в
  `build_packages/<порт>-<версия>`. Пришлось вручную выполнить
  `objects/linux/x86_64/release/tools/package/package extract -C ...` для
  `glu_devel` и `libwebp_devel` (порядок действий записан в `AGENTS.md`).

### Результат

- Код возврата: 0, `...updated 2561 target(s)...`.
- Образ:
  `/mnt/sandbox_data/vantra-build/generated.vantra/haiku-nightly-anyboot.iso`,
  659 МиБ.
- В `objects/haiku/x86_64/packaging/packages_build/regular/hpkg_-haiku.hpkg/contents/kernel_x86_64`
  лежит ядро, собранное из `kernel/` Vantra (после `XRes`, SHA-256
  `f259887d67af7f4650a813f395b1ac144c902bdf9179b47bcfd267602234bbd4`).
- Запуск через `scripts/run-qemu.sh` с OVMF (UEFI), 2 ГБ RAM, 2 vCPU:
  загрузчик `Haiku` стартует, загружает `kernel_x86_64` (адрес входа
  `0xffffffff8006be50`), ядро инициализирует платформу и драйверы
  (ATA/AHCI, PS/2, сеть `ipro1000`, USB, звук). За 45 секунд работы
  падений ядра в serial-логе нет.

## 2026-12-29 — T-021, сборка `vantra-shell` и образа с пользовательским слоем

### Интеграция слоя в сборочное дерево Haiku

- Каталог `vantra/` подключён симлинком в `haiku-src/vantra`.
- В `generated.vantra/UserBuildConfig` прописано
  `DeferredSubInclude HAIKU_TOP vantra ;`; корневой `vantra/Jamfile`
  подключает `vantra/shell`.
- `vantra/shell/Jamfile` устанавливает `vantra-shell` и ссылку `vshell`
  в `/boot/system/non-packaged/bin`. Это важно: в загруженном образе
  `packagefs` монтируется поверх `/boot/system`, и файлы, установленные
  напрямую в `/system/bin` через `AddFilesToHaikuImage`, не видны.
  Каталог `system/non-packaged/bin` — shine-through и входит в `PATH`
  из `SetupEnvironment`.

### Команды

```sh
cd /mnt/sandbox_data/vantra-build/generated.vantra
export PATH=/mnt/sandbox_data/vantra-build/tools/bin:/mnt/sandbox_data/vantra-build/buildtools/jam/bin.linuxx86:$PATH
jam -q -sHAIKU_REVISION=hrev66666 vantra-shell
jam -q -sHAIKU_REVISION=hrev66666 @nightly-anyboot
```

### Результат

- `vantra-shell` собирается кросс-компилятором Haiku без предупреждений
  (также проверена сборка `gcc -Wall -Wextra -Werror -std=c11 -O2` на
  хосте). Бинарник: `objects/haiku/x86_64/release/shell/vantra-shell`,
  ELF 64-bit x86-64, ~19 КБ.
- Образ `haiku-nightly-anyboot.iso` (659 МиБ) собирается с ядром Vantra
  и `vantra-shell` в `/boot/system/non-packaged/bin`.
- В QEMU подтверждено, что после загрузки видны
  `/boot/system/non-packaged/bin/vantra-shell` и `vshell`, оболочка
  работает (подробности в `docs/BOOT_LOG.md`).
