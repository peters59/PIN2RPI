#!/bin/sh
# Tests on the PC, needs only gcc:  sh tests/run.sh [source directory]
cd "$(dirname "$0")" || exit 1
SRC=${1:-../stm32f4_src}
OUT=${OUT:-./test_firmware.exe}
${CC:-gcc} -std=gnu11 -O1 -g -Wall -Wextra -Wno-old-style-declaration $CFLAGS -Ifake -I"$SRC/src" -I"$SRC/lib" \
	-Dmain=firmware_main -c "$SRC/src/main.c" -o main_fw.o &&
${CC:-gcc} -std=gnu11 -O1 -g -Wall -Wextra $CFLAGS -Ifake -I"$SRC/src" -I"$SRC/lib" \
	test_firmware.c main_fw.o "$SRC/src/common.c" "$SRC/src/lamps.c" "$SRC/src/lisy.c" "$SRC/src/solenoid.c" \
	"$SRC/src/sound.c" "$SRC/src/switches.c" -o "$OUT" && "$OUT"
R=$?
rm -f main_fw.o "$OUT"
exit $R
