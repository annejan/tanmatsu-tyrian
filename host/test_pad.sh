#!/bin/sh
# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# A gamepad through the badge's own USB code into the game's menu, on the PC:
#   host/test_pad.sh <tyhost_usb> <data folder> <scratch folder>
# In each case the pad presses its bottom button in the title. The game then
# draws another picture, and only then is there a "shot". Half a minute.
prog=$1 data=$2 out=$3
failed=0
mkdir -p "$out"
press='14000 pad 1\n14200 pad 0\n16000 pad 1\n16200 pad 0\n18000 pad 1\n18200 pad 0\n20000 shot\n20100 end\n'

run() {  # name, devices
    printf "$2$press" > "$out/$1.txt"
    rm -rf "${out:?}/$1"
    "$prog" "$data" "$out/$1" 30 "$out/$1.txt" -- --no-xmas > "$out/$1.log" 2>&1 &
}
check() {  # name, yes or no: does the pad work
    got=no
    [ -f "$out/$1/shot000.ppm" ] && got=yes
    if [ $got = "$2" ]; then echo "ok      $1: pad works: $got"; else echo "FAILED  $1: pad works: $got"; failed=1; fi
}

run none ''
run stadia_first '1000 plug stadia\n'
run stadia_later '8000 plug stadia\n'
run stadia_again '4000 plug stadia\n6000 unplug stadia\n10000 plug stadia\n'
run ds4_later '8000 plug ds4\n'
run xbox_hid_later '8000 plug xbox\n'
run xinput_later '8000 plug xinput\n'
run mouse_then_pad '4000 plug mouse\n8000 unplug mouse\n10000 plug stadia\n'
run mouse_stays '4000 plug mouse\n5000 plug stadia\n'
run mouse_leaves '4000 plug mouse\n5000 plug stadia\n12000 unplug mouse\n'
wait
check none no
for name in stadia_first stadia_later stadia_again ds4_later xbox_hid_later mouse_then_pad mouse_stays mouse_leaves; do
    check $name yes
done
check xinput_later no  # the kit's driver knows only the HID class
exit $failed
