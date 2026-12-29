# Первый запуск ядра Vantra в QEMU (T-005)

Дата: 2026-12-29. Проверка выполнялась на anyboot-образе Haiku с ядром,
собранным из `kernel/` Vantra (см. `docs/BUILD_LOG.md`, задачи T-002 и
T-004). Пользовательская часть образа — штатный Haiku, так как свой
пользовательский слой Vantra ещё не написан.

## Параметры запуска

- QEMU 11.2.0, `-machine q35`, KVM, 2 vCPU, 2 ГБ RAM.
- Прошивка UEFI: `/usr/share/edk2/x64/OVMF_CODE.4m.fd` и копия
  `OVMF_VARS.4m.fd`.
- Образ: `haiku-nightly-anyboot.iso` (659 МиБ), CD-ROM SATA.
- Запуск: `VANTRA_QEMU_DISPLAY=none VANTRA_QEMU_TIMEOUT=70
  VANTRA_QEMU_VM_DIR=/tmp/... scripts/run-qemu.sh <образ>`.
- Serial-вывод пишется в `serial.log`, скриншот снимался через QEMU
  monitor (`screendump`).

## Ход загрузки по serial-логу

1. **OVMF** находит загрузочный DVD-ROM (`Boot0002`) и запускает
   EFI-загрузчик Haiku.
2. **Загрузчик Haiku** (`Welcome to the Haiku boot loader!`,
   `Haiku revision: hrev66666`) находит BFS-раздел, загружает
   `kernel_x86_64` и передаёт управление на
   `0xffffffff8006be50` после `ExitBootServices`.
   Сегменты ядра в логе: `text: 0xffffffff80000000, 0x1d9000`,
   `data: 0xffffffff801d9000, 0x67000`.
3. **Ранняя инициализация ядра** (`Welcome to kernel debugger output!`,
   debug level 2):
   - CPU 0/1 — AMD Ryzen 7 5700X (KVM), определены через CPUID;
   - PAT, SMEP, SMAP, XSAVEC, альтернативные патчи (altcodepatch);
   - APIC-таймер, commpage, `scheduler_init` (2 логических CPU);
   - SMBIOS QEMU Standard PC (Q35 + ICH9), ACPI (XSDT, FACP, APIC, HPET,
     MCFG), IO-APIC, PCI;
   - slab allocator, ACPI namespace/power button, PCI-контроллер.
4. **Драйверы и подсистемы**: PCI/ATA/AHCI, BFS и packagefs, сеть
   `ipro1000`, PS/2 мышь и клавиатура, USB, звук. Загружены расширения
   отладчика (`debugger/run_on_exit`, `hangman`, `disasm` и др.).
5. **Пользовательский слой Haiku**: `package_daemon` регистрирует
   `/boot/system` и `/boot/home/config`, проверяет согласованность
   томов и выполняет первичную обработку 109 пакетов; стартуют
   `app_server` и `FirstBootPrompt`.

## Что на экране

Через ~55 секунд после старта на экране рабочий стол Haiku с окном
`Welcome!` (выбор языка и раскладки, кнопки Install / Try it out) —
признак того, что `app_server` и графический стек этой сборки Haiku
успешно стартовали. В логе `app_server` сообщает:

```
app_server: Finding best mode for 1024x768 (8, 60 Hz, strict) failed
app_server: Finding best mode for 800x600 (8, 60 Hz) failed
app_server: Use 2832x2119 (8) instead.
```

Предупреждение не мешает работе; на выбор режима влияет `-vga std` без
дисплея. Скриншот получен в разрешении 2048x2048.

## Замечания и некритичные сообщения

- Ошибок загрузки ядра, паник и KDL в логе нет; ядро не падало.
- `kernel debugger extension`/`Welcome to kernel debugger output!` —
  штатный вывод ядра Haiku на serial при debug level 2, а не сообщение
  об аварии.
- В логе много `IOCache::_TransferRequestLine(): Failed to read into
  cache ..., trying uncached read` при чтении из CD-ROM: чтение
  продолжается без кэша, на загрузку не влияет.
- `REG: Failed to open shadow passwd DB file "/etc/shadow"` — в
  тестовом образе нет `/etc/shadow`.
- `AddOnManager::_RegisterAddOn(): InitCheck() ... virtio` и
  `bt: bluetooth_std_ops: Connection Thread error` — необязательные
  устройства/модули, отсутствующие в QEMU-конфигурации.
- Первый запуск образа дольше обычного: `package_daemon` выполняет
  первичную обработку пакетов (109 шт.) и создаёт `/boot/home/config`.
  При повторном запуске с тем же диском этот этап пропускается.

## Вывод

Ядро Vantra загружается под UEFI в QEMU и доводит штатный пользовательский
слой Haiku до рабочего стола. Блокеров для дальнейшей работы над Vantra нет;
следующий шаг — собственный пользовательский слой (T-021 и далее).

## Проверка `vantra-shell` в QEMU (T-021)

Дата: 2026-12-29. Образ пересобран с `vantra-shell` в
`/boot/system/non-packaged/bin` (см. `docs/BUILD_LOG.md`). Для проверки
внутри гостя временно добавлялись launch-job и скрипт в
`/boot/home/config/settings`; вывод скрипта передавался в серийный лог
через небольшой отладочный helper (`debug_printf`), т.к. в образе без
дополнительного COM-порта нет доступного пользователю устройства
последовательного порта. Временные файлы в итоговый образ и репозиторий
не входят.

Результаты запуска:

- `/boot/system/non-packaged/bin/vantra-shell` и ссылка `vshell` существуют
  и исполняются (`--version` печатает `vantra-shell 0.1`).
- Встроенные команды работают: `pwd`, `cd /system` + `pwd`, `ls /boot/home`,
  `ls non-packaged/bin`, `cat /boot/system/data/user_launch/user`.
- Запуск внешней программы из `PATH` (на примере `ls`) работает.
- Интерактивный режим с командами со stdin завершается с переданным кодом
  (`exit 3` → статус 3).
- Несуществующая команда в `-c` даёт ошибку и статус 127.
- Файлы, установленные ранее в `/system/bin`, в загруженной системе не
  видны из-за `packagefs`; поэтому установка перенесена в
  `/boot/system/non-packaged/bin` (shine-through каталог, входит в `PATH`).
