#!/usr/bin/env bash
#
# tests/run_all.sh: build and run EVERY test, then print a summary.
#
#   ./tests/run_all.sh                run everything (about a minute)
#   ./tests/run_all.sh mutex          run only the tests whose name contains "mutex"
#   ./tests/run_all.sh -v race        also print what each matching test printed
#   ./tests/run_all.sh --strict       a compiler warning counts as a failure (use this in CI)
#   ./tests/run_all.sh --long         also run the 60 second soak test
#
# Run it inside nix-shell, from anywhere in the project. Exit code: 0 = no test failed, 1 = a test failed.
# A test is SKIPPED (not failed) when its source file is not in the repo yet.
# Tests marked "(expected FAIL)" are SUPPOSED to print FAIL: they show the problem the lock solves.

set -u
cd "$(dirname "$0")/.." || { echo "cannot find the project root"; exit 2; }

VERBOSE=0; LONG=0; STRICT=0; FILTER=""
while [ $# -gt 0 ]; do
    case "$1" in
        -v|--verbose) VERBOSE=1 ;;
        --long)       LONG=1 ;;
        --strict)     STRICT=1 ;;
        -h|--help)    sed -n '2,14p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        -*)           echo "unknown option: $1 (try --help)"; exit 2 ;;
        *)            FILTER="$1" ;;
    esac
    shift
done

if [ -t 1 ]; then G=$'\033[32m'; R=$'\033[31m'; Y=$'\033[33m'; N=$'\033[0m'; else G=; R=; Y=; N=; fi

need() { command -v "$1" >/dev/null 2>&1 || { echo "missing tool: $1 (are you inside nix-shell?)"; exit 2; }; }
need make; need arm-none-eabi-gcc; need qemu-system-arm; need timeout
qemu-system-arm -M help 2>/dev/null | grep -q mps2-an385 || { echo "this QEMU has no mps2-an385 machine (too old?)"; exit 2; }
HOSTCC=$(command -v cc || command -v gcc || true)

TMP=$(mktemp -d)
QEMU_PID=
cleanup() { [ -n "$QEMU_PID" ] && { pkill -P "$QEMU_PID" 2>/dev/null; kill "$QEMU_PID" 2>/dev/null; }; rm -rf "$TMP"; }
trap cleanup EXIT INT TERM

PASSED=0; FAILED=0; SKIPPED=0; FAILED_NAMES=""; SKIPPED_NAMES=""
OUT="$TMP/out.txt"; BUILD_LOG="$TMP/build.log"; WHY=""

PENDING=""
flush_section() { if [ -n "$PENDING" ]; then printf '\n%s\n' "$PENDING"; PENDING=""; fi; }
pass() { flush_section; PASSED=$((PASSED + 1)); printf '  %s[ ok ]%s %-52s %s\n' "$G" "$N" "$1" "${2:-}"; }
fail() { flush_section; FAILED=$((FAILED + 1)); FAILED_NAMES="$FAILED_NAMES  - $1"$'\n'; printf '  %s[FAIL]%s %-52s %s\n' "$R" "$N" "$1" "${2:-}"; }
skip() { flush_section; SKIPPED=$((SKIPPED + 1)); SKIPPED_NAMES="$SKIPPED_NAMES  - $1 ${2:-}"$'\n'; printf '  %s[SKIP]%s %-52s %s\n' "$Y" "$N" "$1" "${2:-}"; }
indent() { sed 's/^/        | /'; }
selected() { [ -z "$FILTER" ] || printf '%s' "$1" | grep -qiF -- "$FILTER"; }
section() { PENDING="$1"; }

# ---------- building and running a firmware test in QEMU ----------
build() {   # $1 = app file, $2 = extra compiler flags. Always starts from a clean build (no stale binaries).
    make clean >/dev/null 2>&1
    make APP="$1" EXTRA_CFLAGS="$2" >"$BUILD_LOG" 2>&1
}

all_found() {   # have all the wanted patterns appeared yet?
    local p
    for p in "$@"; do
        case "$p" in
            '!'*) continue ;;
            '='*) local last; last=$(grep -v '^[[:space:]]*$' "${p#=}" | tail -n 1)
                  tr -d '\r' < "$OUT" 2>/dev/null | grep -qF -- "$last" || return 1 ;;
            *)    grep -qF -- "$p" "$OUT" 2>/dev/null || return 1 ;;
        esac
    done
    return 0
}

run_qemu() {   # $1 = max seconds, then patterns. Stops as soon as everything wanted has been printed.
    local secs="$1"; shift
    local i=0 max=$((secs * 5)) have_neg=0 p
    : >"$OUT"
    for p in "$@"; do case "$p" in '!'*) have_neg=1 ;; esac; done
    timeout "$((secs + 3))" qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic \
        -kernel build/kernel.elf -serial "file:$OUT" -monitor none </dev/null >/dev/null 2>&1 &
    QEMU_PID=$!
    while [ "$i" -lt "$max" ]; do
        sleep 0.2; i=$((i + 1))
        all_found "$@" && break
        grep -qE '^(PASS|FAIL): ' "$OUT" 2>/dev/null && break      # a verdict was printed: nothing more to wait for
    done
    [ "$have_neg" = 1 ] && sleep 0.3                                # let a late "NOT REACHED" show up
    pkill -P "$QEMU_PID" 2>/dev/null; kill "$QEMU_PID" 2>/dev/null; wait "$QEMU_PID" 2>/dev/null
    QEMU_PID=
    tr -d '\r' < "$OUT" > "$OUT.clean"
}

evaluate() {   # check the patterns against what was printed. Sets WHY when something is wrong.
    local p
    for p in "$@"; do
        case "$p" in
            '!'*) if grep -qF -- "${p#!}" "$OUT.clean"; then WHY="must NOT print: ${p#!}"; return 1; fi ;;
            '='*) if ! diff -q "${p#=}" "$OUT.clean" >/dev/null; then WHY="output differs from the expected text"; return 1; fi ;;
            *)    if ! grep -qF -- "$p" "$OUT.clean"; then WHY="did not print: $p"; return 1; fi ;;
        esac
    done
    return 0
}

fw() {   # fw "name" app flags max-seconds pattern...      (pattern: text | !text = must not appear | =file = exact output)
    local name="$1" app="$2" flags="$3" secs="$4"; shift 4
    selected "$name" || return 0
    if [ ! -f "$app" ]; then skip "$name" "($app not in the repo yet)"; return 0; fi
    if ! build "$app" "$flags"; then
        fail "$name" "the build failed"; grep -E "error|Error" "$BUILD_LOG" | head -5 | indent; return 0
    fi
    local warns; warns=$(grep -c "warning:" "$BUILD_LOG")
    run_qemu "$secs" "$@"
    if evaluate "$@"; then
        if [ "$STRICT" = 1 ] && [ "$warns" -gt 0 ]; then
            fail "$name" "$warns compiler warning(s)"; grep "warning:" "$BUILD_LOG" | head -3 | indent
        else
            pass "$name" "$([ "$warns" -gt 0 ] && echo "($warns compiler warning(s))")"
        fi
    else
        fail "$name" "$WHY"
        case "$WHY" in
            "output differs"*) case " $* " in *" ="*) for p in "$@"; do case "$p" in '='*) diff "${p#=}" "$OUT.clean" | head -6 | indent ;; esac; done ;; esac ;;
            *) tail -n 6 "$OUT.clean" | indent ;;
        esac
    fi
    if [ "$VERBOSE" = 1 ]; then head -n 40 "$OUT.clean" | sed 's/^/        > /'; fi
}

# ---------- tests that run on the PC ----------
host() {   # host "name" expected-text compiler-arguments...
    local name="$1" expect="$2"; shift 2
    selected "$name" || return 0
    local f
    for f in "$@"; do case "$f" in *.c) [ -f "$f" ] || { skip "$name" "($f not in the repo yet)"; return 0; } ;; esac; done
    if [ -z "$HOSTCC" ]; then skip "$name" "(no C compiler for the PC)"; return 0; fi
    if ! "$HOSTCC" "$@" -o "$TMP/host_test" >"$TMP/host.log" 2>&1; then
        fail "$name" "does not compile"; head -5 "$TMP/host.log" | indent; return 0
    fi
    if timeout 60 "$TMP/host_test" >"$TMP/host.out" 2>&1 && grep -qF -- "$expect" "$TMP/host.out"; then
        pass "$name"
    else
        fail "$name" "did not print: $expect"; tail -n 5 "$TMP/host.out" | indent
    fi
    if [ "$VERBOSE" = 1 ]; then tail -n 5 "$TMP/host.out" | sed 's/^/        > /'; fi
}

# the exact text test_print must produce
cat > "$TMP/print_expected.txt" <<'TXT'
zero: 0 0 0
normal: 42 -7
max: 4294967295
hex: deadbeef
min: -2147483648
text: hi Z %
null: (null)
prefix: 0xff
TXT

echo "toolchain: $(arm-none-eabi-gcc --version | head -n 1)"
echo "emulator : $(qemu-system-arm --version | head -n 1)"
[ -n "$FILTER" ] && echo "filter   : only tests whose name contains \"$FILTER\""

section "On the PC (no board needed)"
host "linked list" "PASS: test_list" -std=gnu11 -Wall -Wextra -Ilib tests/test_list.c lib/list.c
host "kprintf against snprintf" ", 0 mismatches" -std=gnu11 -Wall -Wextra -Ilib -Ibsp -Ikernel tests/test_print_host.c

section "Boot, scheduler, critical sections, delay"
fw "A/B round-robin demo"              app/main.c              ""                  4  "AAA" "BBB"
fw "critical sections (nested)"        app/test_critical.c     ""                  4  "PASS: test_critical"
fw "task_delay (self-check)"           app/test_delay_simple.c ""                  6  "PASS: test_delay_simple"
fw "task_delay (prints with kprintf)"  app/test_delay.c        ""                  6  "PASS: test_delay"
fw "kprintf output is exact"           app/test_print.c        ""                  4  "=$TMP/print_expected.txt"

section "Blocking"
fw "block/unblock: basic"              app/test_block.c  ""                        4  "PASS: test_block_basic"
fw "block/unblock: edge cases"         app/test_block_edge.c   ""                  4  "PASS: test_block_edge"
fw "block/unblock: FIFO wait line"     app/test_block_fifo.c   ""                  4  "PASS: test_block_fifo"

section "Semaphores"
fw "semaphore: producer/consumer"      app/test_sem.c          ""                  4  "PASS: test_sem"
fw "semaphore: FIFO and kept token"    app/test_sem_fifo.c     ""                  6  "PASS: test_sem_fifo"
fw "semaphore: counting pool of 3"     app/test_sem_counting.c ""                  6  "PASS: test_sem_counting"
fw "semaphore protects a counter"      app/test_sem_protect.c  ""                 12  "PASS: test_sem_protect"
fw "no lock loses updates (expected FAIL)" app/test_sem_protect.c "-DNO_LOCK"     12  "FAIL: test_sem_protect"

section "Mutex and the race demo"
fw "mutex: owner, FIFO hand-over"      app/test_mutex.c        ""                  6  "PASS: test_mutex"
fw "race WITHOUT mutex (expected FAIL)" app/test_race.c        ""                 12  "FAIL: test_race"
fw "race WITH mutex"                   app/test_race.c         "-DUSE_MUTEX"      12  "PASS: test_race"

section "Stress"
fw "soak: all 8 task slots, 5 s"       app/test_soak.c         "-DSOAK_TICKS=5000" 25 "PASS: test_soak"
if [ "$LONG" = 1 ]; then
fw "soak: all 8 task slots, 60 s"      app/test_soak.c         "-DSOAK_TICKS=60000" 90 "PASS: test_soak"
fi

section "HardFault crash report (optional feature)"
fault() {   # fault "name" flags stack cause [extra pattern]
    if selected "$1" && [ ! -f arch/fault.c ]; then skip "$1" "(arch/fault.c not in the repo yet)"; return 0; fi
    fw "$1" app/test_fault.c "$2" 5 "*** HARD FAULT ***" "stack: $3" "cause: $4" ${5:+"$5"} "!NOT REACHED"
}
fault "hardfault: undefined instruction, in a task"   "-DFAULT_UNDEF"                "PSP" "UNDEFINSTR"
fault "hardfault: undefined instruction, in main"     "-DFAULT_UNDEF -DIN_MAIN"      "MSP" "UNDEFINSTR"
fault "hardfault: NULL function call, in a task"      "-DFAULT_NULLCALL"             "PSP" "INVSTATE"
fault "hardfault: NULL function call, in main"        "-DFAULT_NULLCALL -DIN_MAIN"   "MSP" "INVSTATE"
fault "hardfault: bus error, in a task"               "-DFAULT_BUS"                  "PSP" "PRECISERR" "BFAR=a0000000"
fault "hardfault: bus error, in main"                 "-DFAULT_BUS -DIN_MAIN"        "MSP" "PRECISERR" "BFAR=a0000000"

# ---------- summary ----------
make clean >/dev/null 2>&1
printf '\n----------------------------------------------------------\n'
printf 'passed: %s%d%s   failed: %s%d%s   skipped: %d\n' "$G" "$PASSED" "$N" "$R" "$FAILED" "$N" "$SKIPPED"
if [ "$SKIPPED" -gt 0 ]; then printf '\nskipped (not an error):\n%s' "$SKIPPED_NAMES"; fi
if [ "$FAILED" -gt 0 ]; then
    printf '\nFAILED:\n%s' "$FAILED_NAMES"
    printf '\nre-run one test with its output:  ./tests/run_all.sh -v "<part of the name>"\n'
    exit 1
fi
[ "$PASSED" -eq 0 ] && { echo "no test matched"; exit 1; }
exit 0