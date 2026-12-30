#!/bin/sh
# Автопроверка Vantra: статические проверки сборки и (с --boot) загрузка в QEMU
# с снимком экрана и простыми проверками пикселей.
#
#   scripts/check-vantra.sh            # только статические проверки (быстро)
#   scripts/check-vantra.sh --boot     # + загрузка в QEMU, снимок экрана
#
# Переменные: BUILD_DIR (по умолчанию /mnt/sandbox_data/vantra-build).
# Код выхода: 0 — всё прошло, 1 — есть провалы.

set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
BUILD_DIR=${BUILD_DIR:-/mnt/sandbox_data/vantra-build}
GEN="$BUILD_DIR/generated.vantra"
HAIKU_SRC="$BUILD_DIR/haiku-src"
ISO="$GEN/haiku-nightly-anyboot.iso"
SHOT="$BUILD_DIR/check-screen.png"
BOOT=0
[ "${1:-}" = "--boot" ] && BOOT=1

PASS=0; FAIL=0
ok()   { PASS=$((PASS+1)); echo "  [ OK ] $1"; }
bad()  { FAIL=$((FAIL+1)); echo "  [FAIL] $1"; }
check() { if eval "$2"; then ok "$1"; else bad "$1"; fi; }

echo "== Исходники"
check "kernel/ не изменён относительно Haiku (VENDOR.md)" \
  "[ -z \"\$(cd $REPO && git diff --stat ebf0ff7 HEAD -- kernel/ 2>/dev/null)\" ]"
check "нет незакоммиченных правок в vantra/ и scripts/" \
  "[ -z \"\$(cd $REPO && git status --porcelain -- vantra scripts)\" ]"
check "Jamfile подключает shell, menubar, about, brand, wallpaper" \
  "for c in shell menubar about brand wallpaper; do grep -q \"vantra \$c\" $REPO/vantra/Jamfile || exit 1; done"
check "меню не содержит значка Apple или слов Apple/Mac OS" \
  "! grep -qiE 'apple|mac ?os|macintosh' $REPO/vantra/menubar/MenuBarApp.cpp $REPO/vantra/about/AboutApp.cpp"
check "About содержит строку атрибуции Haiku (MIT)" \
  "grep -q 'Based on Haiku (MIT)' $REPO/vantra/about/AboutApp.cpp"
check "LICENSE.haiku на месте" "[ -f $REPO/LICENSE.haiku ]"

echo "== Дерево Haiku для сборки"
check "app_server: курсор Vantra подставлен" \
  "python3 $REPO/scripts/patch_app_server_cursor.py $HAIKU_SRC/src/servers/app/CursorData.cpp 2>/dev/null | grep -qE 'patched|already' && grep -q 'kCursorSystemDefault' $HAIKU_SRC/src/servers/app/CursorData.cpp && python3 - <<PY
import re,sys
src=open('$HAIKU_SRC/src/servers/app/CursorData.cpp').read()
m=re.search(r'kCursorSystemDefault\[\] = \{(.*?)\};', src, re.S)
got=re.findall(r'0x[0-9a-f]{2}', m.group(1))
want=re.findall(r'0x[0-9a-f]{2}', open('$REPO/vantra/brand/cursor/vantra-pointer.inc').read())
sys.exit(0 if got==want else 1)
PY"
check "launch: Deskbar и ярлык Installer убраны из входа" \
  "! grep -q 'Be-TSKB\\|create-installer-link' $HAIKU_SRC/data/launch/user"

echo "== Артефакты сборки"
for b in vantra-shell vantra-menubar vantra-about; do
  check "бинарник $b собран" \
    "[ -x \$(find $GEN/objects -name $b -type f 2>/dev/null | head -1) ]"
done
check "образ ISO существует" "[ -s $ISO ]"
check "образ ISO новее последнего коммита" \
  "[ $ISO -nt $REPO/.git/HEAD ] || [ $ISO -nt \$(cd $REPO && git rev-parse --git-dir)/refs/heads/claude/design-requirements ]"
check "в логе nightly нет BUILD FAILURE" \
  "! grep -q 'BUILD FAILURE' $(ls -t $BUILD_DIR/build-nightly*.log 2>/dev/null | head -1) 2>/dev/null"

if [ $BOOT -eq 1 ]; then
  echo "== Загрузка в QEMU и снимок экрана"
  VARS=/tmp/vantra-check-vars.fd
  SOCK=/tmp/vantra-check-qmp.sock
  cp "$REPO/build/qemu/OVMF_VARS.fd" "$VARS" 2>/dev/null || cp /usr/share/edk2/x64/OVMF_VARS.4m.fd "$VARS"
  rm -f "$SOCK" "$SHOT.ppm"
  setsid -f qemu-system-x86_64 -machine q35 -accel kvm -cpu host -m 2G -smp 2 \
    -vga std -no-reboot \
    -drive if=pflash,format=raw,readonly=on,file=/usr/share/edk2/x64/OVMF_CODE.4m.fd \
    -drive if=pflash,format=raw,file="$VARS" \
    -serial file:"$BUILD_DIR/check-serial.log" -display none \
    -cdrom "$ISO" -monitor unix:"$SOCK",server,nowait >/dev/null 2>&1
  WAIT=${BOOT_WAIT:-360}  # первая загрузка Haiku ставит пакеты несколько минут
  sleep "$WAIT"
  python3 - "$SOCK" "$SHOT.ppm" <<'PY'
import socket, sys, time
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM); s.settimeout(10)
s.connect(sys.argv[1]); time.sleep(0.5)
try: s.recv(65536)
except Exception: pass
s.sendall(("screendump %s\n" % sys.argv[2]).encode())
time.sleep(2)
PY
  pkill -f "vantra-check-qmp.sock" 2>/dev/null
  check "снимок экрана получен" "[ -s $SHOT.ppm ]"
  if [ -s "$SHOT.ppm" ]; then
    magick "$SHOT.ppm" "$SHOT" 2>/dev/null
    check "в serial-логе нет паники ядра" \
      "! grep -qi 'panic' $BUILD_DIR/check-serial.log"
    check "в serial-логе запустился app_server" \
      "grep -q 'app_server' $BUILD_DIR/check-serial.log"
    check "на экране есть синий фон рабочего стола" \
      "python3 -c \"
from PIL import Image
im=Image.open('$SHOT').convert('RGB'); w,h=im.size
r,g,b=im.getpixel((w//2, int(h*0.85)))
import sys; sys.exit(0 if abs(r-51)<20 and abs(g-102)<20 and abs(b-152)<20 else 1)\""
    check "верхняя панель меню видна (светлая полоса сверху)" \
      "python3 -c \"
from PIL import Image
im=Image.open('$SHOT').convert('RGB'); w,h=im.size
r,g,b=im.getpixel((w//2, 4))
import sys; sys.exit(0 if min(r,g,b)>190 else 1)\""
    echo "  снимок: $SHOT (смотри глазами: курсор, декорация, правая панель)"
  fi
fi

echo "== Итого: $PASS ок, $FAIL провалов"
[ $FAIL -eq 0 ]
