#!/bin/sh
# Builds dinput8.dll with LLVM (clang + lld-link + llvm-dlltool); no Windows SDK needed.
set -e
llvm-dlltool -m i386 -k -d kernel32.def -l kernel32.lib
clang --target=i686-pc-windows-msvc -O2 -fno-stack-protector -ffreestanding -fno-builtin -c re5fix.c -o re5fix.obj
lld-link /dll /entry:DllMain@12 /nodefaultlib /machine:x86 /safeseh:no re5fix.obj kernel32.lib \
  /out:dinput8.dll "/export:DirectInput8Create=_DirectInput8Create@20"
echo "built dinput8.dll"
