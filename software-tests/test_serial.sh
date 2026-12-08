#!/bin/bash
# Automatic test of linux-app/serial.c against the fake ESP32. No hardware needed. Owner: Person B
# Run from the repo folder:  bash software-tests/test_serial.sh
HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="$(mktemp -d)"
FAIL=0
FAKE1="" ; FAKE2="" ; TEST_PID=""

cleanup() {
    for p in $FAKE1 $FAKE2 $TEST_PID; do kill "$p" 2>/dev/null; done
    exec 3>&- 4>&- 2>/dev/null
    rm -rf "$WORK"
}
trap cleanup EXIT

gcc -Wall -o "$WORK/fake_esp32" "$HERE/fake_esp32.c" || exit 1
gcc -Wall -Wextra -I"$HERE/../linux-app" -o "$WORK/serial_test" \
    "$HERE/serial_test.c" "$HERE/../linux-app/serial.c" || exit 1

# wait_for FILE TEXT [seconds]: wait until TEXT appears in FILE
wait_for() {
    for _ in $(seq $(( ${3:-10} * 10 ))); do
        grep -qF -- "$2" "$1" && return 0
        sleep 0.1
    done
    return 1
}

# start_fake N: start a fake board whose keys come from a pipe (keys1 -> fd 3, keys2 -> fd 4).
# Sets FAKEn (its process id) and PORT (its pretend serial port).
start_fake() {
    mkfifo "$WORK/keys$1"
    "$WORK/fake_esp32" < "$WORK/keys$1" > "$WORK/fake$1.txt" 2>&1 &
    eval "FAKE$1=$!"
    if [ "$1" = 1 ]; then exec 3> "$WORK/keys1"; else exec 4> "$WORK/keys2"; fi
    wait_for "$WORK/fake$1.txt" "PTY " 5
    PORT=$(sed -n 's/^PTY //p' "$WORK/fake$1.txt")
}

start_fake 1
ln -s "$PORT" "$WORK/port"           # the test program uses this path; we repoint it later

"$WORK/serial_test" "$WORK/port" > "$WORK/test.txt" 2>&1 &
TEST_PID=$!

wait_for "$WORK/test.txt" "STEP open" 5 || { echo "FAIL: test program did not start"; FAIL=1; }
printf f >&3                          # press the feed button on the fake board
wait_for "$WORK/test.txt" "STEP sent" 10
sleep 0.3
if grep -qF "<< STAT:70,70,70" "$WORK/fake1.txt"; then
    echo "PASS: fake board received the line we sent"
else
    echo "FAIL: fake board received the line we sent"; FAIL=1
fi

kill "$FAKE1"; { wait "$FAKE1"; } 2>/dev/null; FAKE1=""   # unplug the "board"
wait_for "$WORK/test.txt" "STEP closed" 5

start_fake 2                          # plug in a "new board" (new port name)
ln -sfn "$PORT" "$WORK/port"
wait_for "$WORK/test.txt" "STEP reopened" 8
sleep 0.5
printf p >&4                          # press the play button on the new board
wait_for "$WORK/test.txt" "SERIAL TEST" 8

cat "$WORK/test.txt" | grep -E '^(PASS|FAIL)'
grep -q '^FAIL' "$WORK/test.txt" && FAIL=1
grep -q 'SERIAL TEST DONE' "$WORK/test.txt" || FAIL=1

[ "$FAIL" -eq 0 ] && echo "ALL SERIAL TESTS PASSED" || echo "SOME SERIAL TESTS FAILED"
exit "$FAIL"
