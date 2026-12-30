# Инструкция для ИИ-агентов (Claude, OpenCode и другие)

Читай в таком порядке: README.md, docs/ARCHITECTURE.md, docs/FILES.md, docs/TASKS.md, TODO.md.

## Правила

1. Одна задача из TODO.md — один коммит, сообщение начинается с ID задачи, например `T-012: fix path parsing in vfs`.
2. Ветки: `claude/<задача>` или `opencode/<задача>`. В main попадает только проверенная работа.
3. Файлы в `kernel/` меняем только если задача это требует. Каждое отличие от Haiku дописываем в docs/FORK_CHANGES.md.
4. Не придумывай API. Если функции нет, сначала найди её через grep по kernel/ и ссылайся на путь к файлу.
5. Не удаляй атрибуцию Haiku и заголовки лицензии.
6. Перед коммитом: сборка проходит (когда будет готова), не появились новые предупреждения, TODO.md обновлён.
7. Если задача не выполнима, пиши причину в TODO.md, а не меняй соседние файлы «заодно».
8. Правки документации в docs/ делаются вместе с кодом, который они описывают.

## Как собрать

Проверено 2026-12-29 на Arch Linux x86_64 (T-001). Сборочные файлы лежат вне
репозитория, в `/mnt/sandbox_data/vantra-build`; при другой раскладке меняйте
`BUILD_DIR`. Само дерево Haiku нужно для заголовков, `build/jam`,
`src/system/boot` и `src/libroot`; оно берётся из `/home/programmer/projects/haiku-kernel-base`
на коммите `ebf0ff724d4ba69c3e15a16014430325eb391234`. `kernel/` Vantra
подменяет `src/system/kernel` в рабочей копии Haiku (worktree в
`$BUILD_DIR/haiku-src`), чтобы собиралось именно наше ядро.

### 1. Инструменты

Нужны `git`, `curl`, `bsdtar`, `make`, `gcc`/`g++`, `python3`. Системных
`nasm` и `xorriso` может не быть — их можно поставить локально:

```sh
export BUILD_DIR=/mnt/sandbox_data/vantra-build
mkdir -p "$BUILD_DIR/tools/bin"

# nasm (нужен configure для проверки ассемблера)
cd "$BUILD_DIR/tools"
curl -fsSL -o nasm.tar.gz https://www.nasm.us/pub/nasm/releasebuilds/3.02/nasm-3.02.tar.gz
tar -xzf nasm.tar.gz && cd nasm-3.02
./configure --prefix="$BUILD_DIR/tools/nasm" && make -j"$(nproc)" && make install
ln -sf "$BUILD_DIR/tools/nasm/bin/nasm" "$BUILD_DIR/tools/bin/nasm"

# xorriso + libburn/libisofs/libisoburn (нужен для сборки anyboot ISO)
mkdir -p "$BUILD_DIR/tools/pkgs" "$BUILD_DIR/tools/root"
cd "$BUILD_DIR/tools/pkgs"
for f in libburn-1.5.8-1-x86_64.pkg.tar.zst \
         libisofs-1.5.8.2-2-x86_64.pkg.tar.zst \
         libisoburn-1.5.8.2-1-x86_64.pkg.tar.zst; do
    curl -fsSL -o "$f" "https://geo.mirror.pkgbuild.com/extra/os/x86_64/$f"
    bsdtar -xf "$f" -C "$BUILD_DIR/tools/root"
done
cat > "$BUILD_DIR/tools/bin/xorriso" <<EOF
#!/bin/sh
LD_LIBRARY_PATH=$BUILD_DIR/tools/root/usr/lib\${LD_LIBRARY_PATH:+:\$LD_LIBRARY_PATH} \\
    exec $BUILD_DIR/tools/root/usr/bin/xorriso "\$@"
EOF
chmod +x "$BUILD_DIR/tools/bin/xorriso"
export PATH="$BUILD_DIR/tools/bin:$PATH"
```

### 2. Buildtools и jam

```sh
cd "$BUILD_DIR"
git clone https://github.com/haiku/buildtools buildtools
cd buildtools/jam
make
# собранный jam: $BUILD_DIR/buildtools/jam/bin.linuxx86/jam
```

### 3. Кросс-компилятор (один раз)

```sh
mkdir -p "$BUILD_DIR/generated.x86_64"
cd "$BUILD_DIR/generated.x86_64"
PATH="$BUILD_DIR/tools/bin:$PATH" \
  /home/programmer/projects/haiku-kernel-base/configure \
  --cross-tools-source "$BUILD_DIR/buildtools" \
  --build-cross-tools x86_64 -j"$(nproc)"
# результат: $BUILD_DIR/generated.x86_64/cross-tools-x86_64/bin/x86_64-unknown-haiku-gcc
```

Этап долгий (GCC 15.3 для Haiku собирается минуты 20–40). Лог удобно
перенаправлять в файл: `> "$BUILD_DIR/cross-tools.log" 2>&1`.

### 4. Рабочая копия Haiku с нашим kernel/

```sh
cd /home/programmer/projects/haiku-kernel-base
git worktree add --detach "$BUILD_DIR/haiku-src" ebf0ff724d4ba69c3e15a16014430325eb391234
cd "$BUILD_DIR/haiku-src"
rm -rf src/system/kernel
ln -s /home/programmer/projects/vantra/kernel src/system/kernel
```

### 5. Настройка сборочного каталога с нашим kernel/ и сборка ядра

```sh
mkdir -p "$BUILD_DIR/generated.vantra"
cd "$BUILD_DIR/generated.vantra"
PATH="$BUILD_DIR/tools/bin:$PATH" \
  "$BUILD_DIR/haiku-src/configure" \
  --cross-tools-source "$BUILD_DIR/buildtools" \
  --cross-tools-prefix \
  "$BUILD_DIR/generated.x86_64/cross-tools-x86_64/bin/x86_64-unknown-haiku-"

export PATH="$BUILD_DIR/tools/bin:$BUILD_DIR/buildtools/jam/bin.linuxx86:$PATH"
jam -q -sHAIKU_REVISION=hrev66666 kernel_x86_64
# ядро: objects/haiku/x86_64/release/system/kernel/kernel_x86_64
```

### 6. Подключение пользовательского слоя Vantra

Пользовательский слой собирается теми же правилами Jam, что и остальной
Haiku: каталог `vantra/` из репозитория подключается в дерево Haiku
симлинком, а его `Jamfile` — через `UserBuildConfig` сборочного каталога:

```sh
ln -sfn /home/programmer/projects/vantra/vantra "$BUILD_DIR/haiku-src/vantra"
cat > "$BUILD_DIR/generated.vantra/UserBuildConfig" <<'EOF'
DeferredSubInclude HAIKU_TOP vantra ;
EOF
```

`UserBuildConfig` читается до разбора корневого `Jamfile` и инициализации
build features (в том числе заголовков GCC из `gcc_syslibs_devel`), поэтому
обычный `SubInclude` там не подходит — компиляция падает на `stddef.h`.
`DeferredSubInclude` откладывает включение до конца корневого `Jamfile`,
когда каталоги уже настроены. Корневой `vantra/Jamfile` подключает
компоненты через `SubInclude HAIKU_TOP vantra <имя> ;`.

Важно: в образе с пакетами Haiku `packagefs` монтируется на `/boot/system`
и показывает только пакеты и shine-through каталоги (`cache`,
`non-packaged`, `packages`, `settings`, `var`). Файлы, добавленные через
`AddFilesToHaikuImage system bin` или `system data ...`, в загруженной
системе не видны. Собственные файлы пользовательского слоя кладём в
`system non-packaged ...` (прежде всего `system non-packaged bin` — он
входит в `PATH`) или в `home config ...`.

Отдельный компонент можно собрать так:

```sh
cd "$BUILD_DIR/generated.vantra"
export PATH="$BUILD_DIR/tools/bin:$BUILD_DIR/buildtools/jam/bin.linuxx86:$PATH"
jam -q -sHAIKU_REVISION=hrev66666 vantra-shell
# бинарник: objects/haiku/x86_64/release/shell/vantra-shell
```

### 7. Сборка образа и запуск в QEMU

Полный anyboot-образ Haiku с нашим `kernel/` и пользовательским слоем
Vantra (требует скачивания готовых пакетов Haiku и места на диске):

```sh
cd "$BUILD_DIR/generated.vantra"
export PATH="$BUILD_DIR/tools/bin:$BUILD_DIR/buildtools/jam/bin.linuxx86:$PATH"
jam -q -sHAIKU_REVISION=hrev66666 @nightly-anyboot
# образ: $BUILD_DIR/generated.vantra/haiku-nightly-anyboot.iso
cd /home/programmer/projects/vantra
scripts/run-qemu.sh "$BUILD_DIR/generated.vantra/haiku-nightly-anyboot.iso"
```

`HAIKU_REVISION` обязателен: shallow-клон Haiku без тегов, иначе Jam
падает на `determine_haiku_revision`. Загрузка пакетов HaikuPorts идёт с
`eu.hpkg.haiku-os.org` и иногда срывается по TLS — достаточно повторить
`jam`. Если после повтора компиляция не находит заголовки из `*_devel`
пакета, извлеките пакет вручную в каталог базового пакета:

```sh
cd "$BUILD_DIR/generated.vantra"
./objects/linux/x86_64/release/tools/package/package extract \
  -C build_packages/<порт>-<версия> download/<порт>_devel-<версия>.hpkg
```

`scripts/run-qemu.sh` использует UEFI (OVMF) и q35; для headless-проверки
`VANTRA_QEMU_DISPLAY=none VANTRA_QEMU_TIMEOUT=60 scripts/run-qemu.sh ...`.

## Где что править

Смотри docs/FILES.md: там по каждому каталогу написано, что он делает и когда туда заходить.
