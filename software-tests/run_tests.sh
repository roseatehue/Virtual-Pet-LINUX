#!/bin/bash
# Automatic tests: rules, storage, race demo, serial, supervisor, and the pet app with a fake ESP32.
# No hardware needed. Run from the repo folder:  bash software-tests/run_tests.sh
HERE="$(cd "$(dirname "$0")" && pwd)"
APP="$HERE/../linux-app"
WORK="$(mktemp -d)"
PET_PID=""
FAKE_PID=""
FAIL=0

# Stop the pet app and delete the temp folder when the script ends.
cleanup() {
    [ -n "$PET_PID" ] && kill -9 "$PET_PID" 2>/dev/null
    [ -n "$FAKE_PID" ] && kill "$FAKE_PID" 2>/dev/null
    rm -rf "$WORK"
}
trap cleanup EXIT

gcc -Wall -o "$WORK/fake_esp32" "$HERE/fake_esp32.c" || exit 1
gcc -Wall -Wextra -pthread -I"$APP" -o "$WORK/pet" \
    "$APP/pet.c" "$APP/pet_rules.c" "$APP/storage.c" "$APP/serial.c" || exit 1
gcc -Wall -Wextra -I"$APP" -o "$WORK/test_rules" "$HERE/test_rules.c" "$APP/pet_rules.c" || exit 1
gcc -Wall -Wextra -I"$APP" -o "$WORK/test_storage" "$HERE/test_storage.c" "$APP/storage.c" || exit 1
gcc -Wall -O0 -pthread -o "$WORK/race_demo" "$HERE/race_demo.c" || exit 1

# unit "what it proves" command...   (passes when the command exits with 0)
unit() {
    local name="$1"; shift
    if "$@" > "$WORK/unit.txt" 2>&1; then
        echo "PASS: $name"
    else
        echo "FAIL: $name"; cat "$WORK/unit.txt"; FAIL=1
    fi
}

unit "pet rules (12 checks)" "$WORK/test_rules"
unit "storage (7 checks)" "$WORK/test_storage"
unit "race demo: mutex total is exact" "$WORK/race_demo"
unit "serial link (Person B, 14 checks)" bash "$HERE/test_serial.sh"
unit "supervisor restart after kill -9 (Person B, 11 checks)" bash "$HERE/test_supervisor.sh"

# Start the fake in mode $1, point a fresh pet app at its port, wait until the fake says DONE.
run_round() {
    "$WORK/fake_esp32" "$1" > "$WORK/out.txt" &
    FAKE_PID=$!
    local port=""
    for _ in $(seq 50); do
        port=$(sed -n 's/^PTY //p' "$WORK/out.txt")
        [ -n "$port" ] && break
        sleep 0.1
    done
    (cd "$WORK" && exec ./pet "$port" 60 > pet.log) &
    PET_PID=$!
    for _ in $(seq 100); do
        grep -q '^DONE' "$WORK/out.txt" && break
        sleep 0.1
    done
}

# Kill the pet app hard while it is still connected (a real crash), then stop the fake.
end_round() {
    kill -9 "$PET_PID"
    { wait "$PET_PID"; } 2>/dev/null
    PET_PID=""
    kill "$FAKE_PID"
    { wait "$FAKE_PID"; } 2>/dev/null
}

# check "what we expect" "text that must appear in the fake's output"
check() {
    if grep -qF -- "$2" "$WORK/out.txt"; then
        echo "PASS: $1"
    else
        echo "FAIL: $1"
        FAIL=1
    fi
}

run_round feed
check "pet sends its starting stats" "<< STAT:70,70,70"
check "feed button triggers the eat animation" "<< ANIM:EAT"
check "feeding raises hunger by 15" "<< STAT:85,70,70"

end_round

# The pet app was just killed; start it again and see what it remembers.
run_round peek
check "stats survive a crash (kill -9)" "<< STAT:85,70,70"
end_round

[ "$FAIL" -eq 0 ] && echo "ALL TESTS PASSED" || echo "SOME TESTS FAILED"
exit "$FAIL"
