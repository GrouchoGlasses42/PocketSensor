#!/usr/bin/env bash
# Build rom/pocketsensor.gba with devkitARM (Docker).
# The ROM is padded to exactly 128 KiB: edgba_bridge launches it from the
# EverDrive microSD with rom_size = 0x20000.
set -euo pipefail

DIR="$(cd "$(dirname "$0")/.." && pwd)"
IMAGE="${DEVKITARM_IMAGE:-devkitpro/devkitarm:20260610}"

docker run --rm -v "$DIR":/work -w /work "$IMAGE" bash -c '
set -e
export PATH=/opt/devkitpro/devkitARM/bin:/opt/devkitpro/tools/bin:$PATH
mkdir -p build
arm-none-eabi-gcc -mthumb -mthumb-interwork -mcpu=arm7tdmi -O2 -Wall \
    -specs=gba.specs -I/opt/devkitpro/libgba/include \
    src/rom/main.c -L/opt/devkitpro/libgba/lib -lgba -o build/pocketsensor.elf
arm-none-eabi-objcopy -O binary build/pocketsensor.elf build/pocketsensor.gba
gbafix -tPOCKETSENSOR -cXEDT -mED -r1 build/pocketsensor.gba
size=$(stat -c %s build/pocketsensor.gba)
if [ "$size" -gt 131072 ]; then echo "ROM too large: $size" >&2; exit 1; fi
truncate -s 131072 build/pocketsensor.gba
'
cp "$DIR/build/pocketsensor.gba" "$DIR/rom/pocketsensor.gba"
echo "built $DIR/rom/pocketsensor.gba"
