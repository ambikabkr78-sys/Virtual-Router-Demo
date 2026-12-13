#!/usr/bin/env bash
# run_tests.sh - executes TC01..TC24 from router_test_cases.docx against ./router_demo
#
# Usage:  tests/run_tests.sh [path/to/router_demo]        (run from anywhere)
#   Sanitizer pass (test plan Phase 4):  make debug && tests/run_tests.sh
# Every command is also checked for ASan/UBSan/LSan reports on stderr.
# Exit status: 0 if no test FAILED (N/A is allowed), 1 otherwise.

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${1:-$ROOT/router_demo}"
FIX="$ROOT/tests/fixtures"
OUT="$ROOT/tests/results"
LOG="$OUT/test_report.txt"
mkdir -p "$OUT"

[ -x "$BIN" ] || { echo "router_demo not found at $BIN - run 'make' first"; exit 1; }

PASS=0; FAIL=0; NA=0
CUR_ID=""; CUR_FAILS=0; CUR_NOTES=""
: > "$LOG"
{
  echo "Virtual Network Router - test execution log"
  echo "Timestamp : $(date -u '+%Y-%m-%d %H:%M:%SZ')"
  echo "Binary    : $BIN"
  echo "Compiler  : $(${CC:-cc} --version 2>/dev/null | head -1)"
  echo
} >> "$LOG"

# ---- helpers ---------------------------------------------------------------
begin() { CUR_ID="$1"; CUR_NAME="$2"; CUR_FAILS=0; CUR_NOTES=""; printf '%-6s %-62s ' "$1" "$2"; \
          { echo "=== $1 | $2"; } >> "$LOG"; }

# run <args...>  -> sets RC, OUTP, ERRP ; logs command, output and exit code
run() {
  local o="$OUT/.stdout" e="$OUT/.stderr"
  "$BIN" "$@" >"$o" 2>"$e"; RC=$?
  OUTP="$(cat "$o")"; ERRP="$(cat "$e")"
  { echo "\$ router_demo $*"; echo "--- stdout"; echo "$OUTP"; echo "--- stderr"; echo "$ERRP"; echo "--- exit code: $RC"; } >> "$LOG"
  if grep -qE 'AddressSanitizer|LeakSanitizer|UndefinedBehaviorSanitizer|[0-9]: runtime error:|Segmentation' "$e"; then check_fail "sanitizer/crash report on stderr"; fi
  [ "$RC" -lt 128 ] || check_fail "process killed by signal (rc=$RC)"
}
check_fail() { CUR_FAILS=$((CUR_FAILS+1)); CUR_NOTES="$CUR_NOTES\n      - $1"; echo "  CHECK FAILED: $1" >> "$LOG"; }
rc_is()      { [ "$RC" -eq "$1" ] || check_fail "expected exit code $1, got $RC"; }
rc_nonzero() { [ "$RC" -ne 0 ] || check_fail "expected non-zero exit code, got 0"; }
out_has()    { grep -qE -- "$1" <<<"$OUTP" || check_fail "stdout missing /$1/"; }
out_lacks()  { ! grep -qE -- "$1" <<<"$OUTP" || check_fail "stdout unexpectedly contains /$1/"; }
err_has()    { grep -qE -- "$1" <<<"$ERRP" || check_fail "stderr missing /$1/"; }
out_empty()  { [ -z "$OUTP" ] || check_fail "stdout should be empty"; }
err_empty()  { [ -z "$ERRP" ] || check_fail "stderr should be empty"; }
# a table row: all fields on one line in order (whitespace tolerant)
row_has()    { local re; re="$(printf '%s\\s+' "$@")"; re="${re%\\s+}"; grep -qE -- "$re" <<<"$OUTP" || check_fail "no row matching: $*"; }

end() {
  if [ "$CUR_FAILS" -eq 0 ]; then echo PASS; echo "RESULT $CUR_ID: PASS" >> "$LOG"; PASS=$((PASS+1))
  else echo FAIL; printf "%b\n" "$CUR_NOTES"; echo "RESULT $CUR_ID: FAIL" >> "$LOG"; FAIL=$((FAIL+1)); fi
  echo >> "$LOG"
}
skip() { echo "N/A"; echo "RESULT $CUR_ID: N/A ($1)" >> "$LOG"; echo >> "$LOG"; NA=$((NA+1)); }

# ---- TC01 ------------------------------------------------------------------
begin TC01 "Valid interface JSON loading"
run show-interfaces --input-dir "$FIX/tc01"
rc_is 0; err_empty
row_has eth0 UP UP UP 1200 980 240000 180500
row_has eth1 UP UP UP 800 650 125000 110200
[ "$(grep -cE '^eth' <<<"$OUTP")" -eq 2 ] || check_fail "expected exactly 2 interface rows"
end

# ---- TC02 ------------------------------------------------------------------
begin TC02 "Malformed or invalid interface JSON (syntax / missing field / bad state)"
for d in tc02_syntax tc02_missing_field tc02_bad_state; do
  run show-interfaces --input-dir "$FIX/$d"
  rc_nonzero; out_empty; err_has '^error: '
done
run show-interfaces --input-dir "$FIX/tc02_syntax";        err_has 'malformed JSON'
run show-interfaces --input-dir "$FIX/tc02_missing_field"; err_has "ip_prefix"
run show-interfaces --input-dir "$FIX/tc02_bad_state";     err_has "admin_state"
end

# ---- TC03 ------------------------------------------------------------------
begin TC03 "Interface state and RX/TX statistics display"
run show-interfaces --input-dir "$FIX/tc03"
rc_is 0
row_has eth0 UP UP UP 1200 950 1536000 840000
row_has eth1 UP DOWN DOWN 5000000000 4000000000 9007199254740000 123456789012
row_has eth2 DOWN DOWN DOWN 0 0 0 0
run show-interface-stats --input-dir "$FIX/tc03"; rc_is 0; row_has eth0 UP UP UP 1200 950 1536000 840000
end

# ---- TC04 ------------------------------------------------------------------
begin TC04 "Connected route derivation from UP interfaces"
run show-routes --input-dir "$FIX/tc04"
rc_is 0
row_has 10.0.0.0/24 CONNECTED Direct eth0
row_has 192.168.1.0/24 CONNECTED Direct eth1
out_lacks '10\.0\.0\.1/'; out_lacks '192\.168\.1\.1/'
end

# ---- TC05 ------------------------------------------------------------------
begin TC05 "Static route with reachable next-hop IP"
run show-routes --input-dir "$FIX/tc05"
rc_is 0
row_has 172.16.0.0/16 STATIC 192.168.1.254 eth0
end

# ---- TC06 ------------------------------------------------------------------
begin TC06 "Static route with UP egress interface"
run show-routes --input-dir "$FIX/tc06"
rc_is 0
row_has 172.16.10.0/24 STATIC Direct eth0
end

# ---- TC07 ------------------------------------------------------------------
begin TC07 "Static route with unreachable next-hop IP"
run show-routes --input-dir "$FIX/tc07"
rc_is 0
active="${OUTP%%Inactive*}"
grep -q '172.16.50.0/24' <<<"$active" && check_fail "unreachable route present in ACTIVE table"
out_has 'Inactive configured static routes'
out_has '172\.16\.50\.0/24 +next hop 198\.51\.100\.1 is not reachable'
row_has 10.0.0.0/24 CONNECTED Direct eth0
end

# ---- TC08 ------------------------------------------------------------------
begin TC08 "Static route with DOWN egress interface"
run show-routes --input-dir "$FIX/tc08"
rc_is 0
active="${OUTP%%Inactive*}"
grep -q '192.168.20.0/24' <<<"$active" && check_fail "route via DOWN interface present in ACTIVE table"
out_has '192\.168\.20\.0/24 +egress interface eth1 is DOWN'
end

# ---- TC09 ------------------------------------------------------------------
begin TC09 "Destination lookup matching connected route"
run lookup 10.1.0.42 --input-dir "$FIX/tc09"
rc_is 0
out_has 'Matched Route +: 10\.1\.0\.0/24'; out_has 'Route Type +: CONNECTED'
out_has 'Egress Interface : eth0'; out_has 'Lookup Result +: SUCCESS'
end

# ---- TC10 ------------------------------------------------------------------
begin TC10 "Destination lookup matching static route"
run lookup 172.16.10.5 --input-dir "$FIX/tc10"
rc_is 0
out_has 'Matched Route +: 172\.16\.10\.0/24'; out_has 'Route Type +: STATIC'
out_has 'Egress Interface : eth0'; out_has 'Next Hop +: Direct'
end

# ---- TC11 ------------------------------------------------------------------
begin TC11 "Multiple matching prefixes - Longest Prefix Match"
run lookup 172.16.10.5 --input-dir "$FIX/tc11"
rc_is 0
out_has 'Matched Route +: 172\.16\.10\.0/24'; out_lacks 'Matched Route +: 172\.16\.0\.0/16'
run lookup 172.16.99.5 --input-dir "$FIX/tc11"          # only the /16 matches
rc_is 0; out_has 'Matched Route +: 172\.16\.0\.0/16'
end

# ---- TC12 ------------------------------------------------------------------
begin TC12 "No matching route - NO ROUTE FOUND handling"
run lookup 203.0.113.99 --input-dir "$FIX/tc12"
rc_is 0; out_has 'NO ROUTE FOUND'; out_lacks 'SUCCESS'; out_lacks 'Matched Route'
end

# ---- TC13 ------------------------------------------------------------------
begin TC13 "Equal-prefix length tie-breaking by preference"
run lookup 192.168.50.25 --input-dir "$FIX/tc13"
rc_is 0
out_has 'Egress Interface : eth1'; out_has 'Next Hop +: 192\.168\.2\.254'   # the preference-10 route
out_lacks '192\.168\.1\.254'
run explain-lookup 192.168.50.25 --input-dir "$FIX/tc13"
out_has 'Tie broken by preference: lowest value \(10\) wins'
end

# ---- TC14 ------------------------------------------------------------------
begin TC14 "Invalid destination IPv4 address in lookup"
for ip in 999.999.999.999 172.16.10 not_an_ip 1.2.3.4.5 "" "10.0.0.1/24" "-1.0.0.1"; do
  for c in lookup explain-lookup; do
    run $c "$ip" --input-dir "$FIX/tc14"
    rc_nonzero; out_lacks 'Lookup Result'; out_lacks 'NO ROUTE FOUND'
  done
done
run lookup 999.999.999.999 --input-dir "$FIX/tc14"; err_has 'invalid destination IPv4 address'
end

# ---- TC15 ------------------------------------------------------------------
begin TC15 "Invalid CIDR prefix length (<0, >32, non-numeric, missing)"
for d in tc15_static_10_0_0_0_33 tc15_static_10_0_0_0__1 tc15_static_10_0_0_0_abc tc15_static_10_0_0_0 tc15_iface; do
  for c in show-routes show-interfaces; do
    # show-interfaces does not read static routes, so only the interface fixture must fail there
    if [ "$c" = show-interfaces ] && [ "$d" != tc15_iface ]; then continue; fi
    run $c --input-dir "$FIX/$d"
    rc_nonzero; out_lacks 'CONNECTED|STATIC'; err_has '^error: .*(prefix)'
  done
done
end

# ---- TC16 ------------------------------------------------------------------
begin TC16 "Default route (/0) subnet mask and lookup"
run lookup 8.8.8.8 --input-dir "$FIX/tc16"
rc_is 0; out_has 'Matched Route +: 0\.0\.0\.0/0'; out_has 'Next Hop +: 10\.0\.0\.254'
run lookup 10.0.0.5 --input-dir "$FIX/tc16"
rc_is 0; out_has 'Matched Route +: 10\.0\.0\.0/24'; out_has 'Route Type +: CONNECTED'
run lookup 0.0.0.0 --input-dir "$FIX/tc16";         rc_is 0; out_has 'Matched Route +: 0\.0.0\.0/0'
run lookup 255.255.255.255 --input-dir "$FIX/tc16"; rc_is 0; out_has 'Matched Route +: 0\.0\.0\.0/0'
end

# ---- TC17 ------------------------------------------------------------------
begin TC17 "Host route (/32) exact match and lookup"
run lookup 192.168.100.50 --input-dir "$FIX/tc17"
rc_is 0; out_has 'Matched Route +: 192\.168\.100\.50/32'
for ip in 192.168.100.51 192.168.100.49; do
  run lookup $ip --input-dir "$FIX/tc17"
  rc_is 0; out_has 'Matched Route +: 192\.168\.100\.0/24'
done
end

# ---- TC18 ------------------------------------------------------------------
begin TC18 "Explain-lookup detailed candidate & win explanation"
run explain-lookup 172.16.10.5 --input-dir "$FIX/tc18"
rc_is 0
out_has 'Matching routes \(2\)'
out_has '172\.16\.0\.0/16 +STATIC'; out_has '172\.16\.10\.0/24 +STATIC'
out_has 'Prefix: +172\.16\.10\.0/24'; out_has 'Interface: +eth0'
out_has 'longest prefix'; out_has 'Lookup Result: SUCCESS'
# winner must equal the concise lookup winner
run lookup 172.16.10.5 --input-dir "$FIX/tc18"; out_has 'Matched Route +: 172\.16\.10\.0/24'
end

# ---- TC19 ------------------------------------------------------------------
begin TC19 "Explain-lookup failure & inactive route diagnostics"
run explain-lookup 198.51.100.20 --input-dir "$FIX/tc19"
rc_is 0
out_has 'NO ROUTE FOUND'; out_has 'Reason:'
out_has 'INACTIVE'
out_has '198\.51\.100\.0/24 +next hop 203\.0\.113\.1 is not reachable'
run explain-lookup 8.8.8.8 --input-dir "$FIX/tc19"          # no route, nothing inactive covers it
rc_is 0; out_has 'NO ROUTE FOUND'; out_has 'No active connected or static route matches'; out_lacks 'INACTIVE'
end

# ---- TC20 ------------------------------------------------------------------
begin TC20 "Disconnected / DOWN interface route exclusion"
run show-routes --input-dir "$FIX/tc20"
rc_is 0
row_has 10.0.0.0/24 CONNECTED Direct eth0
out_lacks '10\.2\.0\.0/24'; out_lacks '10\.3\.0\.0/24'
run lookup 10.2.0.5 --input-dir "$FIX/tc20"; out_has 'NO ROUTE FOUND'
run lookup 10.3.0.5 --input-dir "$FIX/tc20"; out_has 'NO ROUTE FOUND'
end

# ---- TC21 ------------------------------------------------------------------
begin TC21 "show-interfaces isolation from static_routes.json"
for d in tc21_missing tc21_broken; do
  run show-interfaces --input-dir "$FIX/$d"
  rc_is 0; err_empty; row_has eth0 UP UP UP 1200 980 240000 180500
done
run show-routes --input-dir "$FIX/tc21_missing"; rc_nonzero; err_has 'static_routes\.json'   # control: routes DO need it
run show-routes --input-dir "$FIX/tc21_broken";  rc_nonzero; err_has 'malformed JSON'
end

# ---- TC22 ------------------------------------------------------------------
begin TC22 "Invalid CLI command, missing flags, bad input dir"
run bogus --input-dir "$FIX/tc01";                    rc_is 2; err_has "unknown command 'bogus'"; err_has 'Usage:'
run;                                                  rc_is 2; err_has 'no command given'
run show-routes --input-dir;                          rc_is 2; err_has 'requires a directory'
run show-routes --input-dir /no/such/dir;             rc_is 2; err_has 'does not exist'
run show-routes --input-dir "$FIX/tc01/interfaces.json"; rc_is 2; err_has 'not a directory'
run show-routes --bogus-flag --input-dir "$FIX/tc01"; rc_is 2; err_has "unknown option"
run lookup --input-dir "$FIX/tc01";                   rc_is 2; err_has 'requires a destination'
run show-routes extra --input-dir "$FIX/tc01";        rc_is 2; err_has 'unexpected extra argument'
run show-routes --input-dir "$FIX/tc01" > /dev/null; # (existing-dir sanity: tc01 has static_routes.json => ok)
rc_is 0
run --help; rc_is 0; out_has 'Usage:'
# --input-dir omitted: documented default is ./sample (resolved from cwd)
( cd "$ROOT" && "$BIN" show-interfaces >/dev/null 2>&1 ) || check_fail "default ./sample not used when --input-dir omitted"
( cd "$FIX" && "$BIN" show-interfaces >/dev/null 2>&1 ) && check_fail "omitted --input-dir with no ./sample should fail"
end

# ---- TC23 ------------------------------------------------------------------
begin TC23 "Stateless independent process & config reload"
TMP="$(mktemp -d)"; cp "$FIX"/tc23/*.json "$TMP/"
run lookup 172.16.10.5 --input-dir "$TMP"
rc_is 0; out_has 'Matched Route +: 172\.16\.10\.0/24'; out_has 'Egress Interface : eth0'
cat > "$TMP/static_routes.json" <<'JSON'
[ { "prefix": "172.16.0.0/16", "next_hop_ip": "10.0.0.254", "preference": 5 } ]
JSON
run lookup 172.16.10.5 --input-dir "$TMP"
rc_is 0; out_has 'Matched Route +: 172\.16\.0\.0/16'; out_has 'Next Hop +: 10\.0\.0\.254'
sed -i 's/"up", "oper_state": "up"/"up", "oper_state": "down"/' "$TMP/interfaces.json"
run lookup 172.16.10.5 --input-dir "$TMP"
rc_is 0; out_has 'NO ROUTE FOUND'
rm -rf "$TMP"
end

# ---- TC24 ------------------------------------------------------------------
begin TC24 "Bonus: Dynamic event replay (replay-events)"
run replay-events --input-dir "$FIX/tc24"
if [ "$RC" -eq 3 ] && grep -q 'not implemented' <<<"$ERRP"; then
  skip "bonus feature deferred; command reports 'not implemented' with exit code 3"
else
  out_has 'eth1'; rc_is 0; end
fi

# ---- summary ---------------------------------------------------------------
SUMMARY="Summary: $PASS passed, $FAIL failed, $NA N/A (total $((PASS+FAIL+NA)))"
echo; echo "$SUMMARY"; echo "$SUMMARY" >> "$LOG"; echo "Full log: $LOG"
rm -f "$OUT/.stdout" "$OUT/.stderr"
[ "$FAIL" -eq 0 ]
