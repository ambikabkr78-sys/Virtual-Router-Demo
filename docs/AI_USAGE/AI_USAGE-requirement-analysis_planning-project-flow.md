# Project Conversation Log
> Project requirement and planning the project execution 

### User
Task: Refer to G8-10 Take Home AI_Round - Candidate Handout.docx and help me to understand the project requirements

**Objective:** Build a user-space, CLI-based virtual router in C/C++ that simulates routing functions, including:

- **Routing Logic:** Implement longest-prefix matching (LPM) for connected and static routes.
- **CLI Tools:** Create commands to display interface statistics (show-interfaces) and explain route lookups (explain-lookup).
- **Input Handling:** Process configurations via interfaces.json and static_routes.json.
- **Event Processing (Bonus):** Handle dynamic state changes (e.g., interface up/down).

**Technical Constraints:**

- Must run in user-space on Linux (no root/sudo required).
- Use a standard C/C++ toolchain with a simple Makefile.

**Submission Requirements:**

1. **Source Code & README:** Clear build/run instructions.
2. **Design Documentation:** A brief overview of your architecture.
3. **Sample Data:** Input files used for your demonstration.
4. **AI_USAGE.md:** A critical log of your AI prompts, identified errors, and your verification/correction process.
5. **AI Interaction Log (MANDATORY)**: Submit a file named **AI_USAGE.md** that includes:\
   **Complete Prompt History (No Summarization):**\
   a) Candidates must present every prompt submitted to any AI tool (ChatGPT, Copilot, Claude, etc.) in chronological order.\
   b) Include responses that influenced your solution, as well as any incorrect or misleading responses from the model.\
   c) Document the prompt iteration and refinement history.
6. **Validation Notes:** Summary of test cases performed.

# **Virtual Router Project – Understanding the Requirements**

I reviewed your uploaded **G8-10 Take Home AI_Round - Candidate Handout.docx**.

The objective is to build a small software-based router simulator in C/C++ that demonstrates how a router makes routing decisions.

The most important thing to understand is:

**You are not building a real router that forwards network packets. You are building a program that simulates the routing table, interface states, route selection, and routing decisions.**

The project should run entirely in Linux user space, without root privileges, kernel modules, or special network hardware.

Let's break down the requirements into smaller engineering tasks.

## **1. What exactly are we building?**

Imagine a physical router with two network interfaces:

**Virtual Router**

Routing table + LPM engine

**eth0**

UP

10.0.0.1/24

RX: 1200 packets

TX: 980 packets

**eth1**

UP

192.168.1.1/24

RX: 800 packets

TX: 650 packets

These are simulated interfaces and counters, not actual Linux network interfaces.

Your program reads configuration files, creates a routing table, and accepts commands from the terminal.

For example:

```
./router_demo show-interfaces
./router_demo show-routes
./router_demo lookup 172.16.10.5
./router_demo explain-lookup 172.16.10.5
```

The router should determine which route best matches the destination IP and explain its decision.

## **2. Understand the six mandatory requirements**

The handout breaks the main task into six parts, followed by a bonus event-processing requirement.

### **Requirement 1: Build a terminal-based program**

Create a CLI application in C or C++.

It should accept commands, process the input, and print results.

No web dashboard or GUI is necessary.

### **Requirement 2: Read configuration from JSON files**

You must support two input files.

**A. interfaces.json**

This file represents the router's interfaces.

Example:

```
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
  },
  {
    "name": "eth1",
    "ip_prefix": "192.168.1.1/24",
    "admin_state": "up",
    "oper_state": "up",
    "rx_packets": 800,
    "tx_packets": 650,
    "rx_bytes": 125000,
    "tx_bytes": 110200
  }
]
```

Understand these fields:

| Field       | Meaning                                       |
| ----------- | --------------------------------------------- |
| name        | Interface name                                |
| ip_prefix   | Interface IP and subnet                       |
| admin_state | Whether interface is administratively enabled |
| oper_state  | Whether interface is operational              |
| rx_packets  | Received packet count                         |
| tx_packets  | Transmitted packet count                      |
| rx_bytes    | Received bytes                                |
| tx_bytes    | Transmitted bytes                             |

**B. static_routes.json**

This file represents manually configured routes.

Example:

```
[
  {
    "prefix": "172.16.0.0/16",
    "next_hop_ip": "192.168.1.254",
    "preference": 10
  },
  {
    "prefix": "172.16.10.0/24",
    "egress_interface": "eth0",
    "preference": 20
  }
]
```

There are two ways to specify a static route:

1. Using a next-hop IP address.
2. Using an outgoing interface directly.

Your program must understand both.

### **Requirement 3: Build the routing table**

This is one of the most important parts of the assignment.

You need to build an active routing table containing:

- Connected routes.
- Static routes.

**What is a connected route?**

A connected route is automatically derived from an interface's IP address and subnet.

For example:

```
Interface: eth0
IP:        10.0.0.1/24
```

The network address is `10.0.0.0/24`.

Therefore, your router automatically creates:

```
10.0.0.0/24  -> eth0
```

Similarly:

```
192.168.1.1/24 -> 192.168.1.0/24 -> eth1
```

You do not need to manually configure these connected routes.

**What is a static route?**

A static route is manually configured by an administrator.

For example:

```
172.16.0.0/16 -> next hop 192.168.1.254
```

The router must resolve whether the next-hop address is reachable through an active interface.

The resulting routing table could look like this:

| Destination    | Type      | Next hop      | Interface |
| -------------- | --------- | ------------- | --------- |
| 10.0.0.0/24    | Connected | Direct        | eth0      |
| 192.168.1.0/24 | Connected | Direct        | eth1      |
| 172.16.0.0/16  | Static    | 192.168.1.254 | eth1      |
| 172.16.10.0/24 | Static    | Direct        | eth0      |

The table above illustrates the expected structure; actual entries depend on valid interface and route configuration.

### **Requirement 4: Implement show-interfaces**

This command should display all interfaces and their statistics.

Example:

```
./router_demo show-interfaces
```

Expected output:

```
Interface  State  RX Packets  TX Packets  RX Bytes  TX Bytes
------------------------------------------------------------
eth0       UP     1200        980         240000    180500
eth1       UP     800         650         125000    110200
```

The handout also accepts the command name `show-interface-stats`.

### **Requirement 5: Implement Longest Prefix Match (LPM)**

Core routing requirement

This is probably the most important routing concept you need to understand.

Suppose your routing table contains:

```
172.16.0.0/16
172.16.10.0/24
172.16.10.128/25
```

Now consider a packet destined for:

```
172.16.10.150
```

All three routes match this destination.

Which route should the router select?

The route with the longest prefix, meaning the most specific network.

**LPM example**

Destination: 172.16.10.150

**172.16.0.0/16**\
Candidate

16/32

**172.16.10.0/24**\
Candidate

24/32

**172.16.10.128/25**\


Winner



25/32

**Selected: 172.16.10.128/25**

Why?

- `/16` represents a larger network.
- `/24` represents a smaller network.
- `/25` represents an even smaller network.

The `/25` route is the most specific match.

Your implementation should compare the destination against all active routes and select the matching route with the highest prefix length.

If two routes have the same prefix length and destination prefix, route preference can be used to break the tie. The handout provides a `preference` field, but does not prescribe its exact tie-breaking semantics, so document your chosen convention.

### **Requirement 6: Implement explain-lookup**

This command should explain the routing decision rather than just print the selected interface.

Example:

```
./router_demo explain-lookup 172.16.10.150
```

Expected output:

```
Destination IP: 172.16.10.150

Matching routes:
  172.16.0.0/16
  172.16.10.0/24
  172.16.10.128/25

Selected route:
  Prefix:     172.16.10.128/25
  Type:       Static
  Interface:  eth0

Reason:
  All three routes matched the destination.
  The /25 route has the longest prefix.
  Therefore, it wins the lookup.
```

If no route matches, explain why the lookup failed.

For example:

```
Destination IP: 8.8.8.8

Result: NO ROUTE FOUND

Reason:
  No active connected or static route matches
  the destination IP.
```

The important distinction:

- `lookup` tells you the result.
- `explain-lookup` tells you the result and why it was selected or rejected.

## **3. Bonus requirement: Dynamic event processing**

Optional – Bonus marks

The handout asks you to consider how the router behaves when its configuration or interface state changes.

For example:

Initially:

```
eth0: UP
eth1: UP
```

Suppose an event changes `eth1` to DOWN.

Your router should:

1. Update the interface state.
2. Recalculate connected routes.
3. Check static routes that depend on `eth1` or its next-hop reachability.
4. Remove or deactivate routes that are no longer usable.
5. Ensure subsequent lookups use the updated routing table.

The handout gives an example `events.json`:

```
[
  {
    "timestamp": "2026-01-01T10:00:00Z",
    "type": "interface_state",
    "target": "eth1",
    "old_state": "up",
    "new_state": "down"
  },
  {
    "timestamp": "2026-01-01T10:00:10Z",
    "type": "route_remove",
    "target": "172.16.10.0/24",
    "old_state": "present",
    "new_state": "absent"
  }
]
```

You can implement this using a simple event replay mechanism.

For example:

```
./router_demo replay-events --input-dir ./sample
```

You don't need real network events. The program can read mocked events from a JSON file.

The bonus section mentions four event categories:

| Event                       | Expected behavior             |
| --------------------------- | ----------------------------- |
| Interface up/down           | Update interface state        |
| Static route addition       | Add a route                   |
| Static route removal        | Remove a route                |
| Static next-hop unreachable | Make dependent route inactive |

It also mentions interface counters for packets, bytes, drops, and errors. Drops and errors are optional according to the handout.

**My recommendation:** First complete the mandatory requirements. Then implement interface up/down events as your first bonus feature.

## **4. Recommended project architecture**

The handout does not prescribe a particular software architecture. The following is a suggested design to satisfy its requirements.

## **Virtual Router Architecture**

**CLI Layer**

show-interfaces | show-routes | lookup | explain-lookup

**Command Processor**

Parse command arguments and dispatch operations

**Routing Engine**

**Route Manager**

Build active routes

**LPM Engine**

Find best route

**Next-hop Resolver**

Check reachability

**Interface Manager**

States and counters

**Configuration and Event Inputs**

**interfaces.json**

**static_routes.json**

**events.json (Bonus)**

### **Suggested source code organization**

```
virtual-router/
│
├── src/
│   ├── main.cpp
│   ├── cli.cpp
│   ├── config_parser.cpp
│   ├── interface_manager.cpp
│   ├── route_manager.cpp
│   ├── routing_engine.cpp
│   └── event_manager.cpp
│
├── include/
│   ├── interface.h
│   ├── route.h
│   └── router.h
│
├── sample/
│   ├── interfaces.json
│   ├── static_routes.json
│   └── events.json
│
├── tests/
│   └── test_routes.cpp
│
├── docs/
│   └── DESIGN.md
│
├── Makefile
├── README.md
└── AI_USAGE.md
```

This is just a suggested organization. You can use fewer files if the implementation remains clear and maintainable.

## **5. How the program should execute**

Let's understand the overall execution flow.

1. **Program starts**

   User executes `./router_demo`.
2. **Read configuration files**

   Parse `interfaces.json` and `static_routes.json`.
3. **Create interface objects**

   Store interface names, IP prefixes, states, and statistics.
4. **Generate connected routes**

   Calculate network addresses from interface IP/prefix values.
5. **Process static routes**

   Validate route prefixes and resolve next-hop addresses.
6. **Build active routing table**

   Combine usable connected and static routes.
7. **Wait for CLI command**

   Display interfaces, routes, or perform a lookup.
8. **Perform LPM**

   Find all matching routes and select the most specific one.
9. **Print explanation**

   Show selected route, outgoing interface, and selection reasoning.

One important design decision: separate the configured routes from the active routes. A static route may remain configured even when its next hop becomes unreachable. It should simply become inactive until it is usable again.

## **6. Technical constraints – what you do and don't need**

| Required                     | Not required             |
| ---------------------------- | ------------------------ |
| C or C++                     | Kernel driver            |
| Linux user-space application | Root/sudo                |
| JSON configuration parsing   | Real NIC access          |
| Connected routes             | OSPF/BGP                 |
| Static routes                | Real packet forwarding   |
| Longest-prefix matching      | Linux network namespaces |
| Interface statistics         | DPDK                     |
| Makefile                     | Complex build system     |

You can use a lightweight JSON library such as `nlohmann/json` for C++, provided it is available in your build environment.

The handout allows standard libraries and common open-source libraries, including vendored dependencies.

## **7. Submission requirements – what you must deliver**

There are six deliverable categories.

| Deliverable      | What to include                                             |
| ---------------- | ----------------------------------------------------------- |
| Source code      | Complete C/C++ implementation                               |
| README.md        | Build and execution instructions                            |
| DESIGN.md        | Architecture, block diagram, design decisions               |
| Sample data      | JSON input files                                            |
| AI_USAGE.md      | Complete AI prompt/response history and critical evaluation |
| Validation notes | Test cases and results                                      |

### **Special attention: AI_USAGE.md**

This is particularly important because the assignment is explicitly evaluating AI-assisted development.

It is not enough to write:

"I used ChatGPT to generate the routing engine."

You must document:

1. Every prompt you submitted to AI tools, in chronological order.
2. The complete relevant AI responses, including incorrect or misleading responses that influenced your solution.
3. How you refined your prompts.
4. What mistakes you identified.
5. How you corrected those mistakes.
6. How you independently verified the final implementation.

For example:

| Entry | What to document                                |
| ----- | ----------------------------------------------- |
| 1     | Initial prompt asking AI to explain the project |
| 2     | AI's complete response                          |
| 3     | Follow-up prompt about connected routes         |
| 4     | AI's complete response                          |
| 5     | Your review and identified issues               |
| 6     | Corrected implementation and test evidence      |

**Important:** The handout specifically says complete prompt history without summarization. So preserve the original prompts and responses rather than reconstructing them later from memory.

Also, it asks for prompts submitted to *any* AI tool, not just ChatGPT.

## **8. Validation – how will you prove it works?**

The interviewer will likely care about whether your routing logic is correct, not just whether the program compiles.

I recommend these test cases:

| Test | Input / condition                   | Expected result                  |
| ---- | ----------------------------------- | -------------------------------- |
| 1    | Destination matches connected route | Select connected route           |
| 2    | Destination matches static route    | Select static route              |
| 3    | Multiple matching prefixes          | Select longest prefix            |
| 4    | No matching route                   | Report no route                  |
| 5    | Interface DOWN                      | Connected route becomes inactive |
| 6    | Static next hop unreachable         | Static route becomes inactive    |
| 7    | Two equal-prefix candidates         | Apply documented preference rule |
| 8    | Invalid IP/prefix                   | Reject invalid configuration     |
| 9    | Interface statistics                | Display correct counters         |
| 10   | Interface comes back UP             | Restore eligible routes          |

You should also test boundary cases, such as `/0`, `/32`, and destinations exactly at the network and broadcast boundaries.

## **9. What is the actual engineering challenge?**

I would divide the technical complexity into four areas:

**1. IP address and subnet handling**

Important

Understand IPv4 addresses, CIDR prefixes, subnet masks, and network address calculation.

**2. Routing table management**

Important

Generate connected routes, validate static routes, and maintain active routes.

**3. Longest Prefix Matching**

Critical

Implement the algorithm correctly and explain why a route wins.

**4. Event processing**

Bonus

Update interface state and recalculate route availability dynamically.

## **10. My recommended implementation order**

Don't start writing all the code at once. Build and test each module independently.

| Phase | Implementation                        | Priority  |
| ----- | ------------------------------------- | --------- |
| 1     | Understand IPv4 and CIDR              | First     |
| 2     | Define interface and route structures | First     |
| 3     | Parse JSON configuration              | First     |
| 4     | Generate connected routes             | Mandatory |
| 5     | Process static routes and next hops   | Mandatory |
| 6     | Implement LPM                         | Mandatory |
| 7     | Implement show-interfaces             | Mandatory |
| 8     | Implement explain-lookup              | Mandatory |
| 9     | Write test cases                      | Mandatory |
| 10    | Implement event processing            | Bonus     |

## **11. Important assumptions to document**

The handout intentionally leaves some implementation decisions open. You should document your choices.

I recommend:

- IPv4 only.
- One routing table.
- A connected route is active only when both admin and operational states are UP.
- Static routes using a next-hop IP require that the next hop be reachable through an active connected network.
- Static routes using an egress interface require that interface to be UP.
- Use longest-prefix matching before route preference.
- For equal-prefix routes, use the lower numerical preference value as the winner (document this convention).
- No real packet forwarding; only simulate route selection.
- Invalid configuration should produce meaningful errors.

These are proposed implementation assumptions, not additional requirements explicitly mandated by the handout.

## **12. How I suggest we approach this project together**

I suggest we develop this as an actual C++ project, understanding each module rather than simply generating a complete solution.

We'll follow this sequence:

1. **Networking fundamentals:** IPv4, CIDR, subnet masks, connected routes, static routes.
2. **Data structures:** Interface structure, route structure, routing table.
3. **JSON parsing:** Read both configuration files.
4. **Connected route generation:** Convert interface IP prefixes into network prefixes.
5. **Static route resolution:** Resolve next-hop IPs and validate interfaces.
6. **LPM implementation:** Write and understand the actual routing algorithm.
7. **CLI implementation:** Build all required commands.
8. **Bonus:** Implement event processing.
9. **Testing and documentation:** Prepare README, DESIGN.md, and AI_USAGE.md.

**One important point:** Since this is an AI-assisted take-home assignment, preserve our complete AI interaction history as you work. Don't wait until the end to prepare AI_USAGE.md.

### **Let's start with the fundamentals.**

I recommend starting with **IPv4, CIDR, subnet masks, and how a router derives a connected route from an interface IP**. Once that is clear, the implementation will become much easier to understand.

let us stick to basic understanding of the concepts and mandatory project requirement execution.

### User

i am redefining the flow as per my style of project execution&#x20;

1. Understand the requirement, let us start with the current understanding.&#x20;
2. **Next action** : Draft of design document with architecture diagram, component diagrams with interactions(different components), simple sequence diagrams with different components as blocks( fixed number of required flow diagrams) - this can be updated iteratively as project matures and clarifies the details while implementing and testing.
3. Write test cases - Have the test cases first and implement the tests once the project is ready to execute. This will help to understand and execute the project in better way. Provide as much as detail possible for each test cases. Goal is to have all the test cases with details before jumping into project implementation, more tests can be added later only if anything missed or required at the end.&#x20;
4. Start coding step by step, component by component and build.
5. Build and run the basic operations mentioned in cli commands.
6. Run the test cases - implement the test if required or follow the test steps as planned in step 3.
7. Debug and fix - Update the changes in code, design, documentation, test cases.
8. Collect the results, update the details in project folders for  - README, design, samples, test reports etc

Constraint :

Lets stick to the implementation in C prgramming language, is there an potencial issue do you see if C is used nstead of C++ here?

### Assistant
Your execution flow is sensible. I would keep this as our project development methodology. It is also a good engineering approach because it separates **requirements, design, test planning, implementation, validation, and documentation**.

Let's follow your sequence without jumping ahead into coding.

# **1. Agreed project execution workflow**

I will use this as our working plan throughout the project.

1. **Requirement understanding**

   Establish mandatory requirements, scope, assumptions, and expected behavior.

   Current phase
2. **Design documentation**

   Architecture diagram, component diagrams, component interactions, and sequence diagrams. Maintain and refine as implementation progresses.
3. **Test case preparation**

   Detailed test scenarios, inputs, execution steps, expected results, and pass/fail criteria before coding.
4. **Component-wise implementation**

   Develop in C, one component at a time, with clear interfaces between components.
5. **Build and execute**

   Compile and demonstrate all mandatory CLI operations.
6. **Test execution**

   Execute the previously documented test cases and record results.
7. **Debug and refinement**

   Fix issues and update source code, design, and tests.
8. **Final documentation and submission**

   README, design documents, sample configurations, test reports, and AI_USAGE.md.

One additional practice: whenever we complete a component, we will review its design and associated tests before moving to the next component.

# **2. C versus C++ – Is there any potential issue?**

Recommendation: C is completely suitable

There is no fundamental issue with using C instead of C++ for this assignment.

The original handout explicitly permits both C and C++.

In fact, C is sufficient for every mandatory requirement.

Let's compare the requirements against C capabilities.

| Project requirement   | C support                              |
| --------------------- | -------------------------------------- |
| CLI argument handling | `argc`, `argv`                         |
| JSON parsing          | JSON-C or cJSON                        |
| Interface management  | Structures                             |
| Routing table         | Array or linked list                   |
| Connected routes      | IPv4 bitwise operations                |
| Static routes         | Structures and arrays                  |
| LPM                   | Bitwise operations                     |
| Interface statistics  | Integer counters                       |
| Explain lookup        | Conditional logic and formatted output |
| Makefile              | GCC                                    |
| Event processing      | File parsing and state updates         |

Nothing in the assignment requires C++ features.

## **3. How we can design the project in C**

I recommend a modular C implementation.

For example, we can define the following structures.

**Interface structure**

```
typedef struct
{
    char name[16];

    uint32_t ip_addr;
    uint32_t subnet_mask;

    int admin_state;
    int oper_state;

    uint64_t rx_packets;
    uint64_t tx_packets;
    uint64_t rx_bytes;
    uint64_t tx_bytes;

} interface_t;
```

**Route structure**

```
typedef enum
{
    ROUTE_CONNECTED,
    ROUTE_STATIC

} route_type_t;


typedef struct
{
    uint32_t network;
    uint32_t netmask;

    uint32_t next_hop;

    char interface_name[16];

    int prefix_length;
    int preference;

    route_type_t type;

    int active;

} route_t;
```

These are preliminary examples, not our finalized data structures. We will establish the exact fields during the design phase.

## **4. C-specific considerations**

There are a few things we should account for.

| Area              | Consideration                                     |
| ----------------- | ------------------------------------------------- |
| Memory management | Allocate and release memory carefully             |
| JSON parsing      | Use a lightweight C JSON library                  |
| String handling   | Validate input lengths and avoid buffer overflows |
| IP conversion     | Use `inet_pton()` and `inet_ntop()`               |
| Data structures   | Choose arrays or linked lists                     |
| Error handling    | Return status codes and handle invalid input      |
| Compilation       | GCC with warnings enabled                         |

For IPv4 operations, Linux provides useful standard networking interfaces through:

```
#include <arpa/inet.h>
#include <stdint.h>
```

We can use these instead of writing unnecessary string-to-IP conversion routines ourselves.

## **5. Proposed C project structure**

I suggest starting with this structure:

```
virtual-router/
│
├── src/
│   ├── main.c
│   ├── cli.c
│   ├── config_parser.c
│   ├── interface_manager.c
│   ├── route_manager.c
│   ├── routing_engine.c
│
├── include/
│   ├── router.h
│   ├── interface.h
│   ├── route.h
│   ├── config_parser.h
│   ├── routing_engine.h
│
├── sample/
│   ├── interfaces.json
│   └── static_routes.json
│
├── tests/
│
├── docs/
│   ├── DESIGN.md
│   └── TEST_PLAN.md
│
├── Makefile
├── README.md
└── AI_USAGE.md
```

We will finalize this after designing the component interactions.

# **6. A few design decisions to establish**

Before moving into the design document, I want to establish three implementation choices.

**1. JSON library**

My recommendation is `cJSON`, a lightweight C JSON parser.

**2. Routing table storage**

My recommendation is a fixed-size array initially, rather than a linked list.

Why?

- Small routing table (6–12 routes in the suggested sample).
- Simple memory management.
- Easy iteration for LPM.
- No need for complex dynamic data structures.

**3. Program execution model**

I recommend a single-command CLI model:

```
./router_demo show-interfaces
./router_demo show-routes
./router_demo explain-lookup 172.16.10.5
```

Each invocation loads the configuration, initializes the router state, performs the requested operation, and exits.

This is simpler than implementing an interactive shell and is fully consistent with the assignment.

## **7. Let's freeze our initial technology choices**

**Programming language**

C

**Compiler**\
GCC

**JSON library**\
cJSON (proposed)

**Data structures**\
C structures + fixed-size arrays (proposed)

**Execution**\
Single-command CLI

**Build**\
Simple Makefile

**Platform**\
Linux user space

**My recommendation:** Proceed with C. There is no need to compromise on any mandatory functionality.

For now, let's keep the scope limited to the mandatory project requirements. We can leave bonus event processing out of the initial architecture or show it as a future extension.

**Next action:** Draft the design document, starting with the system architecture, component responsibilities, component interactions, and a fixed set of sequence diagrams. We will not start implementation until the design and detailed test plan are agreed upon.

### User
few points on previous design decisions

1. `cJSON`   good, we will stick to this.
2. **Routing table storage**  - better to use linked list, cause i would like to think it as generic solution.
3. **Program execution model**   - example cmds given in the assignment, hence we will have seperate options for router-basic cmd -- Explain me each cmd here..

- router-basic      show-routes --input-dir ./sample
- router-basic      show-interfaces --input-dir ./sample
- router-basic      lookup 172.16.10.5 --input-dir ./sample
- router-basic      explain-lookup 172.16.10.5 --input-dir ./sample
- router-basic replay-events --input-dir ./sample&#x20;

### Assistant
Good decisions. Let's update our design choices before moving forward.

## **1. Confirmed design decisions**

| Area                  | Decision                                |
| --------------------- | --------------------------------------- |
| Programming language  | C                                       |
| JSON parser           | `cJSON`                                 |
| Routing table storage | Linked list                             |
| Execution model       | Separate CLI command for each operation |
| Input configuration   | `interfaces.json`, `static_routes.json` |
| Environment           | Linux user space, no root privileges    |
| Routing algorithm     | Longest Prefix Match (LPM)              |

### **Why a linked list for the routing table?**

I agree with your reasoning. A linked list gives us a generic structure rather than tying the design to a fixed-size route array.

For example, each route can be represented as:

```
typedef struct route {
    char prefix[20];
    int prefix_length;
    char interface_name[16];

    uint32_t network_address;
    uint32_t subnet_mask;

    uint32_t next_hop;
    int preference;

    struct route *next;
} route_t;
```

The routing table maintains a pointer to the first route:

```
route_t *routing_table_head = NULL;
```

This gives us flexibility to:

- Add routes dynamically.
- Remove routes when required.
- Traverse all routes for display.
- Compare routes during LPM lookup.

One trade-off: searching a linked list takes O(n) time because we may need to inspect every route. For our small assignment, that is perfectly reasonable. We can keep the implementation simple and focus on correctness.

## **2. Understanding each CLI command**

First, understand the general command structure:

```
router-basic <command> [arguments] --input-dir ./sample
```

- `router-basic`: The executable name of our virtual router.
- `<command>`: The operation we want to perform.
- `[arguments]`: Additional input required by that operation, such as a destination IP.
- `--input-dir ./sample`: Tells the program where to find its configuration files.

Our sample directory will contain:

```
sample/
├── interfaces.json
├── static_routes.json
└── events.json
```

The first two files are required for the basic router operations. `events.json` is used by the bonus event-replay operation.

### **Command 1:&#x20;**`show-routes`

```
router-basic show-routes --input-dir ./sample
```

**Purpose:** Display the router's active routing table.

What happens internally:

1. Read `interfaces.json`.
2. Read `static_routes.json`.
3. Identify interfaces that are operationally available.
4. Derive connected routes from the interface IP addresses and prefixes.
5. Process static routes and validate their next-hop/interface dependencies.
6. Build the active routing table.
7. Print the routes.

For example, suppose the input contains:

- `eth0`: `10.0.0.1/24`
- `eth1`: `192.168.1.1/24`

The router derives:

- `10.0.0.0/24` through `eth0`
- `192.168.1.0/24` through `eth1`

It also processes the static routes from the configuration.

Possible output:

```
DESTINATION       TYPE        NEXT HOP          INTERFACE
----------------------------------------------------------
10.0.0.0/24       CONNECTED   Direct            eth0
192.168.1.0/24    CONNECTED   Direct            eth1
172.16.0.0/16     STATIC      192.168.1.254     eth1
172.16.10.0/24    STATIC      Direct            eth0
```

This command helps demonstrate how connected and static routes are combined into one routing table.

### **Command 2:&#x20;**`show-interfaces`

```
router-basic show-interfaces --input-dir ./sample
```

**Purpose:** Display the router's interface information and statistics.

The program reads `interfaces.json` and displays:

- Interface name.
- Administrative state.
- Operational state.
- Overall interface state (UP/DOWN).
- RX packets and bytes.
- TX packets and bytes.

Example output:

```
INTERFACE   ADMIN   OPER    RX_PACKETS   TX_PACKETS
----------------------------------------------------
eth0        UP      UP      1200         980
eth1        UP      UP      800          650
```

Remember:

- RX means packets/bytes received by the interface.
- TX means packets/bytes transmitted through the interface.
- Admin state represents whether the interface is administratively enabled.
- Oper state represents whether the interface is operationally working.

For our initial implementation, these are read-only counters loaded from the JSON file. We are not actually transmitting or receiving network packets.

### **Command 3:&#x20;**`lookup`

```
router-basic lookup 172.16.10.5 --input-dir ./sample
```

**Purpose:** Given a destination IP, identify the route that the router would select.

This is where the Longest Prefix Match algorithm is used.

Suppose our routing table contains:

```
172.16.0.0/16       via eth1
172.16.10.0/24      via eth0
```

The destination is:

```
172.16.10.5
```

Both routes match this destination:

- `172.16.0.0/16` matches.
- `172.16.10.0/24` also matches.

But `/24` is more specific than `/16`.

Therefore, the router selects:

```
172.16.10.0/24 via eth0
```

Possible output:

```
Destination IP : 172.16.10.5
Matched Route  : 172.16.10.0/24
Route Type     : STATIC
Egress Interface: eth0
Next Hop       : Direct
Lookup Result  : SUCCESS
```

This command gives the lookup result without a detailed explanation of the selection process.

### **Command 4:&#x20;**`explain-lookup`

```
router-basic explain-lookup 172.16.10.5 --input-dir ./sample
```

**Purpose:** Explain how the router arrived at its routing decision.

This command uses the same LPM logic as `lookup`, but provides more information.

For example:

```
Destination IP: 172.16.10.5

Matching Routes:
------------------------------------------------
172.16.0.0/16       STATIC       via eth1
172.16.10.0/24      STATIC       via eth0

Selected Route:
------------------------------------------------
172.16.10.0/24

Reason:
- Both routes match the destination.
- /24 has a longer prefix than /16.
- Therefore, /24 wins according to LPM.

Egress Interface : eth0
Next Hop         : Direct
Lookup Result    : SUCCESS
```

This is particularly important for the assignment because it demonstrates that we understand the routing decision, rather than merely returning a route.

It should also explain failures. For example:

- No matching route exists.
- A static route's next hop is not reachable.
- The required egress interface is down.

The exact failure reason should be reported based on the route validation and lookup results.

**Difference between&#x20;**`lookup`**&#x20;and&#x20;**`explain-lookup`**:**

| `lookup`                | `explain-lookup`                         |
| ----------------------- | ---------------------------------------- |
| Finds the winning route | Finds the winning route                  |
| Displays the result     | Explains the result                      |
| Shows egress interface  | Explains why that interface was selected |
| Concise output          | Detailed output                          |
| Reports success/failure | Reports success/failure and the reason   |

We should implement one common lookup function and reuse it for both commands. Only the output formatting and explanation should differ.

### **Command 5:&#x20;**`replay-events`

```
router-basic replay-events --input-dir ./sample
```

Bonus feature in the assignment

**Purpose:** Replay a sequence of predefined router events from `events.json`.

This demonstrates how the routing table changes when the router's state changes.

For example, the event file might contain:

```
[
    {
        "timestamp": "2026-01-01T10:00:00Z",
        "type": "interface_state",
        "target": "eth1",
        "old_state": "up",
        "new_state": "down"
    },
    {
        "timestamp": "2026-01-01T10:00:10Z",
        "type": "route_remove",
        "target": "172.16.10.0/24",
        "old_state": "present",
        "new_state": "absent"
    }
]
```

The program processes these events in order.

**Event 1: Interface eth1 goes down**

Before:

```
eth1: UP
```

After:

```
eth1: DOWN
```

The connected route through `eth1` is no longer active. Static routes that depend on reaching their next hop through `eth1` may also become inactive.

**Event 2: Static route is removed**

The route `172.16.10.0/24` is removed from the active routing table.

After processing the events, the program should rebuild or update the active routing table and show the resulting state.

Possible output:

```
Replaying events...

[10:00:00] Interface eth1: UP -> DOWN
           Connected route through eth1 deactivated.

[10:00:10] Static route 172.16.10.0/24 removed.

Event replay completed.

Updated Routing Table:
...
```

This command helps demonstrate why a lookup that previously succeeded might fail after an interface or route state change.

For now, we can keep this outside our mandatory implementation and revisit it after the basic commands work.

## **3. How the commands fit into our program**

All five commands share the same configuration-loading and routing-table-building logic.

**Common initialization**

**Read command-line arguments**

Command + input directory

**Load JSON configuration using cJSON**

interfaces.json + static_routes.json

**Build active routing table**

Connected routes + valid static routes

**Execute the requested command**

**show-routes**

Display routes

**show-interfaces**

Display interfaces and counters

**lookup**

Find winning route

**explain-lookup**

Explain route selection

**replay-events**

Process events and update routing state (bonus)

## **4. One important implementation detail: executable name**

The assignment's example commands use `router-basic`, while its Makefile example mentions `./router_demo`. It also explicitly says command and file names are up to us.&#x20;

G8-10 Take Home AI_Round - Candidate Handout.docx



I suggest we use `router-basic` consistently as our executable name:

```
make

./router-basic show-routes --input-dir ./sample
./router-basic show-interfaces --input-dir ./sample
./router-basic lookup 172.16.10.5 --input-dir ./sample
./router-basic explain-lookup 172.16.10.5 --input-dir ./sample
```

That means our Makefile will generate an executable named `router-basic`.

**My recommendation:** Let's freeze these five command definitions in our design document. We will implement the four mandatory commands first and leave `replay-events` for the bonus phase.

Next, we can define the exact component responsibilities and the fixed set of diagrams for the design document—without starting implementation yet.

### User
router_demo looks better naming convention than router-basic to me, we will consistently use this from now on.

before moving to design document, one point on building routing table: Load JSON and build routing table can be done once when running the test for the first time, do you see any potential use of generating it again and again for below 4  cmd use cases ?
```
./router-demo show-routes --input-dir ./sample
./router-demo show-interfaces --input-dir ./sample
./router-demo lookup 172.16.10.5 --input-dir ./sample
./router-demo explain-lookup 172.16.10.5 --input-dir ./sample
```

### Assistant
Agreed. From now on, we will consistently use `router_demo` as the executable name.

Your question about rebuilding the routing table is a good design consideration. There is an important distinction between **program execution** and **router lifetime**.

## **1. What happens with our current CLI execution model?**

Consider these commands:

```
./router_demo show-routes --input-dir ./sample
./router_demo show-interfaces --input-dir ./sample
./router_demo lookup 172.16.10.5 --input-dir ./sample
./router_demo explain-lookup 172.16.10.5 --input-dir ./sample
```

Each command starts a separate process.

For example:

**Process 1**

show-routes

Load JSON → Build routing table → Display routes → Exit

**Process 2**

show-interfaces

Load JSON → Display interfaces → Exit

**Process 3**

lookup

Load JSON → Build routing table → Perform LPM → Exit

**Process 4**

explain-lookup

Load JSON → Build routing table → Perform LPM → Explain → Exit

When a process exits, its allocated memory is released. Therefore, the routing table built by Process 1 cannot simply be reused by Process 3.

## **2. Can we build it only once?**

Yes, but only if we change the execution model.

There are two possible approaches:

### **Approach A: Separate process for every command**

This is the model shown in the assignment examples.

Every command:

1. Loads configuration.
2. Builds the required in-memory data structures.
3. Executes the requested operation.
4. Frees allocated memory and exits.

Advantages:

- Simple implementation.
- No persistent state to manage.
- Always reads the latest configuration files.
- Easy to test individual commands.

Disadvantage:

\- Configuration parsing and routing-table construction are repeated.

For our small configuration files, this overhead should be negligible.

### **Approach B: Persistent router process**

We could start the router once, load the configuration and build the routing table, then accept multiple commands within that running process.

For example:

```
router_demo
```

Then an interactive CLI:

```
router> show-routes
router> show-interfaces
router> lookup 172.16.10.5
router> explain-lookup 172.16.10.5
router> exit
```

Here, the routing table is built once at startup and reused for subsequent commands.

Advantages:

- Configuration is loaded once.
- Routing table is reused.
- More closely resembles a continuously running router.

Disadvantages:

- Requires command-loop handling.
- Must consider when configuration changes.
- Requires explicit memory and state management throughout the process.

This is not necessary for our mandatory assignment scope.

## **3. My recommendation**



Recommended

**Approach A — separate process for every command.**



I recommend keeping the architecture simple and following the command structure given in the assignment.

We should not optimize away a small amount of JSON parsing and route construction when it makes the program easier to understand, test and validate.

One additional design refinement: `show-interfaces` does not need the routing table at all. It only needs the interface configuration.

So our command initialization should be:

| Command         | Load interfaces | Load static routes | Build routing table |
| --------------- | --------------- | ------------------ | ------------------- |
| show-routes     | Yes             | Yes                | Yes                 |
| show-interfaces | Yes             | No                 | No                  |
| lookup          | Yes             | Yes                | Yes                 |
| explain-lookup  | Yes             | Yes                | Yes                 |

This avoids unnecessary work while keeping a common initialization design.

## **4. Design decision to freeze**

I suggest documenting this:

- Each CLI invocation is an independent process.
- Configuration is loaded at the beginning of each invocation.
- The routing table is constructed only for commands that require route information.
- The routing table is maintained in memory using a linked list.
- Memory is released before the command exits.
- Changes to configuration files are picked up by the next invocation.

**One important consequence:** `lookup` and `explain-lookup` will use the same routing-table construction and LPM implementation. They will differ only in how much information they display.

This is the approach I would use for our project.

