#!/bin/sh
#   ./build.sh              build the runtime, the samples and the disks build/ketch.d64, build/big.d64
#   ./build.sh run          ... then start the customer program in VICE
#   ./build.sh run hello    ... or hello, bench, big
#   ./build.sh test         test the compiler, the runtime and whole programs
cd "$(dirname "$0")"
OSCAR64=${OSCAR64:-oscar64}
[ -x ../tools/oscar64/bin/oscar64 ] && OSCAR64=$PWD/../tools/oscar64/bin/oscar64
export OSCAR64
if [ "$1" = "test" ]; then
    python3 tests/run.py && python3 tests/random_numbers.py && python3 tests/session.py && \
        python3 tests/indexes.py && python3 tests/files.py
    exit
fi
mkdir -p build
"$OSCAR64" -n -O2 -tf=prg -i=lib -i=runtime -o=build/ketch-rt.prg runtime/ketch.cpp || exit 1
python3 tools/pack.py build ketch-rt || exit 1
python3 tools/font.py build/ketch-font.bin || exit 1
python3 tools/checkcalls.py || exit 1
PARTS="ketch.open=build/ketchopen.prg ketch.save=build/ketchsave.prg ketch.big=build/ketchbig.prg"
for p in samples/customer samples/hello samples/big bench/bench; do
    python3 compiler/ketch.py $p.prg || exit 1
done
python3 tools/shorten.py samples/big.dbf build/big.dbf 1500
python3 tools/disk.py build/ketch.d64 customer=build/customer.c64.prg customer.dbf=samples/customer.dbf \
    newone.kp=build/newone.kp find.kp=build/find.kp browse.kp=build/browse.kp total.kp=build/total.kp $PARTS \
    hello=build/hello.c64.prg bench=build/bench.c64.prg "bench basic=bench/bench.bas" || exit 1
python3 tools/disk.py build/big.d64 big=build/big.c64.prg big.dbf=build/big.dbf $PARTS || exit 1
if [ "$1" = "run" ]; then
    P=${2:-customer}
    DISK=ketch
    [ "$P" = "big" ] && DISK=big
    X64SC=x64sc
    for d in /Applications/vice-*/bin; do [ -x "$d/x64sc" ] && X64SC="$d/x64sc"; done
    # (-joydev2 0: else VICE can use keys such as the space bar as a joystick)
    "$X64SC" +saveres -joydev2 0 -autostart "$PWD/build/$DISK.d64:$P" >/dev/null 2>&1 &
fi
