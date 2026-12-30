#!/usr/bin/env bash
# Builds Onryo.elf. SDK v0.50 stops at firmware 14.22, so crt1.o comes from
# SDK source ca939c8, which supports 14.42.
set -e
cd "$(dirname "$0")"
SDK=${PS5_PAYLOAD_SDK:?set this to the ps5-payload-sdk folder}
CRT=${PS5_CRT:-$SDK/target/lib}
LLVM=${LLVM:?set this to the bin folder of LLVM}
python font.py
"$LLVM/clang.exe" -target x86_64-unknown-freebsd -ffreestanding -fpie -fno-plt -fno-stack-protector \
  -fno-jump-tables -fno-vectorize -fno-slp-vectorize -fno-asynchronous-unwind-tables -fcf-protection=none \
  -Oz -march=znver2 -fomit-frame-pointer -Wall -Wextra -Werror -c hook.c -o hook.o
"$LLVM/llvm-objdump.exe" -h hook.o | awk '/ \.text|rodata|far|table/{print $2, $3}' # hex; the limits are in hook.ld
"$LLVM/ld.lld.exe" -m elf_x86_64 -static -T hook.ld hook.o -o hook.elf
"$LLVM/llvm-objcopy.exe" -O binary --only-section=.text hook.elf hook.bin
"$LLVM/llvm-objcopy.exe" -O binary --only-section=.far hook.elf far.bin
"$LLVM/llvm-objcopy.exe" -O binary --only-section=.rodata hook.elf const.bin
"$LLVM/llvm-objcopy.exe" -O binary --only-section=.table hook.elf table.bin
python -I -c "
for name in 'hook', 'far', 'const', 'table':
    data = ','.join(map(str, open(name + '.bin', 'rb').read()))
    print('static const unsigned char %s_blob[] = {%s};' % (name, data))" > hook_blob.h
"$LLVM/clang.exe" -target x86_64-sie-ps5 -fvisibility-nodllstorageclass=default \
  -isysroot "$SDK" -isystem "$SDK/target/include" \
  -fno-stack-protector -fno-plt -femulated-tls -O2 -Wall -Wextra -Werror -c main.c -o main.o
"$LLVM/ld.lld.exe" -m elf_x86_64 -pie -T "$SDK/ldscripts/elf_x86_64.x" --eh-frame-hdr \
  -z max-page-size=0x4000 --hash-style=gnu -L "$CRT" -L "$SDK/target/lib" \
  -l:crt1.o -l:crti.o -l:crtbegin.o main.o -lc -lkernel_web -lSceLibcInternal -lSceNet \
  -l:crtend.o -l:crtn.o -o Onryo.elf
rm main.o hook_blob.h font.h
