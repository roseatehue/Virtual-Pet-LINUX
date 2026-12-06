#!/bin/bash
# Automatic tests: pet app + fake ESP32, no hardware needed.
# Run from the repo folder:  bash software-tests/run_tests.sh
HERE="$(cd "$(dirname "$0")" && pwd)"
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
gcc -Wall -pthread -o "$WORK/pet" "$HERE/../linux-app/pet.c" || exit 1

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
