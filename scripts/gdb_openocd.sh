#!/bin/sh
set -e
PROJECT_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ELF="$PROJECT_ROOT/build/stm32h725.elf"

if [ ! -f "$ELF" ]; then
  echo "ELF introuvable — compilation en cours..."
  make -C "$PROJECT_ROOT"
fi

echo "Connecter GDB à OpenOCD (assurez-vous qu'OpenOCD écoute sur :3333)..."
arm-none-eabi-gdb "$ELF" -ex "target remote :3333" -ex "monitor reset halt" -ex "load" -ex "monitor reset init"
