#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-only
# Scout tool: compile OpenTTD as RV32 objects at -Os to measure code size for the
# ESP32-P4, then make one trial link. Not a port build: zlib's headers are borrowed
# from the host, the socket API is the stub in scout/rv32-stubs, nothing is linked to
# them, unresolved symbols are ignored.
# Usage: taskset -c 9 scout/rv32-objects.sh <16|105|133> [extra defines]
#   16  = upstream-16.0 (needs host/b16 built first: it has the generated files)
#   105 = upstream-1.0.5, 133 = upstream-1.3.3 (need their host build first: objs/lang,
#         objs/release and the build log host/build<ver>.log)
# TAG=-name puts the result in host/rv32-<ver>-name. For 105: AI_DEF= leaves the AI out,
# an extra -DENABLE_NETWORK puts the network code in.
# One job, restartable. Result: host/rv32-<ver>/trial.elf, sizes on stdout.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
TC=$HOME/.espressif/tools/riscv32-esp-elf/esp-15.2.0_20251204/riscv32-esp-elf/bin
CXX=$TC/riscv32-esp-elf-g++
ver=$1; shift
OUT=$ROOT/host/rv32-$ver${TAG:-}
INC=$ROOT/host/rv32-inc
mkdir -p "$OUT/obj" "$INC"
for h in zlib.h zconf.h zlib_name_mangling.h; do [ -e "$INC/$h" ] || cp /usr/include/$h "$INC/"; done
COMMON="-march=rv32imafc_zicsr_zifencei -mabi=ilp32f -Os -ffunction-sections -fdata-sections -w
 -U__INT32_TYPE__ -D__INT32_TYPE__=int -U__UINT32_TYPE__ -D__UINT32_TYPE__=unsigned\ int
 -D_GNU_SOURCE -DNDEBUG -DUNIX -DWITH_ZLIB -isystem $INC -isystem $ROOT/scout/rv32-stubs $*"
if [ "$ver" = 16 ]; then
    SRC=$ROOT/upstream-16.0/src
    GEN=$ROOT/host/b16/generated
    FLAGS="$COMMON -std=gnu++20 -fno-strict-enums -fno-strict-overflow
 -DGLOBAL_DATA_DIR=\\\"/sd/openttd\\\" -DPERSONAL_DIR=\\\"openttd\\\" -DWITH_PERSONAL_DIR
 -I$SRC/3rdparty/squirrel/include -I$GEN -I$GEN/script/api -I$SRC/script/api -I$GEN/script
 -I$GEN/script/api/ai -I$SRC/script/api/ai -I$GEN/script/api/game -I$SRC/script/api/game
 -I$GEN/script/api/template -I$SRC/script/api/template"
    # The files of the host build, without tests, SDL, OpenGL and the host-only tools.
    python3 -I - "$ROOT/host/b16/compile_commands.json" > "$OUT/files.txt" <<'EOF'
import json, sys
seen = set()
for e in json.load(open(sys.argv[1])):
    f = e["file"]
    if "/tests/" in f or "/strgen/" in f or "/settingsgen/" in f or "catch2" in f:
        continue
    if "sdl2" in f or "/opengl" in f or "sse" in f.rsplit("/", 1)[1] or "/tools/" in f or "png" in f.rsplit("/", 1)[1]:
        continue
    if f not in seen:
        seen.add(f)
        print(f)
EOF
else
    # An old release with configure and make: 105 = 1.0.5, 133 = 1.3.3.
    case "$ver" in 105) UP=$ROOT/upstream-1.0.5;; 133) UP=$ROOT/upstream-1.3.3;; *) echo "unknown version $ver"; exit 1;; esac
    SRC=$UP/src
    FLAGS="$COMMON -std=gnu++98 -fpermissive -fno-strict-aliasing -fno-strict-overflow -fno-lifetime-dse
 -fno-delete-null-pointer-checks ${AI_DEF--DENABLE_AI} -DWITH_PERSONAL_DIR -DPERSONAL_DIR=\\\"openttd\\\" -DGLOBAL_DATA_DIR=\\\"/sd/openttd\\\"
 -include unistd.h -include string.h -include stdlib.h -include limits.h -include stddef.h
 -I$SRC -I$UP/objs/lang -I$UP/objs/release -I$UP/objs/setting -I$SRC/3rdparty/squirrel/include -I$SRC/script/api"
    sed -n 's/^\[SRC\] Compiling //p' "$ROOT/host/build$ver.log" | sort -u | while read -r f; do
        if [ -e "$SRC/$f" ]; then echo "$SRC/$f"; else echo "$UP/objs/release/$f"; fi
    done > "$OUT/files.txt"
fi
: > "$OUT/fail.log"
while read -r f; do
    o=$OUT/obj/$(echo "${f#$ROOT/}" | tr '/' '_').o
    [ -s "$o" ] && continue
    if ! eval "$CXX" $FLAGS -c "$f" -o "$o" 2> "$o.err"; then
        echo "$f" >> "$OUT/fail.log"
        rm -f "$o"
    else
        rm -f "$o.err"
    fi
done < "$OUT/files.txt"
echo "files: $(wc -l < "$OUT/files.txt"), failed: $(wc -l < "$OUT/fail.log")"
"$TC/riscv32-esp-elf-size" -t "$OUT"/obj/*.o | tail -1
"$CXX" -march=rv32imafc_zicsr_zifencei -mabi=ilp32f -nostartfiles \
    -Wl,--gc-sections,-e,main,--unresolved-symbols=ignore-all,-Map="$OUT/trial.map" \
    "$OUT"/obj/*.o -o "$OUT/trial.elf" 2> "$OUT/link.err"
"$TC/riscv32-esp-elf-size" -A "$OUT/trial.elf" | grep -E "^\.(text|rodata|data|sdata|bss|sbss|eh_frame|gcc_except_table|init_array|srodata|tdata|tbss)"
