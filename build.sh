#!/usr/bin/env bash
set -euo pipefail
kit="$PWD/kit"
mb="$kit/build/cpp"
sr="$mb/guest-sysroot"
cpp="$sr/include/c++/$(gcc -dumpfullversion)"
mkdir -p build
flags=(-O2 -ffunction-sections -fdata-sections -ffp-contract=off -specs "$sr/lib/musl-gcc.specs"
  -fvisibility=hidden -mcmodel=large -fcf-protection=none -fno-stack-protector
  -mstack-protector-guard=global -fno-pic -fno-pie
  -I"$kit/extern/emulibc" -I"$kit/source/guest/include" -I"$kit/extern/jsmn"
  -Iupstream/src -Iff/include -Iupstream/third_party/libchdr/include
  -Iupstream/third_party/libchdr/deps/{lzma-26.02/include,miniz-3.1.2,zstd-1.5.7})
cxx=(-std=c++17 "${flags[@]}" -I"$cpp" -I"$cpp/x86_64-linux-musl")
python3 prepare.py
for f in upstream/src/{asic,audio,cdc,cov,hle,io,m68k,mcd,recomp,resample,state,vdp,wide,z80,z80cpu,zones}.c upstream/third_party/chd.c upstream/src/disc.c build/{wide_tab,intro,entry}.c guest.c movie.c; do
  gcc "${flags[@]}" -c "$f" -o "build/$(basename "$f").o"
done
for f in upstream/src/fm.cpp upstream/third_party/ymfm/ymfm_{opn,ssg,adpcm}.cpp; do
  g++ "${cxx[@]}" -c "$f" -o "build/$(basename "$f").o"
done
exports=$(nm -g --defined-only build/guest.c.o | awk '$2=="T"{print "-Wl,-u,"$3}')
g++ "${cxx[@]}" $exports build/*.o -static -no-pie -Wl,-u,__wbxsysinfo,-u,__wbx_kit_revision,-u,ecl_seal,--gc-sections,--eh-frame-hdr,-O2,--no-relax,-z,stack-size=8388608 \
  -T "$kit/source/guest/linkscript.T" -Wl,-u,pthread_once,-u,pthread_cond_wait \
  -Wl,-u,pthread_cond_broadcast,-u,pthread_key_create \
  "$mb/source/guest/"{cxxglue,emulibc}.c.o -Lff/lib -lavformat -lavcodec -lswresample -lavutil \
  -L"$sr/lib" -lstdc++ -lgcc -lgcc_eh -lc -o build/core.wbx
python3 package.py



