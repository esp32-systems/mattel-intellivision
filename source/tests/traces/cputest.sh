#!/bin/sh
# cputest.sh : cputest.asm in the Exec's place, in MAME and in ours, and the two compared.
T=$(cd "$(dirname "$0")" && pwd); R=$(cd $T/../../.. && pwd); W=$R/build/cputest; rm -rf $W
mkdir -p $W/mame $W/s/systems/roms/mattel-intellivision; cp -r $R/documents/reference/roms/mame/* $W/mame/; cp -L $R/../roms/mattel-intellivision/*.bin $W/s/systems/roms/mattel-intellivision/
python3 $T/asm1610.py $T/cputest.asm $W/exec.bin || exit 1
cp $W/exec.bin $W/mame/intv/exec.bin; cp $W/exec.bin $W/s/systems/roms/mattel-intellivision/exec.bin; head -c 8192 /dev/zero > $W/s/blank.int
(cd $W && timeout 100 mame intv -rompath $W/mame -video none -sound none -nothrottle -debug -debugger none -autoboot_script $T/trace.lua -skip_gameinfo -noplugins >/dev/null 2>&1) &
timeout 60 $R/build/intv -headless -noecs -novoice -storage $W/s -speed 0 -frames 200 -cart $W/s/blank.int -trace $W/ours.txt >/dev/null 2>&1
wait
python3 $T/cmpcpu.py $W/ours.txt $W/mtrace.txt > $W/cmp.txt; grep 'times after' $W/cmp.txt | sed 's/^[0-9]* times //;s/by 0[0-9A-F]0[0-9A-F]/by its undefined bits/' | sort | uniq -c; tail -2 $W/cmp.txt
