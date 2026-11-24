#!/bin/sh
# Build the BestSpeech provider for Bread OS readers.
#
#   sh build.sh OPENBST_SRC [OUT]
#
# OPENBST_SRC is a tree of mudb0y/openbst (the recipe pins the commit).
# OUT defaults to ./dist and receives:
#   provider        static Cortex-A5 hard-float ARM executable, for the reader
#   provider-host   the same program for this machine, used by the tests
#
# Needs Debian gcc and arm-linux-gnueabihf-gcc 14.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "${1:?usage: sh build.sh OPENBST_SRC [OUT]}" && pwd)
mkdir -p "${2:-$here/dist}"
out=$(cd "${2:-$here/dist}" && pwd)

map="-ffile-prefix-map=$src=openbst -ffile-prefix-map=$here=tts-bestspeech"
flags="-std=gnu11 -O2 -fwrapv -fno-strict-aliasing -static -Wall -Wextra $map"
set -- "$src"/src/*.c "$src"/src/data/*.c
gcc $flags -I"$src/include" -I"$here" "$here/provider.c" "$@" -o "$out/provider-host"
arm-linux-gnueabihf-gcc $flags -mcpu=cortex-a5 -mfpu=vfpv3-d16 -mfloat-abi=hard \
    -Wl,--build-id=none -I"$src/include" -I"$here" "$here/provider.c" "$@" -o "$out/provider"
