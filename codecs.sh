#!/usr/bin/env bash
set -euo pipefail
root=$PWD
sr=$root/kit/build/cpp/guest-sysroot
curl -fsSL https://ffmpeg.org/releases/ffmpeg-7.1.2.tar.xz | tar xJ
cd ffmpeg-7.1.2
./configure --prefix="$root/ff" --enable-cross-compile --arch=x86_64 --target-os=linux --disable-all --disable-autodetect --disable-asm --disable-pic --disable-network --disable-pthreads --disable-w32threads --disable-os2threads --disable-debug --enable-swresample --enable-avutil --enable-avcodec --enable-avformat --enable-decoder=vp9,opus --enable-demuxer=matroska --enable-parser=vp9,opus --enable-protocol=file --disable-runtime-cpudetect --extra-cflags="-specs=$sr/lib/musl-gcc.specs -fno-pic -fno-pie -mcmodel=large -ffunction-sections -fdata-sections -fno-stack-protector" --extra-ldflags="-specs=$sr/lib/musl-gcc.specs -no-pie -static" || { tail -40 ffbuild/config.log; exit 1; }
mkdir -p "$root/ff"
cp COPYING.LGPLv2.1 "$root/ff/LICENSE.txt"
for codec in VP9 OPUS; do
  grep -q "^#define CONFIG_${codec}_DECODER 1" config_components.h
done
make -j4 install >make.log



