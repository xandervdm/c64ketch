#!/bin/sh
#   ./build.sh              build the runtime, the samples and the disks build/ketch.d64, orders.d64, games.d64, menu.d64, dbu.d64, shop.d64, trader.d64, letters.d64, cargo.d64, cove.d64, big.d64
#   ./build.sh run          ... then start the customer program in VICE
#   ./build.sh run hello    ... or shop, trader, letters and cargo (games), dbu, hello, guess, catch, bounce, look, menu, orders, bench, big, cove (a speed test)
#   ./build.sh run ~/my.prg a.dbf     ... or a program of your own, with its tables
#   ./build.sh run customer print     ... what is printed goes to build/printer.txt when VICE ends
#   ./build.sh files shop            copy the .CSV and .TXT files of build/shop.d64 to build/files/shop
#   ./build.sh files shop my.csv     ... or put my.csv on that disk
#   ./build.sh test         test the compiler, the runtime and whole programs
#   ./build.sh release      pack build/c64ketch-VERSION.zip, for people without Oscar64
HERE=$PWD
cd "$(dirname "$0")"
OSCAR64=${OSCAR64:-oscar64}
[ -x ../tools/oscar64/bin/oscar64 ] && OSCAR64=$PWD/../tools/oscar64/bin/oscar64
export OSCAR64
if [ "$1" = "test" ]; then
    python3 tests/run.py && python3 tests/random_numbers.py && python3 tests/session.py && \
        python3 tests/indexes.py && python3 tests/files.py && python3 tests/areas.py && python3 tests/expressions.py && python3 tests/manual.py
    exit
fi
if [ "$1" = "files" ]; then
    shift
    FILES=$PWD/tools/files.py               # (the files are named from the folder of the user)
    cd "$HERE" && exec python3 "$FILES" "$@"
fi
if [ "$1" = "release" ]; then
    exec python3 tools/release.py
fi
mkdir -p build
"$OSCAR64" -n -O2 -Oo -tf=prg -i=lib -i=runtime -o=build/ketch-rt.prg runtime/ketch.cpp || exit 1
python3 tools/pack.py build ketch-rt || exit 1
python3 tools/font.py build/ketch-font.bin || exit 1
python3 tools/checkcalls.py || exit 1
PARTS="ketch.open=build/ketchopen.prg ketch.index=build/ketchindex.prg ketch.save=build/ketchsave.prg ketch.big=build/ketchbig.prg ketch.merge=build/ketchmerge.prg ketch.print=build/ketchprint.prg ketch.files=build/ketchfiles.prg ketch.copy=build/ketchcopy.prg"
GAME=ketch.game=build/ketchgame.prg       # only for programs with sprites, lines and the like
for p in samples/customer samples/look samples/guess samples/catch samples/bounce samples/hello samples/orders samples/big samples/menu samples/dbu/dbu samples/shop/shop samples/shop/people samples/shop/goods samples/shop/invoice samples/shop/money samples/shop/pcfiles samples/trader/trader samples/letters/letters bench/bench; do
    python3 compiler/ketch.py $p.prg || exit 1
done
python3 tools/shorten.py samples/big.dbf build/big.dbf 1500
KP=customer.kl=build/customer.kl
for p in newone find change showorders stillopen browse neworder invoice payment overdue printdue printto total months house; do KP="$KP $p.kp=build/$p.kp"; done
python3 tools/disk.py build/ketch.d64 customer=build/customer.c64.prg customer.dbf=samples/customer.dbf \
    orders.dbf=samples/orders.dbf $KP $PARTS \
    bench=build/bench.c64.prg "bench basic=bench/bench.bas" || exit 1
python3 tools/shorten.py samples/customer.dbf build/cust20.dbf 20
python3 tools/disk.py build/orders.d64 orders=build/orders.c64.prg orders.dbf=samples/orders.dbf \
    customer.dbf=build/cust20.dbf look=build/look.c64.prg look.kl=build/look.kl look-ac.kp=build/look-ac.kp look-db.kp=build/look-db.kp look-ev.kp=build/look-ev.kp look-sc.kp=build/look-sc.kp look-tr.kp=build/look-tr.kp $PARTS || exit 1
python3 tools/disk.py build/games.d64 guess=build/guess.c64.prg guess.kl=build/guess.kl guess-to.kp=build/guess-to.kp hello=build/hello.c64.prg catch=build/catch.c64.prg bounce=build/bounce.c64.prg $PARTS $GAME || exit 1
# (without the parts for printing and copying: the index needs the room)
BIGPARTS=${PARTS%% ketch.print*}
python3 tools/disk.py build/big.d64 big=build/big.c64.prg big.dbf=build/big.dbf $BIGPARTS || exit 1
DBU="dbu.kr=build/dbu.kr dbu.kl=build/dbu.kl"
for p in dbu-ac dbu-db dbu-ev dbu-sc dbu-tr dbbrowse dbfields dbfiles dbfind dbindex dbmenu dbmore dbonly dbprint dbrecord dbtotal dbvalue fdgood fdput fdsave getline newname part pick; do DBU="$DBU $p.kp=build/$p.kp"; done
python3 tools/disk.py build/menu.d64 menu=build/menu.c64.prg menu.kr=build/menu.kr guess.kr=build/guess.kr guess.kl=build/guess.kl guess-to.kp=build/guess-to.kp look.kr=build/look.kr look.kl=build/look.kl \
    look-ac.kp=build/look-ac.kp look-db.kp=build/look-db.kp look-ev.kp=build/look-ev.kp look-sc.kp=build/look-sc.kp look-tr.kp=build/look-tr.kp $DBU customer.dbf=build/cust20.dbf orders.dbf=samples/orders.dbf $PARTS || exit 1
python3 tools/disk.py build/dbu.d64 dbu=build/dbu.c64.prg $DBU customer.dbf=samples/customer.dbf orders.dbf=samples/orders.dbf \
    stock.dbf=samples/tutorial/stock.dbf $PARTS || exit 1
# The game with the ship. A voyage that was kept, and the best players, stay on the disk
TRADER=""
for p in trader.kl title.kp harbour.kp theend.kp shipdata.kp help.kp best.kp restore.kp voyage.kp yard.kp bank.kp keepit.kp trouble.kp; do TRADER="$TRADER $p=build/$p"; done
python3 tools/disk.py -keep build/trader.d64 trader=build/trader.c64.prg $TRADER $PARTS $GAME || exit 1
# Falling letters, with DBU for your own words: those stay on the disk
LETTERS=""
for p in letters.kr letters.kl letdata.kp letintro.kp letfield.kp letround.kp letend.kp lethelp.kp rounds.kp letwords.kp letters-sn.kp; do LETTERS="$LETTERS $p=build/$p"; done
[ -f build/letters.d64 ] || LETTERS="$LETTERS words.dbf=samples/letters/words.dbf"
python3 tools/disk.py -keep build/letters.d64 letters=build/letters.c64.prg $LETTERS $DBU $PARTS $GAME || exit 1
# The shop: what was entered on its disk stays there. (No room for DBU)
SHOP=""
for p in people.kr people.kl person.kp people-db.kp goods.kr goods.kl article.kp goods-db.kp inout.kp goodslist.kp shop.kr shop.kl makeall.kp askdate.kp settings.kp newdata.kp emptyall.kp invoice.kr invoice.kl invoice-db.kp doclist.kp docwork.kp docload.kp doclines.kp docadd.kp dochead.kp docsave.kp docprint.kp pickcust.kp pickart.kp money.kr money.kl money-db.kp payin.kp payone.kp paylist.kp owing.kp tobuy.kp totals.kp pcfiles.kr pcfiles.kl pcmenu.kp writefile.kp readfile.kp checkin.kp leaveout.kp takein.kp amount.kp pcfiles-sn.kp; do SHOP="$SHOP $p=build/$p"; done
python3 tools/disk.py -keep build/shop.d64 shop=build/shop.c64.prg $SHOP excust.dbf=samples/shop/excust.dbf exart.dbf=samples/shop/exart.dbf exinv.dbf=samples/shop/exinv.dbf exline.dbf=samples/shop/exline.dbf expay.dbf=samples/shop/expay.dbf $PARTS ketch.text=build/ketchtext.prg || exit 1
# Cargo Cove, and the speed test that came before it (build/cove.d64). -d puts all their files on the disk
python3 compiler/ketch.py samples/cargo/cargo.prg -d || exit 1
python3 compiler/ketch.py bench/cove.prg -d || exit 1
if [ "$1" = "run" ]; then
    P=${2:-customer}
    # (a program of your own: compile it, and start that)
    case "$P" in
        */*|*.prg|*.PRG) shift 2; exec python3 compiler/ketch.py "$P" -r "$@";;
        customer|bench|big|orders|look|menu|dbu|shop|trader|letters|cove|cargo|guess|hello|catch|bounce) ;;
        *) echo "there is no sample $P. For a program of your own give its file: ./build.sh run folder/$P.prg"; exit 1;;
    esac
    DISK=ketch
    [ "$P" = "big" ] && DISK=big
    [ "$P" = "orders" ] || [ "$P" = "look" ] && DISK=orders
    [ "$P" = "menu" ] || [ "$P" = "dbu" ] || [ "$P" = "shop" ] || [ "$P" = "trader" ] || [ "$P" = "letters" ] || [ "$P" = "cove" ] || [ "$P" = "cargo" ] && DISK=$P
    [ "$P" = "guess" ] || [ "$P" = "hello" ] || [ "$P" = "catch" ] || [ "$P" = "bounce" ] && DISK=games
    X64SC=x64sc
    for d in /Applications/vice-*/bin; do [ -x "$d/x64sc" ] && X64SC="$d/x64sc"; done
    # (-joydev2 0: else VICE can use keys such as the space bar as a joystick)
    set -- "$3"
    # (the whole path: VICE can start in another folder)
    if [ "$1" = "print" ]; then
        set -- -busdevice4 -devicebackend4 1 -pr4drv ascii -pr4output text -pr4txtdev 0 -prtxtdev1 "$PWD/build/printer.txt"
    else
        set --
    fi
    # (+ and - of the numeric keypad: see tools/vicekeys.py)
    [ -n "$(python3 tools/vicekeys.py "$X64SC")" ] && set -- "$@" -keymap 2 -symkeymap "$PWD/build/vice.vkm"
    "$X64SC" +saveres "$@" -joydev2 0 -autostart "$PWD/build/$DISK.d64:$P" >/dev/null 2>&1 &
fi
