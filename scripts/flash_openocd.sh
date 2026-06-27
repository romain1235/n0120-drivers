#!/bin/sh
set -e
PROJECT_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ELF="$PROJECT_ROOT/build/stm32h725.elf"

if [ ! -f "$ELF" ]; then
  echo "ELF introuvable — compilation en cours..."
  make -C "$PROJECT_ROOT"
fi

echo "Flashing $ELF using OpenOCD..."
openocd -f "$PROJECT_ROOT/scripts/openocd.cfg" \
  -c "init" \
  -c "reset halt" \
  -c "program $ELF verify reset exit"
