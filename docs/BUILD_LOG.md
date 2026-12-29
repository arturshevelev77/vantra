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
- Для проверки загрузки в QEMU остаётся собрать загрузочный образ
  (`@nightly-anyboot`) с этим ядром и запустить его через
  `scripts/run-qemu.sh` (задача T-004).
