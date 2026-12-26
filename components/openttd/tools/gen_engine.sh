#!/bin/bash
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-only
#
# Makes the files that OpenTTD's own build makes before it compiles the game:
#   <out>/table/strings.h   the string numbers, from src/lang/english.txt
#   <out>/lang/english.lng  the English texts, for the card
#   <out>/rev.cpp           the version
#   <out>/endian_target.h   little endian
# strgen is OpenTTD's own tool, built here with the compiler of this machine.
# Usage: gen_engine.sh <OpenTTD> <out>
set -eu
UP=$1
OUT=$2
mkdir -p "$OUT/table" "$OUT/lang" "$OUT/strgen"
printf '#ifndef ENDIAN_H\n#define ENDIAN_H\n#define TTD_ENDIAN TTD_LITTLE_ENDIAN\n#endif\n' > "$OUT/endian_target.h.new"
cmp -s "$OUT/endian_target.h.new" "$OUT/endian_target.h" || cp "$OUT/endian_target.h.new" "$OUT/endian_target.h"
cp "$OUT/endian_target.h" "$OUT/strgen/endian_host.h"
if [ ! -x "$OUT/strgen/strgen" ] || [ "$UP/src/strgen/strgen.cpp" -nt "$OUT/strgen/strgen" ]; then
    ${HOST_CXX:-g++} -std=gnu++98 -fpermissive -w -O1 -fno-strict-aliasing -DSTRGEN \
        -include unistd.h -include string.h -include stdlib.h -include limits.h -include stddef.h \
        -I "$OUT/strgen" "$UP/src/strgen/strgen.cpp" "$UP/src/string.cpp" "$UP/src/core/alloc_func.cpp" \
        -o "$OUT/strgen/strgen"
fi
if [ ! -s "$OUT/table/strings.h" ] || [ "$UP/src/lang/english.txt" -nt "$OUT/table/strings.h" ]; then
    "$OUT/strgen/strgen" -s "$UP/src/lang" -d "$OUT/table"
    "$OUT/strgen/strgen" -s "$UP/src/lang" -d "$OUT/lang" "$UP/src/lang/english.txt"
fi
sed 's/!!MODIFIED!!/0/' "$UP/src/rev.cpp.in" > "$OUT/rev.cpp.new"
cmp -s "$OUT/rev.cpp.new" "$OUT/rev.cpp" || cp "$OUT/rev.cpp.new" "$OUT/rev.cpp"
