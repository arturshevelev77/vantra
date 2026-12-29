#!/usr/bin/env bash
# Запуск образа Vantra/Haiku в QEMU с прошивкой UEFI (OVMF).
#
# Использование:
#   scripts/run-qemu.sh [путь-к-образу]
#
# Переменные окружения:
#   VANTRA_QEMU_MEM=2G         объём RAM
#   VANTRA_QEMU_CPUS=2         число vCPU
#   VANTRA_QEMU_DISPLAY=gtk    gtk, sdl, none (для headless-проверки)
#   VANTRA_QEMU_TIMEOUT=0      таймаут в секундах (0 — без таймаута)
#   VANTRA_QEMU_VM_DIR=...     каталог для логов и OVMF_VARS
#   VANTRA_QEMU_EXTRA=...      дополнительные аргументы qemu-system-x86_64
#   OVMF_CODE=...              путь к OVMF_CODE.4m.fd
#   OVMF_VARS=...              путь к OVMF_VARS.4m.fd

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="${1:-${VANTRA_QEMU_IMAGE:-$ROOT/build/vantra.iso}}"
VM_DIR="${VANTRA_QEMU_VM_DIR:-$ROOT/build/qemu}"
MEM="${VANTRA_QEMU_MEM:-2G}"
CPUS="${VANTRA_QEMU_CPUS:-2}"
DISPLAY_MODE="${VANTRA_QEMU_DISPLAY:-gtk}"
TIMEOUT="${VANTRA_QEMU_TIMEOUT:-0}"

if ! command -v qemu-system-x86_64 >/dev/null 2>&1; then
	echo "run-qemu.sh: не найден qemu-system-x86_64" >&2
	exit 1
fi

if [ ! -f "$IMAGE" ]; then
	echo "run-qemu.sh: образ не найден: $IMAGE" >&2
	echo "Укажите путь к образу: scripts/run-qemu.sh /путь/к/образу.iso" >&2
	exit 1
fi

find_ovmf() {
	local candidate
	for candidate in "$@"; do
		if [ -f "$candidate" ]; then
			printf '%s\n' "$candidate"
			return 0
		fi
	done
	return 1
}

OVMF_CODE="${OVMF_CODE:-}"
if [ -z "$OVMF_CODE" ]; then
	OVMF_CODE="$(find_ovmf \
		/usr/share/edk2/x64/OVMF_CODE.4m.fd \
		/usr/share/edk2/OVMF_CODE_4M.fd \
		/usr/share/ovmf/x64/OVMF_CODE.fd \
		/usr/share/OVMF/OVMF_CODE.fd)" || {
		echo "run-qemu.sh: не найден OVMF_CODE (установите edk2-ovmf)" >&2
		exit 1
	}
fi

OVMF_VARS="${OVMF_VARS:-}"
if [ -z "$OVMF_VARS" ]; then
	OVMF_VARS="$(find_ovmf \
		/usr/share/edk2/x64/OVMF_VARS.4m.fd \
		/usr/share/edk2/OVMF_VARS_4M.fd \
		/usr/share/ovmf/x64/OVMF_VARS.fd \
		/usr/share/OVMF/OVMF_VARS.fd)" || {
		echo "run-qemu.sh: не найден OVMF_VARS (установите edk2-ovmf)" >&2
		exit 1
	}
fi

mkdir -p "$VM_DIR"
VARS="$VM_DIR/OVMF_VARS.fd"
# OVMF меняет vars при загрузке, поэтому работаем с копией, а не с системной.
if [ ! -f "$VARS" ] || [ "$OVMF_VARS" -nt "$VARS" ]; then
	cp "$OVMF_VARS" "$VARS"
fi

SERIAL_LOG="$VM_DIR/serial.log"
QEMU_LOG="$VM_DIR/qemu.log"
: > "$SERIAL_LOG"

if [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
	ACCEL="kvm"
	CPU="host"
else
	ACCEL="tcg"
	CPU="max"
fi

QEMU_ARGS=(
	-machine q35
	-accel "$ACCEL"
	-cpu "$CPU"
	-m "$MEM"
	-smp "$CPUS"
	-vga std
	-no-reboot
	-drive "if=pflash,format=raw,readonly=on,file=$OVMF_CODE"
	-drive "if=pflash,format=raw,file=$VARS"
	-serial "file:$SERIAL_LOG"
	-display "$DISPLAY_MODE"
)

case "$IMAGE" in
	*.iso)
		QEMU_ARGS+=(-cdrom "$IMAGE")
		;;
	*)
		QEMU_ARGS+=(-drive "file=$IMAGE,format=raw,if=virtio")
		;;
esac

# shellcheck disable=SC2206
if [ -n "${VANTRA_QEMU_EXTRA:-}" ]; then
	QEMU_ARGS+=(${VANTRA_QEMU_EXTRA})
fi

{
	echo "image=$IMAGE"
	echo "vars=$VARS"
	echo "serial=$SERIAL_LOG"
	echo "qemu=qemu-system-x86_64 ${QEMU_ARGS[*]}"
} | tee "$QEMU_LOG"

if [ "$TIMEOUT" != "0" ]; then
	exec timeout --foreground "${TIMEOUT}s" qemu-system-x86_64 "${QEMU_ARGS[@]}"
fi

exec qemu-system-x86_64 "${QEMU_ARGS[@]}"
