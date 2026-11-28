#!/bin/sh
# Builds the browser playground's firmware: StepBro and Yummy Gummy from
# firmware/StepMother2, with the hardware replaced by src/sim.c (keys, knob,
# LEDs, MIDI out, host clock, audio). Output: site/stepmother.wasm.
#
# Needs clang/lld with the wasm32-wasi target and the WASI sysroot. On Ubuntu:
#   apt-get install clang lld wasi-libc libc++-18-dev-wasm32 libc++abi-18-dev-wasm32 libclang-rt-18-dev-wasm32
set -eu
cd "$(dirname "$0")"
F=../../firmware/StepMother2
B=build
mkdir -p $B
CFLAGS="--target=wasm32-wasi -O2 -fshort-enums -DMERGED_HOST_TEST -I$F/tests/support -I$F/src -I$F/voice/src -Wno-unused-parameter -Wno-unknown-attributes"
for s in src/sim.c $F/src/persist.c $F/src/profile.c $F/src/telemetry.c $F/tests/flash_backend.c \
         $F/src/merged.c $F/tests/yummy_under_test.c $F/voice/src/voice303.c $F/voice/src/seq303.c; do
  clang $CFLAGS -std=c11 -c "$s" -o "$B/$(basename "$s").o"
done
clang++ --target=wasm32-wasi -O2 -std=c++17 -fshort-enums -fno-exceptions -fno-rtti -Wno-unknown-attributes -I$F/src \
  -c $F/tests/bro_under_test.cpp -o $B/bro.o
clang++ --target=wasm32-wasi -O2 -mexec-model=reactor -Wl,--strip-all -fno-exceptions $B/*.o -o site/stepmother.wasm
ls -l site/stepmother.wasm
