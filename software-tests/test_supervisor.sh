#!/bin/bash
# Automatic test of linux-app/supervisor.c: kill -9 the pet app and check it comes back
# with the same stats. Uses the fake ESP32, no hardware needed. Owner: Person B
# Run from the repo folder:  bash software-tests/test_supervisor.sh
HERE="$(cd "$(dirname "$0")" && pwd)"
APP="$HERE/../linux-app"
WORK="$(mktemp -d)"
FAIL=0
FAKE_PID=""; SUP_PID=""

cleanup() {
    [ -n "$SUP_PID" ] && kill "$SUP_PID" 2>/dev/null
    [ -n "$SUP_PID" ] && sleep 0.3
    pkill -9 -P "$SUP_PID" 2>/dev/null
    [ -n "$FAKE_PID" ] && kill "$FAKE_PID" 2>/dev/null
    exec 3>&- 2>/dev/null
    rm -rf "$WORK"
}
trap cleanup EXIT

check() {                               # check "what we expect" <command that succeeds when OK>
    local what="$1"; shift
    if "$@"; then echo "PASS: $what"; else echo "FAIL: $what"; FAIL=1; fi
}
wait_for() {                            # wait_for FILE TEXT [seconds]
    for _ in $(seq $(( ${3:-10} * 10 ))); do
        grep -qF -- "$2" "$1" && return 0
        sleep 0.1
    done
    return 1
}
count() { grep -cF -- "$2" "$1"; }      # how many lines contain the text

# Build. pet.c alone works today; once pet.c calls serial.c and storage.c, add them.
gcc -Wall -o "$WORK/fake_esp32" "$HERE/fake_esp32.c" || exit 1
gcc -Wall -Wextra -o "$WORK/supervisor" "$APP/supervisor.c" || exit 1
if ! gcc -Wall -pthread -o "$WORK/pet" "$APP/pet.c" 2>/dev/null; then
    gcc -Wall -pthread -I"$APP" -o "$WORK/pet" "$APP/pet.c" "$APP/serial.c" "$APP/storage.c" || exit 1
fi

# Fake board: its keys come from a pipe so this script can "press buttons".
mkfifo "$WORK/keys"
"$WORK/fake_esp32" < "$WORK/keys" > "$WORK/fake.txt" 2>&1 &
FAKE_PID=$!
exec 3> "$WORK/keys"
wait_for "$WORK/fake.txt" "PTY " 5
PORT=$(sed -n 's/^PTY //p' "$WORK/fake.txt")

# Start the supervisor; it starts the pet app (tick 60 s so decay never interferes).
(cd "$WORK" && exec ./supervisor ./pet "$PORT" 60 > sup.txt 2>&1) &
SUP_PID=$!
check "supervisor starts the pet app, which sends its first stats" \
      wait_for "$WORK/fake.txt" "<< STAT:70,70,70" 8

printf f >&3                            # press feed on the fake board
check "feeding raises hunger (STAT:85,70,70 shown)" wait_for "$WORK/fake.txt" "<< STAT:85,70,70" 5
sleep 0.5

# Crash the pet app the hard way. kill -9 cannot be caught: the kernel just removes it.
PET1=$(pgrep -P "$SUP_PID" | head -1)
check "pet app is a child of the supervisor" test -n "$PET1"
kill -9 "$PET1"
check "supervisor notices the crash" wait_for "$WORK/sup.txt" "killed by signal 9" 3
check "supervisor starts a new pet app within about 2 seconds" wait_for "$WORK/sup.txt" "restart 1 of" 3
sleep 1.5
PET2=$(pgrep -P "$SUP_PID" | head -1)
check "the new pet app has a different process id" test -n "$PET2" -a "$PET2" != "$PET1"
check "after the restart the same stats are reported (85,70,70)" \
      test "$(count "$WORK/fake.txt" "<< STAT:85,70,70")" -ge 2

# The restarted app must still react to the buttons.
printf p >&3
check "restarted pet app still reacts to the play button" wait_for "$WORK/fake.txt" "<< STAT:85,85,70" 5

# Ctrl+C / SIGTERM: the supervisor stops the child and exits by itself.
kill -TERM "$SUP_PID"
for _ in $(seq 30); do kill -0 "$SUP_PID" 2>/dev/null || break; sleep 0.1; done
check "SIGTERM stops the supervisor" bash -c "! kill -0 $SUP_PID 2>/dev/null"
check "the pet app is gone too (no orphan)" bash -c "! kill -0 $PET2 2>/dev/null"
check "supervisor reports it stopped" grep -qF "supervisor: stopped" "$WORK/sup.txt"
SUP_PID=""

[ "$FAIL" -eq 0 ] && echo "ALL SUPERVISOR TESTS PASSED" || echo "SOME SUPERVISOR TESTS FAILED"
exit "$FAIL"
