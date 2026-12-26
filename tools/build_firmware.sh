#!/usr/bin/env bash
# NEXUSWAVE-HMI-LOCAL - builds one board variant inside the ESP-IDF container: the application image (for an update) and the complete image (written at 0x0 by cable).
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
#
#   bash tools/build_firmware.sh jc1060-rev3-newpanel variants/rev3     or     bash tools/build_firmware.sh jc1060-rev1-newpanel
set -euo pipefail
name="$1"
shift
defaults="sdkconfig.defaults"
for file in "$@"; do defaults="$defaults;$file"; done
build="build/$name"
mkdir -p "$build" out
idf.py -B "$build" -D SDKCONFIG="$build/sdkconfig" -D "SDKCONFIG_DEFAULTS=$defaults" build
version="$(python -c 'import json; print(json.load(open("nexuswave.project.json", encoding="utf-8"))["version"])')"
grep -aqF "$version" "$build/nexuswave_hmi.bin" || { echo "the image does not carry the version $version" >&2; exit 1; }
out="$PWD/out/nexuswave-hmi-local-$version-$name"
(cd "$build" && python -m esptool --chip esp32p4 merge_bin -o "$out-complete.bin" @flash_args)
cp "$build/nexuswave_hmi.bin" "$out.bin"
(cd out && sha256sum ./*.bin > SHA256SUMS)
cp "$build/nexuswave_hmi.elf" "out/$name.elf"
cp "$build/sdkconfig" "out/$name.sdkconfig"
# no task may come close to its stack: a screen whose main task overflows restarts over and over, and no host test sees it
python tools/check_task_stacks.py riscv32-esp-elf-objdump "$build/nexuswave_hmi.elf" "$build/sdkconfig"
echo "FIRMWARE=BUILT $name"
