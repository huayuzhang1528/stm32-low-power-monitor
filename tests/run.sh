#!/bin/sh
# Builds and runs the tests with the computer's own compiler.
set -e
cd "$(dirname "$0")/.."
out=build/tests
mkdir -p "$out"
flags="-std=gnu11 -Wall -Itests/fake -Itests -ICore/Inc"

"${HOST_CC:-gcc}" $flags tests/test_reading.c Core/Src/reading.c -o "$out/reading"
"$out/reading"
echo "reading: passed"

for mode in ACTIVE SLEEP STOP STOP_SLOW_CLOCK STOP_DISPLAY_OFF; do
  "${HOST_CC:-gcc}" $flags -DPOWER_MODE=POWER_MODE_$mode tests/test_app.c \
    Core/Src/app.c Core/Src/reading.c Core/Src/sht3x.c Core/Src/ssd1306.c \
    Core/Src/fonts.c -o "$out/app_$mode"
  "$out/app_$mode"
  "$out/app_$mode" sensor-fails
  echo "app, $mode: passed"
done
