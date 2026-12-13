# Virtual Network Router (`router_demo`)

A small, user-space, command-line **virtual router** written in C. It reads interface and
static-route definitions from JSON files, builds an active routing table, and answers
routing questions: *what are my interfaces doing, what is in the routing table, and which
route would a packet to this address take, and why?*

It is a **control-plane simulator**. It does not forward packets, open sockets, touch real
network interfaces, or need root privileges.

---

## Table of contents

1. [Features and scope](#1-features-and-scope)
2. [Project layout](#2-project-layout)
3. [Build environment setup](#3-build-environment-setup)
4. [Build steps](#4-build-steps)
5. [Running `router_demo`](#5-running-router_demo)
6. [Input file reference](#6-input-file-reference)
7. [How routing decisions are made](#7-how-routing-decisions-are-made)
8. [Error handling and exit codes](#8-error-handling-and-exit-codes)
9. [Test execution](#9-test-execution)
10. [Sample data sets](#10-sample-data-sets)
11. [Troubleshooting](#11-troubleshooting)
12. [Design notes, limitations and known gaps](#12-design-notes-limitations-and-known-gaps)

---

## 1. Features and scope

| Capability | Status |
|---|---|
| Load interfaces (`interfaces.json`) and static routes (`static_routes.json`) | Implemented |
| Derive **connected** routes from interfaces that are admin UP **and** oper UP | Implemented |
| Validate **static** routes (next-hop reachability, egress interface state) | Implemented |
| Keep configured static routes separate from the active routing table | Implemented |
| `show-interfaces` – states and RX/TX packet/byte counters | Implemented |
| `show-routes` – active table, plus inactive static routes with reasons | Implemented |
| `lookup` – Longest Prefix Match (LPM), concise result | Implemented |
| `explain-lookup` – all candidates, winner and the reason, or why nothing matched | Implemented |
| `replay-events` (bonus: dynamic events from `events.json`) | **Not implemented** – command is recognised, prints a message and exits with code 3 |

Out of scope: packet forwarding, IPv6, dynamic routing protocols (OSPF/BGP/RIP), multiple
routing tables/VRFs, real NIC access.

---

## 2. Project layout

```
Virtual Router/
├── Makefile                 Build, demo, test and debug targets
├── README.md                This file
├── include/                 Public headers (one per module)
│   ├── cJSON.h              Minimal cJSON-compatible parser (see §12)
│   ├── cli.h                Command-line parsing
│   ├── config_parser.h      JSON → interfaces / static routes
│   ├── interface.h          Interface record + interface manager API
│   ├── ip_utils.h           Strict IPv4 / CIDR helpers
│   ├── output.h             All human-readable formatting
│   ├── route.h              Route + static-route structures
│   ├── route_manager.h      Connected routes, static validation, table build
│   ├── router.h             Router context and exit codes
│   └── routing_engine.h     Longest Prefix Match
├── src/                     Implementation (one .c per header, plus main.c)
├── sample/                  Demo input data
│   ├── interfaces.json
│   ├── static_routes.json
│   ├── events.json          Example for the (unimplemented) bonus command
│   ├── edge_cases/          /0, /32 and equal-preference tie examples
│   ├── invalid_prefix/      Rejected configuration (/33)
│   └── malformed_json/      Rejected configuration (truncated JSON)
└── tests/
    ├── run_tests.sh         Executes TC01–TC24
    ├── fixtures/            One input directory per test case
    └── results/             test_report.txt is written here on every run
```

Build output (`build/` and the `router_demo` binary) is created in the project root and
removed by `make clean`.

---

## 3. Build environment setup

### Requirements

| Requirement | Notes |
|---|---|
| Linux (user space) | Any mainstream distribution. No root needed to build or run. |
| C compiler with C11 support | GCC or Clang. Developed and tested with GCC 13.3 only; other versions are untested. |
| GNU Make | Standard `make`. |
| Bash | Only for `tests/run_tests.sh`. |
| `libc` with POSIX networking headers | `arpa/inet.h`, `sys/stat.h` – present on any Linux. |

**No external libraries are required.** The JSON parser is included in the source tree.

### Install the toolchain

```bash
# Debian / Ubuntu
sudo apt-get update && sudo apt-get install -y build-essential

# Fedora / RHEL / CentOS
sudo dnf install -y gcc make

# Arch
sudo pacman -S --needed base-devel

# Alpine
apk add build-base bash
```

Verify:

```bash
gcc --version
make --version
```

### Windows (via WSL 2)

The program uses POSIX APIs and targets Linux, so on Windows it is built and run inside
**WSL 2** (Windows Subsystem for Linux) with Ubuntu. WSL is a built-in Windows feature; no
separate virtual machine or second computer is needed. WSL 1 is not a tested setup.

**Requirements:** Windows 11, or Windows 10 version 2004 or later (build 19041+), and
hardware virtualisation (Intel VT-x / AMD-V) enabled in BIOS/UEFI (usually on by default).

**One-time WSL setup**

1. Open **PowerShell** or **Command Prompt as Administrator** (right-click, *Run as administrator*).
2. Install WSL with the default Ubuntu distribution:
   ```powershell
   wsl --install
   ```
   To choose a specific release, list the options with `wsl --list --online` and install one,
   e.g. `wsl --install -d Ubuntu-24.04`.
3. **Restart** the PC when prompted.
4. Ubuntu opens after the restart and finishes its setup; create a Linux username and password
   when asked. If it does not open, start **Ubuntu** from the Start menu.
5. Confirm it is running as WSL 2 (in PowerShell):
   ```powershell
   wsl -l -v
   ```
   The `VERSION` column must show `2`. If it shows `1`, run
   `wsl --set-version <DistroName> 2` using the name from the list.

**Install the build tools (inside the Ubuntu terminal)**

```bash
sudo apt-get update && sudo apt-get install -y build-essential
gcc --version && make --version
```

**Build and run the project**

Windows drives appear inside WSL under `/mnt/` (so `D:` is `/mnt/d`). Copy the project into the
Linux file system first; building directly under `/mnt/d/...` is slower and can cause
line-ending problems:

```bash
cp -r "/mnt/d/Virtual Router" ~/router
cd ~/router
make
make test
./router_demo show-interfaces
```

You can also open the WSL files from Windows Explorer at `\\wsl$\Ubuntu\home\<your-user>\router`.

**WSL troubleshooting**

| Symptom | Fix |
|---|---|
| `wsl --install` only prints help text | WSL is already present; run `wsl --install -d Ubuntu`. |
| Error that virtualisation is disabled / WSL 2 cannot start | Enable Intel VT-x or AMD-V (SVM) in BIOS/UEFI, restart, retry. |
| `wsl` is not recognised | Windows is older than 10 build 19041; update Windows, or follow Microsoft's manual WSL install guide. |
| `bad interpreter` / `\r` errors from `tests/run_tests.sh` | The files have Windows line endings: `sed -i 's/\r$//' tests/run_tests.sh` |
| `Permission denied` running the test script | `chmod +x tests/run_tests.sh` or run `bash tests/run_tests.sh`. |

### macOS

The code uses only POSIX interfaces and is expected to build with Apple Clang
(`xcode-select --install`), but macOS is **not** a tested platform.

---

## 4. Build steps

From the project root:

```bash
make            # builds ./router_demo (optimised, with -Wall -Wextra -Wpedantic ...)
```

A successful build ends with a link line and produces `./router_demo`. The default flags
produce **zero warnings** on GCC 13.

| Target | What it does |
|---|---|
| `make` / `make all` | Build `router_demo`. |
| `make demo` | Build, then run the four mandatory commands against `./sample`. |
| `make test` | Build, then run the full test suite (TC01–TC24). |
| `make debug` | Clean rebuild with `-g -O0 -fsanitize=address,undefined`. Use with `make test` for a memory/UB check. |
| `make clean` | Remove `build/` and the binary. |

Customising the build (command-line variables replace the defaults):

```bash
make CC=clang                               # use Clang
make CFLAGS="-std=c11 -O2 -Wall"            # replace the warning/optimisation flags
make CFLAGS="-std=c11 -O2 -Wall -Werror"    # treat warnings as errors
```

Header dependencies are tracked automatically (`-MMD -MP`), so editing a header rebuilds
the affected sources.

---

## 5. Running `router_demo`

### Synopsis

```
./router_demo <command> [arguments] [--input-dir <dir>]
```

`--input-dir` selects the directory containing `interfaces.json` and `static_routes.json`.
If omitted it defaults to **`./sample`** (relative to the current working directory).
`--input-dir=<dir>` is also accepted. Options and the command may appear in any order.

Every invocation is an **independent process**: it loads the files it needs, does its job,
frees all memory and exits. Edit a JSON file and the next command sees the change; there is
no daemon and no cached state.

### Commands

| Command | Arguments | Loads | Purpose |
|---|---|---|---|
| `show-interfaces` (alias `show-interface-stats`) | – | interfaces | Interface admin/oper/overall state and RX/TX counters |
| `show-routes` | – | interfaces + static routes | Active routing table, plus inactive static routes and why |
| `lookup` | `<dest-ip>` | interfaces + static routes | Winning route for a destination (concise) |
| `explain-lookup` | `<dest-ip>` | interfaces + static routes | Winning route **and** the reasoning, or why there is no route |
| `replay-events` | – | – | Bonus, not implemented (exit code 3) |
| `help`, `--help`, `-h` | – | – | Print usage |

`show-interfaces` deliberately does not read `static_routes.json`, so it works even if that
file is missing or broken.

### Examples (real output from `./sample`)

**`show-interfaces`**

```
$ ./router_demo show-interfaces --input-dir ./sample
INTERFACE    ADMIN  OPER   STATE    RX_PACKETS   TX_PACKETS       RX_BYTES       TX_BYTES
----------------------------------------------------------------------------------------
eth0         UP     UP     UP             1200          980         240000         180500
eth1         UP     UP     UP              800          650         125000         110200
eth2         UP     DOWN   DOWN              0            0              0              0
```

`STATE` is UP only when **both** admin and oper are UP.

**`show-routes`**

```
$ ./router_demo show-routes --input-dir ./sample
Active routing table:
DESTINATION          TYPE       NEXT HOP         INTERFACE  PREF
----------------------------------------------------------------------
10.0.0.0/24          CONNECTED  Direct           eth0       0
192.168.1.0/24       CONNECTED  Direct           eth1       0
172.16.0.0/16        STATIC     192.168.1.254    eth1       10
172.16.10.0/24       STATIC     Direct           eth0       20
172.16.10.128/25     STATIC     10.0.0.254       eth0       5
198.51.100.0/24      STATIC     10.0.0.254       eth0       30
198.51.100.0/24      STATIC     Direct           eth1       10

Inactive configured static routes (excluded from lookups):
  10.50.0.0/16         next hop 172.20.0.254 is not reachable via any active connected route
  10.60.0.0/16         egress interface eth2 is DOWN
  203.0.113.0/24       egress interface eth9 does not exist
  100.64.0.0/10        next hop 8.8.8.8 is not reachable via any active connected route
```

**`lookup`**

```
$ ./router_demo lookup 172.16.10.5 --input-dir ./sample
Destination IP   : 172.16.10.5
Matched Route    : 172.16.10.0/24
Route Type       : STATIC
Egress Interface : eth0
Next Hop         : Direct
Lookup Result    : SUCCESS
```

If nothing matches, `Lookup Result    : NO ROUTE FOUND` is printed (exit code 0 – see §8).

**`explain-lookup` (several candidates)**

```
$ ./router_demo explain-lookup 172.16.10.150 --input-dir ./sample
Destination IP: 172.16.10.150

Matching routes (3):
  172.16.0.0/16        STATIC     via 192.168.1.254  dev eth1     pref 10
  172.16.10.0/24       STATIC     via Direct         dev eth0     pref 20
  172.16.10.128/25     STATIC     via 10.0.0.254     dev eth0     pref 5

Selected route:
  Prefix:     172.16.10.128/25
  Type:       STATIC
  Interface:  eth0
  Next hop:   10.0.0.254
  Preference: 5

Reason:
  3 active routes matched the destination.
  The /25 route has the longest prefix, so it wins (longest prefix match).

Lookup Result: SUCCESS
```

**`explain-lookup` (no route, with an inactive route that would have matched)**

```
$ ./router_demo explain-lookup 10.50.1.1 --input-dir ./sample
Destination IP: 10.50.1.1

Result: NO ROUTE FOUND

Reason:
  No active connected or static route matches the destination IP.

Configured static routes that cover this destination but are INACTIVE:
  10.50.0.0/16         next hop 172.20.0.254 is not reachable via any active connected route
```

**Equal-prefix tie broken by preference**

```
$ ./router_demo explain-lookup 198.51.100.9 --input-dir ./sample
...
Reason:
  2 active routes matched the destination.
  2 routes share the longest prefix length /24.
  Tie broken by preference: lowest value (10) wins.
```

### Quick start

```bash
make
./router_demo show-interfaces
./router_demo show-routes
./router_demo lookup 172.16.10.5
./router_demo explain-lookup 172.16.10.150
# or all four at once:
make demo
```

(No `--input-dir` needed here because `./sample` is the default.)

---

## 6. Input file reference

Both files must contain a **JSON array** at the top level. Unknown extra fields are ignored.

### `interfaces.json`

```json
[
  {
    "name": "eth0",
    "ip_prefix": "10.0.0.1/24",
    "admin_state": "up",
    "oper_state": "up",
    "rx_packets": 1200,
    "tx_packets": 980,
    "rx_bytes": 240000,
    "tx_bytes": 180500
  }
]
```

| Field | Required | Rules |
|---|---|---|
| `name` | yes | Non-empty string, max 31 characters, **unique** across the file. |
| `ip_prefix` | yes | Interface **host address** with prefix, `a.b.c.d/N`, `N` = 0–32 (digits only). |
| `admin_state` | yes | `"up"` or `"down"` (case-insensitive). |
| `oper_state` | yes | `"up"` or `"down"` (case-insensitive). |
| `rx_packets`, `tx_packets`, `rx_bytes`, `tx_bytes` | no (default 0) | Non-negative integers. Values up to 2^53 are exact (JSON numbers are parsed as doubles). |

### `static_routes.json`

```json
[
  { "prefix": "172.16.0.0/16",  "next_hop_ip": "192.168.1.254", "preference": 10 },
  { "prefix": "172.16.10.0/24", "egress_interface": "eth0",     "preference": 20 }
]
```

| Field | Required | Rules |
|---|---|---|
| `prefix` | yes | Destination network `a.b.c.d/N`, `N` = 0–32. If host bits are set (e.g. `172.16.10.5/24`) the address is masked to the network and a warning is printed to stderr. |
| `next_hop_ip` | one of the two | IPv4 gateway address. |
| `egress_interface` | one of the two | Name of an interface from `interfaces.json`. |
| `preference` | no (default **100**) | Non-negative integer. **Lower wins** when prefix lengths are equal. |

If both `next_hop_ip` and `egress_interface` are given, both must agree (the next hop must
resolve to that interface), otherwise the route is inactive.

### `events.json`

Only used by the unimplemented bonus command; `sample/events.json` shows the intended format.

---

## 7. How routing decisions are made

1. **Connected routes.** For each interface that is **admin UP and oper UP**, the host
   address is masked with its prefix length (`10.0.0.1/24` → `10.0.0.0/24`). Preference 0,
   next hop `Direct`. Interfaces that are down contribute nothing.
2. **Static routes** are checked against the connected routes just built:
   - *next-hop route*: the next-hop IP must lie inside an active connected route; the
     route inherits that route's interface. Otherwise it is **inactive**.
   - *egress-interface route*: the interface must exist and be UP/UP. Otherwise **inactive**.
   Inactive routes stay in the configured list (shown by `show-routes` with a reason) but
   are never used for lookups. A static next hop is only resolved through **connected**
   routes, never through other static routes.
3. **Lookup (LPM).** Every active route whose network contains the destination
   (`(dest & mask) == network`) is a candidate. The candidate with the **longest prefix
   length** wins.
4. **Tie-break.** If several candidates share the longest prefix length, the **lowest
   `preference`** wins. Preference never overrides a longer prefix. If preference is also
   equal, the route that appears first in the table (connected routes first, then static
   routes in file order) wins, and `explain-lookup` says so.
5. `/0` (default route) and `/32` (host route) are handled explicitly; the `/0` mask never
   uses an undefined 32-bit shift.

---

## 8. Error handling and exit codes

| Exit code | Meaning |
|---|---|
| `0` | Success. This **includes** a lookup that finds no route – that is a valid answer. |
| `1` | Configuration or runtime error (missing file, malformed JSON, invalid field, out of memory). |
| `2` | Usage error (unknown command or option, missing/invalid destination IP, bad `--input-dir`). |
| `3` | Command recognised but not implemented (`replay-events`). |

Errors go to **stderr** as `error: <message>`; results go to stdout. The program validates
everything up front and never prints a partial table from a bad configuration.

Examples:

```
error: interface 'eth0': invalid ip_prefix '10.0.0.1/33' (expected a.b.c.d/0-32)
error: malformed JSON in 'sample/malformed_json/interfaces.json' near byte offset 91
error: input directory '/nonexistent' does not exist or is not a directory
error: invalid destination IPv4 address '999.1.1.1'
```

Scripting tip: to detect "no route", match `NO ROUTE FOUND` in stdout, since the exit code
is 0 either way.

---

## 9. Test execution

The suite implements the 24 test cases in `router_test_cases.docx` (TC01–TC24). Each case
has its own fixture directory under `tests/fixtures/`.

```bash
make test                       # build + run everything
# or
make && tests/run_tests.sh      # run directly
tests/run_tests.sh /path/to/router_demo    # test a specific binary
```

Sample result:

```
TC01   Valid interface JSON loading                                   PASS
...
TC24   Bonus: Dynamic event replay (replay-events)                    N/A

Summary: 23 passed, 0 failed, 1 N/A (total 24)
Full log: tests/results/test_report.txt
```

- **PASS / FAIL** – every failed check is listed under the test name.
- **N/A** – TC24 is reported N/A while `replay-events` is not implemented (exit code 3 with
  a "not implemented" message). If the bonus is implemented later, the test runs for real.
- The script exits `0` when nothing failed (N/A is allowed) and `1` otherwise, so it works
  in CI.
- `tests/results/test_report.txt` is rewritten on every run with the timestamp, binary,
  compiler, and for each test the command, stdout, stderr, exit code and verdict.

### Memory and undefined-behaviour check (recommended before release)

```bash
make debug      # rebuilds with AddressSanitizer + UBSan (+ LeakSanitizer on Linux)
make test       # any sanitizer report on stderr fails the test that triggered it
make clean && make    # return to the normal optimised build
```

### Running a single scenario by hand

```bash
./router_demo explain-lookup 172.16.10.5 --input-dir tests/fixtures/tc18
```

### Adding a test

1. Create `tests/fixtures/<name>/interfaces.json` and `static_routes.json`.
2. Add a `begin TCxx "title"` … `end` block in `tests/run_tests.sh` using the helpers
   `run`, `rc_is`, `rc_nonzero`, `out_has`, `out_lacks`, `err_has`, `row_has`.
3. Run `make test`.

---

## 10. Sample data sets

| Directory | Use it to see |
|---|---|
| `sample/` | Connected routes, reachable/unreachable next hops, DOWN interface, unknown interface, overlapping prefixes (/16, /24, /25), equal-prefix tie |
| `sample/edge_cases/` | `/0` default route, `/32` host routes, tie with equal preference |
| `sample/invalid_prefix/` | Rejected `/33` prefix (exit code 1) |
| `sample/malformed_json/` | Rejected truncated JSON (exit code 1) |

```bash
./router_demo lookup 192.0.2.77 --input-dir sample/edge_cases     # /32 beats /0
./router_demo show-interfaces --input-dir sample/invalid_prefix   # error, exit 1
```

---

## 11. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `make: gcc: No such file or directory` | Install a compiler (see §3; on Windows this means inside WSL) or run `make CC=clang`. |
| `error: input directory './sample' does not exist` | You ran from another directory and relied on the default. Pass `--input-dir <path>` or run from the project root. |
| `error: cannot open '.../static_routes.json'` | The file is missing. Only `show-interfaces` works without it. |
| `error: malformed JSON ... near byte offset N` | Syntax error at or just before byte `N` of that file (trailing comma, missing quote/brace, comments are **not** allowed in JSON). |
| `invalid ip_prefix ... (expected a.b.c.d/0-32)` | Interface addresses need an explicit prefix length, e.g. `10.0.0.1/24`. |
| A static route does not appear in `show-routes` | Look at the *Inactive configured static routes* section – it states the reason (next hop not reachable via an active connected route, interface DOWN, interface missing). |
| Lookup returns the default route instead of a specific one | The specific route is probably inactive; run `explain-lookup` or `show-routes`. |
| `tests/run_tests.sh: bad interpreter` / `\r` errors | Windows line endings; run `sed -i 's/\r$//' tests/run_tests.sh`. |
| `Permission denied` running the test script | `chmod +x tests/run_tests.sh` (or run `bash tests/run_tests.sh`). |
| Binary behaves differently after pulling changes | `make clean && make`. |

---

## 12. Design notes, limitations and known gaps

**Architecture.** `main.c` orchestrates; `cli.c` parses arguments; `config_parser.c` turns
JSON into typed structures; `interface_manager.c` owns the interface list;
`route_manager.c` builds the active table; `routing_engine.c` performs LPM; `output.c` does
all printing. `lookup` and `explain-lookup` share the same lookup function and differ only
in formatting. The interface list, the configured static routes and the active routing table
are all singly linked lists; lookup is O(n), which is fine for table sizes this tool targets.

**Limitations**

- IPv4 only; one routing table; no packet forwarding.
- `replay-events` (bonus) is not implemented.
- Interface names are limited to 31 characters.
- Counters are read from the file as-is (the router does not generate traffic) and are
  exact up to 2^53 because the JSON parser stores numbers as doubles.
- Interface addresses on overlapping subnets are not rejected; both connected routes are
  installed and resolved by the normal tie-break rules.
- A static route that points at its own interface address, or a next hop equal to a network
  or broadcast address, is accepted if the subnet matches; no host-validity check is done.

**Conventions chosen where the requirements were open** (all documented above): both admin
and oper must be UP; lower `preference` wins on equal prefix length; connected routes have
preference 0 and static routes default to 100; `NO ROUTE FOUND` exits 0.

**JSON parser.** `src/cJSON.c` / `include/cJSON.h` are a compact, read-only parser that
exposes the same names and types as Dave Gamble's [cJSON](https://github.com/DaveGamble/cJSON)
for the subset used here (`cJSON_Parse`, `cJSON_Delete`, `cJSON_GetObjectItemCaseSensitive`,
`cJSON_Is*`, `cJSON_ArrayForEach`, `cJSON_GetErrorPtr`). The upstream library is intended to be
a drop-in replacement for these two files; this has **not** been verified in this repository,
and upstream may emit warnings under the strict default `CFLAGS` (override `CFLAGS` if so).
Nesting depth is limited to 128 and input files to 4 MiB.
