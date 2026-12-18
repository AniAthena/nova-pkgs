#!/usr/bin/env bash
set -u
cd out
# AppContainers reach only what grants ALL APPLICATION PACKAGES or their SID.
MSYS_NO_PATHCONV=1 icacls "$(cygpath -w "$PWD")" /grant '*S-1-15-2-1:(OI)(CI)F' /T > /dev/null
echo "== headers"
./launch.exe info *.exe
for exe in g-dyn g-fixed g-fixed-reloc g-strip t32-strip t32-dyn t32-dyn2 t64-strip t64-dyn; do
  for mode in plain container reloc; do
    echo "== $exe $mode"
    ./launch.exe "$mode" "$(cygpath -w "$PWD/$exe.exe")" 2>&1
  done
done
for exe in fp-fixed fp-dyn; do
  [ -f $exe.exe ] || continue
  for mode in plain container reloc; do
    echo "== $exe $mode"
    ./launch.exe "$mode" "$(cygpath -w "$PWD/$exe.exe")" 2>&1 | tail -40
    echo "== $exe $mode measure"
    ./launch.exe "$mode" "$(cygpath -w "$PWD/$exe.exe")" measure 2>&1 | grep -v '^measured:   ' | tail -20
  done
done
./launch.exe cleanup
