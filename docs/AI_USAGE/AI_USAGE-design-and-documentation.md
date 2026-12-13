# Project Conversation Log
> This conversation is about design and design documentation 

### User
Agreed, this makes sense, we will now move to design documentation with following diagrams :

1. Architecture diagram,&#x20;
2. Component diagrams with interactions(different components),
3. Simple sequence diagrams with different components as blocks( fixed number of required flow diagrams)

Suggest better options if any

### Assistant
Your proposed structure is good. I would keep it, with one refinement: **make the component diagram focus on module responsibilities and interactions**, while the architecture diagram shows the overall system structure. This avoids repeating the same information in two diagrams.

For this project, I recommend **6 diagrams in total: 1 architecture diagram, 1 component interaction diagram, and 4 sequence diagrams.**

## **1. Architecture diagram — 1 diagram**

**Purpose:** Show the overall virtual router structure and how the major layers interact.

It should contain:

- CLI layer — accepts user commands.
- Command processor — validates arguments and dispatches commands.
- Configuration parser — reads JSON files.
- Interface manager — maintains interface details and statistics.
- Route manager — generates connected routes and processes static routes.
- Routing engine — performs longest-prefix matching.
- Output/formatter — displays results.

Also show the input files:

- `interfaces.json`
- `static_routes.json`

This is the high-level view, not a detailed function-level diagram.

## **2. Component diagram with interactions — 1 diagram**

**Purpose:** Explain what each software component does and which components communicate with each other.

I suggest these components:

| Component             | Responsibility                                                         |
| --------------------- | ---------------------------------------------------------------------- |
| `main.c`              | Program entry point and lifecycle                                      |
| `cli.c`               | Parse command-line arguments                                           |
| `config_parser.c`     | Parse JSON configuration using cJSON                                   |
| `interface_manager.c` | Store and provide interface information                                |
| `route_manager.c`     | Generate connected routes, validate static routes, build routing table |
| `routing_engine.c`    | Perform LPM and determine the winning route                            |
| `output.c`            | Format command results                                                 |

We should show the important interactions, for example:

- CLI calls the configuration parser.
- Configuration parser provides parsed data to the interface and route managers.
- Route manager obtains interface information and builds the active routing table.
- Routing engine searches the routing table.
- Output component displays the result.

One important design point to show: **the configured static routes and active routing table are logically separate.** A configured static route may be inactive if its next hop is unreachable.

## **3. Sequence diagrams — 4 diagrams**

I recommend fixing the number at four. These cover the mandatory command flows without making the design document unnecessarily large.

**Sequence 1 — Program startup and command dispatch**

Common flow

Show how `main.c` receives arguments, how `cli.c` identifies the command, validates arguments, and dispatches to the appropriate component.

Include the independent process model: every CLI invocation starts, executes its command, releases memory, and exits.

**Sequence 2 — Show interfaces**

Command:

```
./router_demo show-interfaces --input-dir ./sample
```

Show CLI → configuration parser → interface manager → output.

Only `interfaces.json` is required. No routing-table construction is needed.

**Sequence 3 — Build and show routing table**

Command:

```
./router_demo show-routes --input-dir ./sample
```

Show:

- Read interface configuration.
- Derive connected routes.
- Read static routes.
- Validate static routes and resolve next hops.
- Build active routing table.
- Display routes.

**Sequence 4 — Lookup and explain-lookup**

Commands:

```
./router_demo lookup 172.16.10.5 --input-dir ./sample

./router_demo explain-lookup 172.16.10.5 --input-dir ./sample
```

Use one sequence diagram with two output branches.

Both commands use the same route-building and LPM logic. The difference is that `explain-lookup` displays the matching candidates and the reason the winning route was selected.

## **4. Suggested final documentation structure**

I would organize `DESIGN.md` like this:

| Section | Content                                                 |
| ------- | ------------------------------------------------------- |
| 1       | Project overview and scope                              |
| 2       | Design assumptions and constraints                      |
| 3       | Architecture diagram                                    |
| 4       | Component responsibilities                              |
| 5       | Component interaction diagram                           |
| 6       | Sequence diagram 1 — Startup and dispatch               |
| 7       | Sequence diagram 2 — Show interfaces                    |
| 8       | Sequence diagram 3 — Build/show routes                  |
| 9       | Sequence diagram 4 — Lookup/explain-lookup              |
| 10      | Data structures — Interface and Route                   |
| 11      | Routing logic — Connected routes, static routes and LPM |
| 12      | Error handling and validation                           |
| 13      | Future enhancement — Dynamic event processing           |

The handout asks for a design explanation with diagrams and design decisions; it does not prescribe a particular diagram count. This six-diagram structure is our proposed documentation approach.&#x20;

G8-10 Take Home AI_Round - Candidate Handout.docx

G8-10 Take Home AI_Round - Candidate Handout.docx



## **5. What I suggest we do next**

Let's create the diagrams in this order:

1. Architecture diagram.
2. Component interaction diagram.
3. Four sequence diagrams.

For each diagram, we will first agree on the components, interactions, and flow. Then we will create the actual diagram using Mermaid, which can be maintained directly in Markdown.

**One additional suggestion:** Keep the bonus `replay-events` flow out of these four mandatory sequence diagrams for now. We can add a fifth sequence diagram later if we decide to implement event processing.

I recommend we start with the **Architecture Diagram**, discuss its blocks and connections, and finalize it before moving to the component diagram.

### User
agree with the details, lets generate `DESIGN.md`

### Assistant
I’ve prepared the `DESIGN.md` content, including the agreed architecture, component interactions, four sequence diagrams, data structures, routing logic, assumptions, and validation approach.

However, **I couldn't create the downloadable Markdown file** because the data analysis capability is temporarily unavailable. It is estimated to become available again in about 13 hours and 48 minutes, though this is not guaranteed.

The document is therefore still a draft, not a saved or downloadable file. I can provide the complete Markdown content directly in the chat if you want to save it manually in the meantime.

### User
provide the complete content in docx format, 
if not possible then provide a data which can be directly copied to docx

### Assistant
I can provide the complete content directly here in a Word-friendly format. You can copy it into Microsoft Word and save it as `DESIGN.docx`.

The document below follows our agreed design: 1 architecture diagram, 1 component interaction diagram, and 4 sequence diagrams. The diagrams are provided in Mermaid format, so you can also render them using a Mermaid-compatible editor and insert the resulting images into Word.

# **VIRTUAL NETWORK ROUTER**

## **Software Design Document**

Version 1.0 | Initial Design Baseline | Language: C

# **1. Project Overview**

## **1.1 Introduction**

The objective of this project is to implement a small virtual router using C programming in a Linux user-space environment.

The application simulates basic router functionality using configured network interfaces, connected routes, and static routes.

The router reads configuration information from local JSON files, constructs an active routing table, and provides command-line operations to inspect interfaces, display routes, and perform destination IP lookups.

The application does not perform actual packet forwarding or interact with physical network interfaces. It focuses on simulating routing decisions and explaining how a router selects the appropriate route.

## **1.2 Project Scope**

### **Mandatory Requirements**

The project will implement the following functionality:

1. Read interface configuration from `interfaces.json`.
2. Read static route configuration from `static_routes.json`.
3. Derive connected routes from interface IP addresses and subnet prefixes.
4. Validate configured static routes.
5. Build an active routing table containing connected and static routes.
6. Display interface states and basic RX/TX statistics.
7. Perform IPv4 Longest Prefix Match (LPM).
8. Provide an `explain-lookup` command to explain route selection and lookup failures.

### **Out of Scope**

The following functionality is not part of the mandatory implementation:

- Actual packet forwarding.
- Physical network interface access.
- Kernel modules or privileged networking APIs.
- Dynamic routing protocols such as OSPF and BGP.
- IPv6 support.
- Multiple routing tables.
- DPDK and hugepages.

### **Future Enhancement**

Dynamic event processing is considered a bonus feature and will be evaluated after completing the mandatory functionality.

Possible events include:

- Interface UP/DOWN.
- Static route addition.
- Static route removal.
- Static next-hop reachability changes.
- Interface counter updates.

# **2. Design Decisions and Assumptions**

The following design decisions will be used for the initial implementation.

| Parameter                    | Design decision                                                       |
| ---------------------------- | --------------------------------------------------------------------- |
| Programming language         | C                                                                     |
| JSON parser                  | cJSON                                                                 |
| Operating environment        | Linux user space                                                      |
| Compiler                     | GCC / Clang                                                           |
| Build system                 | Makefile                                                              |
| Routing table storage        | Linked list                                                           |
| Address family               | IPv4 only                                                             |
| Routing tables               | Single routing table                                                  |
| Execution model              | Independent process per CLI command                                   |
| Packet forwarding            | Not implemented                                                       |
| Connected route eligibility  | Administrative and operational states must both be UP                 |
| Static route using next hop  | Next hop must be reachable through an active connected route          |
| Static route using interface | Specified interface must exist and be UP                              |
| Route selection              | Longest Prefix Match                                                  |
| Equal-prefix tie-break       | Lower numerical preference wins, when preference values are available |

**Note:** The equal-prefix preference rule is an implementation assumption. The assignment does not explicitly define the tie-breaking behavior.

## **2.1 Process and Configuration Lifecycle**

The application will use an independent process model.

Every CLI command starts a new instance of the executable, loads the required configuration files, performs the requested operation, releases allocated memory, and exits.

There is no persistent daemon or shared in-memory routing table between command invocations.

Configuration changes will be reflected when the next command is executed.

### **Configuration loading requirements**

| Command         | interfaces.json | static_routes.json | Build routing table |
| --------------- | --------------- | ------------------ | ------------------- |
| show-interfaces | Yes             | No                 | No                  |
| show-routes     | Yes             | Yes                | Yes                 |
| lookup          | Yes             | Yes                | Yes                 |
| explain-lookup  | Yes             | Yes                | Yes                 |

The `show-interfaces` command does not require static route configuration or routing-table construction.

# **3. System Architecture**

## **3.1 Architecture Diagram**

The application is divided into different logical components responsible for command handling, configuration parsing, interface management, route management, routing decisions, and output formatting.

**Architecture diagram:**

\#chatgpt-mermaid-\_r_70o\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_70o\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70o\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70o\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_70o\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_70o\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_70o\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_70o\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_70o\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_70o\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70o\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70o\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;}#chatgpt-mermaid-\_r_70o\_ p{margin:0;}#chatgpt-mermaid-\_r_70o\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_70o\_ .label text,#chatgpt-mermaid-\_r_70o\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ .node rect,#chatgpt-mermaid-\_r_70o\_ .node circle,#chatgpt-mermaid-\_r_70o\_ .node ellipse,#chatgpt-mermaid-\_r_70o\_ .node polygon,#chatgpt-mermaid-\_r_70o\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .rough-node .label text,#chatgpt-mermaid-\_r_70o\_ .node .label text,#chatgpt-mermaid-\_r_70o\_ .image-shape .label,#chatgpt-mermaid-\_r_70o\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_70o\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .rough-node .label,#chatgpt-mermaid-\_r_70o\_ .node .label,#chatgpt-mermaid-\_r_70o\_ .image-shape .label,#chatgpt-mermaid-\_r_70o\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_70o\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_70o\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70o\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70o\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_70o\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_70o\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70o\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70o\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_70o\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_70o\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70o\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_70o\_ .icon-shape,#chatgpt-mermaid-\_r_70o\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_70o\_ .icon-shape p,#chatgpt-mermaid-\_r_70o\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_70o\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_70o\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70o\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_70o\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_70o\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_70o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_70o\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_70o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_70o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70o\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_70o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70o\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_70o\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_70o\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_70o\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_70o\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .node rect,#chatgpt-mermaid-\_r_70o\_ .node circle,#chatgpt-mermaid-\_r_70o\_ .node ellipse,#chatgpt-mermaid-\_r_70o\_ .node polygon,#chatgpt-mermaid-\_r_70o\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_70o\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_70o\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2,2;}#chatgpt-mermaid-\_r_70o\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_70o\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70o\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";}User / TerminalCLI LayerCommand ProcessorConfiguration Parser - cJSONInterface ManagerRoute ManagerRouting Engine - LPMOutput Formatterinterfaces.jsonstatic_routes.jsonCommand and argumentsLoad requested configurationInterface dataStatic route dataInterface state and prefixesActive routing tableShow interfacesShow routesLookup destinationCLI output

## **3.2 Architecture Components**

### **CLI Layer**

Responsible for accepting commands and arguments from the terminal.

Supported commands:

- `show-interfaces`
- `show-routes`
- `lookup`
- `explain-lookup`

### **Command Processor**

Responsible for validating command syntax and dispatching the requested operation to the appropriate component.

### **Configuration Parser**

Reads and parses the JSON configuration files using the cJSON library.

### **Interface Manager**

Maintains interface information, including:

- Interface name.
- IP address and prefix.
- Administrative state.
- Operational state.
- RX packet and byte counters.
- TX packet and byte counters.

### **Route Manager**

Responsible for:

- Deriving connected routes.
- Processing static routes.
- Validating static route configuration.
- Resolving static route next hops.
- Building the active routing table.

### **Routing Engine**

Responsible for:

- Matching destination IP addresses against route prefixes.
- Identifying matching routes.
- Selecting the winning route using LPM.
- Returning lookup results.

### **Output Formatter**

Responsible for displaying interface information, routing tables, lookup results, and lookup explanations.

# **4. Component Design and Interactions**

## **4.1 Software Components**

The implementation will be divided into small C modules.

| Module                | Responsibility                                                             |
| --------------------- | -------------------------------------------------------------------------- |
| `main.c`              | Program entry point and command lifecycle                                  |
| `cli.c`               | Parse and validate command-line arguments                                  |
| `config_parser.c`     | Parse JSON configuration using cJSON                                       |
| `interface_manager.c` | Maintain interface records and provide interface information               |
| `route_manager.c`     | Generate connected routes, validate static routes, and build routing table |
| `routing_engine.c`    | Perform LPM and select the best route                                      |
| `output.c`            | Format and display command results                                         |

The module boundaries are logical. Closely related functions may be placed together if that keeps the implementation simple.

## **4.2 Component Interaction Diagram**

\#chatgpt-mermaid-\_r_70p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_70p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_70p\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_70p\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_70p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_70p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_70p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_70p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_70p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;}#chatgpt-mermaid-\_r_70p\_ p{margin:0;}#chatgpt-mermaid-\_r_70p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_70p\_ .label text,#chatgpt-mermaid-\_r_70p\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .node rect,#chatgpt-mermaid-\_r_70p\_ .node circle,#chatgpt-mermaid-\_r_70p\_ .node ellipse,#chatgpt-mermaid-\_r_70p\_ .node polygon,#chatgpt-mermaid-\_r_70p\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .rough-node .label text,#chatgpt-mermaid-\_r_70p\_ .node .label text,#chatgpt-mermaid-\_r_70p\_ .image-shape .label,#chatgpt-mermaid-\_r_70p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_70p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .rough-node .label,#chatgpt-mermaid-\_r_70p\_ .node .label,#chatgpt-mermaid-\_r_70p\_ .image-shape .label,#chatgpt-mermaid-\_r_70p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_70p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_70p\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_70p\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_70p\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70p\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_70p\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_70p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_70p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_70p\_ .icon-shape,#chatgpt-mermaid-\_r_70p\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_70p\_ .icon-shape p,#chatgpt-mermaid-\_r_70p\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_70p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_70p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_70p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_70p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_70p\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_70p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_70p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_70p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_70p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_70p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_70p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .node rect,#chatgpt-mermaid-\_r_70p\_ .node circle,#chatgpt-mermaid-\_r_70p\_ .node ellipse,#chatgpt-mermaid-\_r_70p\_ .node polygon,#chatgpt-mermaid-\_r_70p\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_70p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_70p\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2,2;}#chatgpt-mermaid-\_r_70p\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_70p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_70p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";}main.ccli.cconfig_parser.cinterface_manager.croute_manager.crouting_engine.coutput.cinterfaces.jsonstatic_routes.jsonRequest parsed dataInterface recordsStatic route recordsInterface lookup and stateActive route listLookup destinationDisplay interfacesDisplay routes

## **4.3 Detailed Component Responsibilities**

### **A. main.c**

- Acts as the program entry point.
- Initializes the application.
- Receives command-line arguments.
- Calls the CLI parser.
- Dispatches the requested operation.
- Releases allocated memory before exiting.

### **B. cli.c**

- Parses command-line arguments.
- Identifies the requested command.
- Validates command-specific arguments.
- Validates the input directory.
- Returns the parsed command information to the main program.

### **C. config_parser.c**

- Opens the required JSON files.
- Parses JSON using cJSON.
- Validates required fields and data types.
- Converts JSON information into internal C structures.
- Reports configuration parsing errors.

### **D. interface_manager.c**

- Maintains interface records.
- Provides interface lookup by name.
- Checks administrative and operational states.
- Provides interface statistics.
- Determines whether an interface is eligible for route use.

### **E. route_manager.c**

- Derives connected network prefixes from interface IP prefixes.
- Processes configured static routes.
- Validates static route information.
- Resolves next-hop IP addresses.
- Validates egress interfaces.
- Maintains the active routing table using a linked list.

Configured static routes and active routes will be treated as logically separate information.

A static route may remain configured even if its next hop becomes unreachable. However, it must not be considered active for lookup.

### **F. routing_engine.c**

- Receives the destination IPv4 address.
- Checks the destination against active route prefixes.
- Identifies all matching routes.
- Selects the route with the longest prefix.
- Applies the equal-prefix preference assumption if necessary.
- Returns the lookup result.

The same routing engine will be used by both `lookup` and `explain-lookup`.

### **G. output.c**

- Formats interface information.
- Displays routing-table entries.
- Displays lookup results.
- Displays matching routes and route-selection explanations.
- Displays appropriate error messages.

# **5. Data Structures**

The application will use C structures to represent interfaces and routes.

The routing table will be maintained as a linked list.

## **5.1 Interface Structure**

An interface record represents one simulated router interface.

| Field                | Description                         |
| -------------------- | ----------------------------------- |
| Interface name       | Name of the interface, such as eth0 |
| IP address           | Interface IPv4 address              |
| Prefix length        | CIDR prefix length                  |
| Administrative state | UP or DOWN                          |
| Operational state    | UP or DOWN                          |
| RX packets           | Received packet count               |
| RX bytes             | Received byte count                 |
| TX packets           | Transmitted packet count            |
| TX bytes             | Transmitted byte count              |

## **5.2 Route Structure**

A route record represents a connected or static route.

| Field            | Description                              |
| ---------------- | ---------------------------------------- |
| Network address  | Destination network address              |
| Prefix length    | CIDR prefix length                       |
| Route type       | Connected or Static                      |
| Next-hop IP      | Optional next-hop address                |
| Egress interface | Outgoing interface                       |
| Preference       | Optional route preference                |
| Active state     | Whether the route is eligible for lookup |
| Next pointer     | Pointer to the next linked-list entry    |

The active routing table will contain only usable routes.

# **6. Routing Logic**

## **6.1 Connected Route Derivation**

A connected route is automatically derived from an interface IP address and its subnet prefix.

Example:

```
Interface : eth0
IP Prefix : 10.0.0.1/24
```

The subnet mask is applied to the interface IP address to calculate the network address.

```
Connected Route : 10.0.0.0/24
Egress Interface: eth0
```

A connected route is considered active only when both administrative and operational interface states are UP.

## **6.2 Static Route Validation**

The static route configuration supports two forms.

### **Next-hop IP address**

Example:

```
{
    "prefix": "172.16.0.0/16",
    "next_hop_ip": "192.168.1.254",
    "preference": 10
}
```

The next-hop address must be reachable through an active connected route.

The connected route used to reach the next hop determines the egress interface.

### **Egress interface**

Example:

```
{
    "prefix": "172.16.10.0/24",
    "egress_interface": "eth0",
    "preference": 20
}
```

The specified interface must exist and be UP.

If the interface does not exist or is DOWN, the static route will not be added to the active routing table.

## **6.3 Longest Prefix Match**

Longest Prefix Match is the primary route-selection mechanism.

A route matches a destination IP address when:

```
(destination_ip & subnet_mask) == network_address
```

If multiple routes match, the route with the greatest prefix length is selected.

### **Example**

Consider the following routes:

| Route          | Prefix Length |
| -------------- | ------------- |
| 172.16.0.0/16  | 16            |
| 172.16.10.0/24 | 24            |

Destination:

```
172.16.10.5
```

Both routes match the destination.

However:

```
/24 is more specific than /16
```

Therefore, the winning route is:

```
172.16.10.0/24
```

### **Equal Prefix Length**

If multiple matching routes have the same prefix length, the implementation will use the lower numerical preference value when preference values are available.

Preference will never override a longer prefix match.

### **No Route Found**

If no active route matches the destination, the lookup result will be:

```
NO ROUTE FOUND
```

The `explain-lookup` command will provide the reason.

## **6.4 IPv4 Address Handling**

The following approach will be used:

- Parse IPv4 addresses using `inet_pton()`.
- Maintain consistent byte ordering for address and mask operations.
- Validate prefix lengths from `/0` to `/32`.
- Handle `/0` and `/32` explicitly while constructing subnet masks.
- Reject invalid IP addresses and malformed prefixes.
- Report meaningful validation errors.

# **7. CLI Command Sequence Diagrams**

Four sequence diagrams are included to describe the mandatory command execution flows.

Each command represents an independent program invocation.

## **7.1 Sequence Diagram 1 — Program Startup and Command Dispatch**

**Purpose:** Explain the common application startup and command-dispatch flow.

Command Handlercli.cmain.cCommand Handlercli.cmain.c#chatgpt-mermaid-\_r_720\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_720\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_720\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_720\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_720\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_720\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_720\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_720\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_720\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_720\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_720\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_720\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_720\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_720\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;}#chatgpt-mermaid-\_r_720\_ p{margin:0;}#chatgpt-mermaid-\_r_720\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_720\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_720\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_720\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_720\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_720\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_720\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_720\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_720\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_720\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_720\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_720\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_720\_ .labelText,#chatgpt-mermaid-\_r_720\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_720\_ .loopText,#chatgpt-mermaid-\_r_720\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_720\_ .sectionTitle,#chatgpt-mermaid-\_r_720\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_720\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_720\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_720\_ .noteText,#chatgpt-mermaid-\_r_720\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_720\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_720\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_720\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_720\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_720\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_720\_ .actor-man circle,#chatgpt-mermaid-\_r_720\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_720\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_720\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_720\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_720\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_720\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_720\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_720\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_720\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_720\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";}UserExecute router_demo with argumentsParse argc / argvValidate command and optionsParsed command and input directoryDispatch requested operationOperation result / statusRelease allocated resourcesExit statusUser

### **Flow Description**

1. The user executes the `router_demo` application with a command.
2. `main.c` receives the command-line arguments.
3. `cli.c` parses and validates the command.
4. The parsed command is returned to the main program.
5. The main program dispatches the requested operation.
6. The operation returns its status.
7. Allocated memory is released.
8. The application exits.

## **7.2 Sequence Diagram 2 — Show Interfaces**

**Command:**

```
./router_demo show-interfaces --input-dir ./sample
```

**Purpose:** Display interface information and RX/TX statistics.

This command requires only `interfaces.json`.

output.cinterface_manager.cconfig_parser.ccli.cmain.coutput.cinterface_manager.cconfig_parser.ccli.cmain.c#chatgpt-mermaid-\_r_726\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_726\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_726\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_726\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_726\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_726\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_726\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_726\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_726\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_726\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_726\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_726\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_726\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_726\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;}#chatgpt-mermaid-\_r_726\_ p{margin:0;}#chatgpt-mermaid-\_r_726\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_726\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_726\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_726\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_726\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_726\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_726\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_726\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_726\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_726\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_726\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_726\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_726\_ .labelText,#chatgpt-mermaid-\_r_726\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_726\_ .loopText,#chatgpt-mermaid-\_r_726\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_726\_ .sectionTitle,#chatgpt-mermaid-\_r_726\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_726\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_726\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_726\_ .noteText,#chatgpt-mermaid-\_r_726\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_726\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_726\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_726\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_726\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_726\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_726\_ .actor-man circle,#chatgpt-mermaid-\_r_726\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_726\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_726\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_726\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_726\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_726\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_726\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_726\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_726\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_726\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";}Usershow-interfaces --input-dir ./sampleParse and validate argumentsCommand and input directoryLoad interfaces.jsonParse and validate JSONInterface recordsInitialize interface recordsRequest interface list and countersInterface informationFormat interface informationInterface state and RX/TX statisticsFree memory and exitUser

### **Flow Description**

1. The user executes `show-interfaces`.
2. The CLI parser validates the command and input directory.
3. The configuration parser reads `interfaces.json`.
4. JSON data is validated and converted into interface records.
5. The interface manager initializes the interface information.
6. The output component formats the interface details.
7. Interface states and statistics are displayed.
8. Allocated memory is released.

No static route configuration or routing-table construction is required.

## **7.3 Sequence Diagram 3 — Build and Show Routing Table**

**Command:**

```
./router_demo show-routes --input-dir ./sample
```

**Purpose:** Build the active routing table and display connected and static routes.

output.croute_manager.cinterface_manager.cconfig_parser.cmain.coutput.croute_manager.cinterface_manager.cconfig_parser.cmain.c#chatgpt-mermaid-\_r_72c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_72c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_72c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_72c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_72c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_72c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_72c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_72c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_72c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_72c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_72c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_72c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_72c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_72c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;}#chatgpt-mermaid-\_r_72c\_ p{margin:0;}#chatgpt-mermaid-\_r_72c\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_72c\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72c\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_72c\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_72c\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72c\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72c\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72c\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_72c\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72c\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72c\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72c\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_72c\_ .labelText,#chatgpt-mermaid-\_r_72c\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72c\_ .loopText,#chatgpt-mermaid-\_r_72c\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72c\_ .sectionTitle,#chatgpt-mermaid-\_r_72c\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72c\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_72c\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_72c\_ .noteText,#chatgpt-mermaid-\_r_72c\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_72c\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_72c\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_72c\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_72c\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_72c\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_72c\_ .actor-man circle,#chatgpt-mermaid-\_r_72c\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_72c\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_72c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_72c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_72c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_72c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_72c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_72c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";}Usershow-routes --input-dir ./sampleLoad interfaces.jsonParsed interface recordsLoad static_routes.jsonParsed static route recordsInitialize interfacesGenerate connected routesCheck interface state and prefixInterface detailsDerive network prefixesValidate and process static routesResolve next hop / validate egress interfaceReachability and interface statusBuild active routing tableActive route listFormat routing tableDisplay connected and active static routesFree memory and exitUser

### **Flow Description**

1. The user executes `show-routes`.
2. The configuration parser reads `interfaces.json`.
3. The interface records are initialized.
4. The configuration parser reads `static_routes.json`.
5. The route manager derives connected routes from interface IP prefixes.
6. The route manager processes configured static routes.
7. Static next-hop addresses are validated against active connected networks.
8. Explicit egress interfaces are validated.
9. Usable connected and static routes are added to the active routing table.
10. The routing table is displayed.
11. Allocated memory is released.

## **7.4 Sequence Diagram 4 — Lookup and Explain-Lookup**

**Commands:**

```
./router_demo lookup 172.16.10.5 --input-dir ./sample

./router_demo explain-lookup 172.16.10.5 --input-dir ./sample
```

**Purpose:** Perform a destination lookup and explain route selection.

Both commands use the same configuration-loading, routing-table construction, and LPM implementation.

The difference is in the amount of information displayed.

output.crouting_engine.croute_manager.cinterface_manager.cconfig_parser.ccli.cmain.coutput.crouting_engine.croute_manager.cinterface_manager.cconfig_parser.ccli.cmain.c#chatgpt-mermaid-\_r_72i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_72i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_72i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_72i\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_72i\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_72i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_72i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_72i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_72i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_72i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_72i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_72i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_72i\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_72i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";font-size:16px;}#chatgpt-mermaid-\_r_72i\_ p{margin:0;}#chatgpt-mermaid-\_r_72i\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_72i\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72i\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_72i\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_72i\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72i\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72i\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72i\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_72i\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72i\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_72i\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72i\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_72i\_ .labelText,#chatgpt-mermaid-\_r_72i\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72i\_ .loopText,#chatgpt-mermaid-\_r_72i\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72i\_ .sectionTitle,#chatgpt-mermaid-\_r_72i\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_72i\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_72i\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_72i\_ .noteText,#chatgpt-mermaid-\_r_72i\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_72i\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_72i\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_72i\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_72i\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_72i\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_72i\_ .actor-man circle,#chatgpt-mermaid-\_r_72i\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_72i\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_72i\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_72i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_72i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_72i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_72i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_72i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_72i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,"Segoe UI",Helvetica,"Apple Color Emoji",Arial,sans-serif,"Segoe UI Emoji","Segoe UI Symbol";}alt[Command is lookup][Command is explain-lookup]Userlookup / explain-lookup destinationParse command and destination IPValidated command and IPv4 addressLoad interfaces.json and static_routes.jsonParsed configurationInitialize interfacesBuild active routing tableCheck interface and next-hop reachabilityInterface status and detailsActive route listLookup destination in active routesFind all matching prefixesSelect longest prefix matchLookup result and matching candidatesFormat concise lookup resultWinning route and egress informationFormat candidates and selection explanationMatched routes, winning reason, egress or failure reasonFree memory and exitUser

### **Flow Description**

1. The user executes either `lookup` or `explain-lookup`.
2. The CLI parser validates the destination IPv4 address.
3. Both configuration files are loaded.
4. Interface information is initialized.
5. The route manager builds the active routing table.
6. The routing engine receives the destination IP.
7. All active matching routes are identified.
8. The longest matching prefix is selected.
9. The lookup result is returned to the main program.
10. For `lookup`, only the winning route and egress information are displayed.
11. For `explain-lookup`, matching routes, selection reasoning, and failure details are displayed.
12. Allocated memory is released.

# **8. Error Handling**

The application should report meaningful errors and avoid continuing with invalid or incomplete configuration.

The following error conditions will be considered:

| Error condition          | Expected behavior                      |
| ------------------------ | -------------------------------------- |
| Invalid CLI command      | Display usage information              |
| Missing input directory  | Report invalid or missing directory    |
| Missing JSON file        | Report configuration file error        |
| Malformed JSON           | Report parsing error                   |
| Missing required fields  | Report invalid configuration           |
| Invalid interface IP     | Reject invalid interface configuration |
| Invalid prefix length    | Reject invalid prefix                  |
| Unknown egress interface | Mark static route unusable             |
| Egress interface DOWN    | Mark static route unusable             |
| Unreachable next hop     | Mark static route unusable             |
| Invalid destination IP   | Report invalid lookup input            |
| No matching route        | Display `NO ROUTE FOUND`               |

Configuration parsing failures should prevent the application from using partial or unreliable configuration data.

A static route validation failure should prevent that route from being included in the active routing table.

# **9. Build and Execution Interface**

The project will provide a simple Makefile and a user-space executable named `router_demo`.

### **Build**

```
make
```

### **Show Interfaces**

```
./router_demo show-interfaces --input-dir ./sample
```

### **Show Routes**

```
./router_demo show-routes --input-dir ./sample
```

### **Lookup**

```
./router_demo lookup 172.16.10.5 --input-dir ./sample
```

### **Explain Lookup**

```
./router_demo explain-lookup 172.16.10.5 --input-dir ./sample
```

The exact compiler flags and cJSON dependency setup will be documented in the README after the build layout is finalized.

# **10. Testing and Validation Approach**

Test cases will be prepared before implementation and executed as the corresponding components become available.

The initial test plan will cover the following areas:

| Test ID | Test scenario                      | Expected result                         |
| ------- | ---------------------------------- | --------------------------------------- |
| TC01    | Valid interface JSON               | Interface records loaded successfully   |
| TC02    | Invalid interface JSON             | Meaningful parsing error                |
| TC03    | Interface statistics               | Correct RX/TX counters displayed        |
| TC04    | Connected route derivation         | Correct network prefix derived          |
| TC05    | Static route with next hop         | Route active when next hop is reachable |
| TC06    | Static route with egress interface | Route active when interface is UP       |
| TC07    | Unreachable static next hop        | Route not included in active table      |
| TC08    | Egress interface DOWN              | Route not included in active table      |
| TC09    | Connected route lookup             | Correct connected route selected        |
| TC10    | Static route lookup                | Correct static route selected           |
| TC11    | Multiple matching prefixes         | Longest prefix selected                 |
| TC12    | No matching route                  | `NO ROUTE FOUND` displayed              |
| TC13    | Equal-prefix candidates            | Documented preference rule applied      |
| TC14    | Invalid destination IP             | Invalid input error displayed           |
| TC15    | Invalid CIDR prefix                | Configuration validation error          |
| TC16    | `/0` prefix                        | Correct mask and matching behavior      |
| TC17    | `/32` prefix                       | Exact host matching behavior            |

For each test, the following information will be recorded:

- Test input.
- Expected result.
- Actual result.
- Pass/fail status.
- Defects identified.
- Corrective changes made.

The test plan may be extended if implementation or debugging identifies additional cases that need validation.

# **11. Future Enhancement — Dynamic Event Processing**

Dynamic event processing is considered a bonus feature and is excluded from the initial mandatory implementation.

If implemented, an event manager can process mocked events from an `events.json` file.

Possible event categories:

| Event                       | Expected behavior                    |
| --------------------------- | ------------------------------------ |
| Interface UP/DOWN           | Update interface state               |
| Static route addition       | Add configured static route          |
| Static route removal        | Remove configured static route       |
| Static next-hop unreachable | Make dependent static route inactive |
| Interface counter update    | Update packet and byte counters      |

Whenever a relevant event changes the router state, the route manager must update or rebuild the active routing table.

Subsequent lookups must reflect the updated interface and route state.

A separate sequence diagram and test cases will be added if this feature is taken forward.

# **12. Conclusion**

This document describes the proposed design for a small virtual router implemented in C.

The design uses independent components for command processing, JSON configuration parsing, interface management, route management, routing decisions, and output formatting.

The implementation will focus first on the mandatory requirements:

- Interface configuration and statistics.
- Connected route generation.
- Static route validation.
- Active routing-table construction.
- Longest Prefix Match.
- Lookup and explain-lookup commands.

The design emphasizes simple module boundaries, clear routing behavior, meaningful error handling, and testability.

Dynamic event processing will be considered only after the mandatory functionality is implemented and validated.

**Document Status:** Initial Design Baseline

**Next Project Phase:** Prepare and review the detailed test cases before starting implementation.

## **How to put the diagrams into Word**

1. Copy the complete document above into Microsoft Word.
2. Use **Heading 1** for main sections and **Heading 2** for subsections.
3. Keep the Mermaid code blocks as text initially.
4. To render each diagram, copy its Mermaid code into [Mermaid Live Editor](https://mermaid.live/?utm_source=chatgpt.com).
5. Export each rendered diagram as PNG or SVG.
6. Replace the corresponding code block in Word with the exported diagram.
7. Save the document as `DESIGN.docx`.

**Important:** This is our initial design baseline. We should review and approve the document before treating it as final or beginning implementation.

### User
can you generate downloadable docx file

### Assistant
I’m unable to generate the downloadable `DESIGN.docx` right now because **data analysis is temporarily unavailable**. The estimated time until it becomes available again is about **13 hours 39 minutes** (this is an estimate, not a guarantee).

The DOCX has **not been created**, so I can’t provide a working download link yet.

The agreed design content and decisions are available in our conversation. Once file generation is available, I can turn them into a formatted Word document with headings, tables, and diagram source blocks.

### User 
Refer to AI_USAGE-design-and-documentation.md and generate design.docx

### Assistant
```python
import os
import docx
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn
import matplotlib.pyplot as plt
import matplotlib.patches as patches

# Ensure output directory
os.makedirs("diagrams", exist_ok=True)

# Helper to draw clean architectural/component/sequence diagrams with Matplotlib
def save_fig(fig, path):
    fig.savefig(path, dpi=220, bbox_inches='tight', facecolor='white', edgecolor='none')
    plt.close(fig)

# 1. Architecture Diagram
def make_arch_diagram():
    fig, ax = plt.subplots(figsize=(10, 6.2))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 6.2)
    ax.axis('off')

    # Styles
    box_blue = dict(boxstyle="round,pad=0.35,rounding_size=0.15", facecolor="#E8F1FA", edgecolor="#1F4E79", linewidth=1.5)
    box_slate = dict(boxstyle="round,pad=0.35,rounding_size=0.15", facecolor="#F2F4F8", edgecolor="#4A607A", linewidth=1.5)
    box_green = dict(boxstyle="round,pad=0.35,rounding_size=0.15", facecolor="#EBF7EE", edgecolor="#2E7D32", linewidth=1.5)
    box_amber = dict(boxstyle="round,pad=0.3,rounding_size=0.12", facecolor="#FFF8E7", edgecolor="#B26A00", linewidth=1.5)

    def draw_box(x, y, w, h, title, sub="", style=box_blue):
        ax.text(x + w/2, y + h/2 + (0.12 if sub else 0), title, ha='center', va='center', fontsize=10, fontweight='bold', color='#102A43', bbox=style)
        if sub:
            ax.text(x + w/2, y + h/2 - 0.22, sub, ha='center', va='center', fontsize=8, color='#334E68')

    # Draw cleaner boxes using FancyBboxPatch
    def rect_box(x, y, w, h, title, sub="", fc="#E8F1FA", ec="#1F4E79"):
        p = patches.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.05,rounding_size=0.12", facecolor=fc, edgecolor=ec, linewidth=1.5)
        ax.add_patch(p)
        if sub:
            ax.text(x + w/2, y + h*0.62, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')
            ax.text(x + w/2, y + h*0.30, sub, ha='center', va='center', fontsize=7.8, color='#334E68')
        else:
            ax.text(x + w/2, y + h/2, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')

    def arrow(x1, y1, x2, y2, label="", lx=0, ly=0):
        ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                    arrowprops=dict(arrowstyle="-|>", color="#486581", lw=1.4, shrinkA=2, shrinkB=2))
        if label:
            ax.text((x1+x2)/2 + lx, (y1+y2)/2 + ly, label, ha='center', va='center', fontsize=7.5, color='#243B53',
                    bbox=dict(boxstyle="round,pad=0.15", facecolor="white", edgecolor="none", alpha=0.85))

    ax.text(5, 5.95, "Virtual Network Router — High-Level System Architecture", ha='center', va='center', fontsize=12, fontweight='bold', color='#102A43')

    # Top row: User -> CLI -> Command Processor -> Output
    rect_box(0.3, 4.7, 1.7, 0.75, "User / Terminal", "CLI Invocation", fc="#F0F4F8", ec="#486581")
    rect_box(2.6, 4.7, 1.9, 0.75, "CLI Layer", "Arg Parsing", fc="#E8F1FA", ec="#1F4E79")
    rect_box(5.1, 4.7, 2.2, 0.75, "Command Processor", "Validation & Dispatch", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.9, 4.7, 1.8, 0.75, "Output Formatter", "CLI Display", fc="#EBF7EE", ec="#2E7D32")

    # Middle row: Config Parser & Input Files
    rect_box(0.3, 2.6, 1.7, 0.65, "interfaces.json", "Input Config", fc="#FFF8E7", ec="#B26A00")
    rect_box(0.3, 1.6, 1.7, 0.65, "static_routes.json", "Input Config", fc="#FFF8E7", ec="#B26A00")
    rect_box(2.6, 2.1, 2.1, 0.85, "Configuration Parser", "cJSON Reader", fc="#E8F1FA", ec="#1F4E79")

    # Right/Lower core managers
    rect_box(5.3, 2.7, 2.1, 0.85, "Interface Manager", "State & RX/TX Stats", fc="#E8F1FA", ec="#1F4E79")
    rect_box(5.3, 1.2, 2.1, 0.85, "Route Manager", "Connected & Static", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.9, 1.95, 1.8, 0.9, "Routing Engine", "IPv4 LPM Lookup", fc="#E8F1FA", ec="#1F4E79")

    # Arrows
    arrow(2.0, 5.08, 2.6, 5.08, "args", 0, 0.16)
    arrow(4.5, 5.08, 5.1, 5.08, "parsed", 0, 0.16)
    arrow(7.3, 5.08, 7.9, 5.08, "results", 0, 0.16)
    arrow(8.8, 5.45, 1.15, 5.45, "", 0, 0) # loop back concept via note
    ax.annotate("", xy=(1.15, 5.48), xytext=(8.8, 5.48),
                arrowprops=dict(arrowstyle="-|>", color="#2E7D32", lw=1.2, connectionstyle="arc3,rad=-0.12"))
    ax.text(5.0, 5.68, "Formatted CLI Output", ha='center', va='center', fontsize=7.5, color='#2E7D32')

    arrow(2.0, 2.92, 2.6, 2.65, "read", -0.05, 0.14)
    arrow(2.0, 1.92, 2.6, 2.35, "read", -0.05, -0.14)

    arrow(5.6, 4.7, 4.1, 2.95, "load config", -0.45, 0.05)
    arrow(4.7, 2.7, 5.3, 3.05, "ifaces", -0.05, 0.15)
    arrow(4.7, 2.3, 5.3, 1.75, "routes", -0.05, -0.15)

    arrow(6.35, 2.7, 6.35, 2.05, "state/prefixes", 0.55, 0)
    arrow(7.4, 1.65, 7.9, 2.2, "active table", 0.1, -0.18)
    arrow(6.7, 4.7, 8.5, 2.85, "lookup", 0.4, 0.1)
    arrow(8.8, 2.85, 8.8, 4.7, "match", 0.3, 0)
    arrow(6.6, 3.55, 8.1, 4.7, "show-ifaces", -0.35, 0.12)
    arrow(7.1, 2.05, 8.3, 4.7, "show-routes", 0.35, -0.15)

    save_fig(fig, "diagrams/arch_diagram.png")

# 2. Component Interaction Diagram
def make_comp_diagram():
    fig, ax = plt.subplots(figsize=(10, 6.0))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 6.0)
    ax.axis('off')

    def rect_box(x, y, w, h, title, sub="", fc="#E8F1FA", ec="#1F4E79"):
        p = patches.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.05,rounding_size=0.12", facecolor=fc, edgecolor=ec, linewidth=1.5)
        ax.add_patch(p)
        if sub:
            ax.text(x + w/2, y + h*0.62, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')
            ax.text(x + w/2, y + h*0.30, sub, ha='center', va='center', fontsize=7.8, color='#334E68')
        else:
            ax.text(x + w/2, y + h/2, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')

    def arrow(x1, y1, x2, y2, label="", lx=0, ly=0):
        ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                    arrowprops=dict(arrowstyle="-|>", color="#486581", lw=1.4, shrinkA=2, shrinkB=2))
        if label:
            ax.text((x1+x2)/2 + lx, (y1+y2)/2 + ly, label, ha='center', va='center', fontsize=7.5, color='#243B53',
                    bbox=dict(boxstyle="round,pad=0.12", facecolor="white", edgecolor="none", alpha=0.85))

    ax.text(5, 5.75, "C Module Component Interaction Diagram", ha='center', va='center', fontsize=12, fontweight='bold', color='#102A43')

    rect_box(4.0, 4.6, 2.0, 0.75, "main.c", "Entry & Lifecycle", fc="#E8F1FA", ec="#1F4E79")
    rect_box(0.8, 4.6, 2.0, 0.75, "cli.c", "CLI Arg Validation", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.2, 4.6, 2.0, 0.75, "output.c", "Result Formatting", fc="#EBF7EE", ec="#2E7D32")

    rect_box(0.8, 2.6, 2.2, 0.8, "config_parser.c", "cJSON File Parser", fc="#E8F1FA", ec="#1F4E79")
    rect_box(0.8, 0.8, 2.2, 0.65, "JSON Files", "interfaces / static_routes", fc="#FFF8E7", ec="#B26A00")

    rect_box(4.0, 2.6, 2.2, 0.8, "interface_manager.c", "Interface Records", fc="#E8F1FA", ec="#1F4E79")
    rect_box(4.0, 0.8, 2.2, 0.85, "route_manager.c", "Active Routing Table", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.2, 1.7, 2.1, 0.85, "routing_engine.c", "LPM Selection", fc="#E8F1FA", ec="#1F4E79")

    # Note box for logical separation
    ax.text(7.2, 0.75, "Note: Configured static routes\nare logically separate from\nthe active routing table.", fontsize=7.6, color="#7B341E",
            bbox=dict(boxstyle="round,pad=0.3", facecolor="#FFFBEB", edgecolor="#D69E2E", lw=1))

    arrow(4.0, 5.05, 2.8, 5.05, "parse", 0, 0.16)
    arrow(2.8, 4.85, 4.0, 4.85, "cmd struct", 0, -0.18)

    arrow(4.4, 4.6, 2.3, 3.4, "load config", -0.35, 0.1)
    arrow(1.9, 1.45, 1.9, 2.6, "read JSON", 0.45, 0)

    arrow(3.0, 3.0, 4.0, 3.0, "iface records", 0, 0.16)
    arrow(2.4, 2.6, 4.0, 1.4, "static configs", -0.35, -0.12)

    arrow(5.1, 2.6, 5.1, 1.65, "state & prefix", 0.55, 0)
    arrow(6.2, 1.25, 7.2, 1.9, "active list", 0.1, -0.18)
    arrow(5.6, 4.6, 7.8, 2.55, "lookup IP", 0.45, 0.1)

    arrow(6.0, 4.95, 7.2, 4.95, "display", 0, 0.16)
    arrow(5.8, 3.4, 7.6, 4.6, "ifaces", -0.3, 0.12)
    arrow(6.2, 1.5, 8.0, 4.6, "routes", 0.45, -0.1)
    arrow(8.25, 2.55, 8.25, 4.6, "LPM result", 0.45, 0)

    save_fig(fig, "diagrams/comp_diagram.png")

# Helper for Sequence Diagrams
def make_seq_diagram(filename, title, participants, messages, alt_box=None):
    n_p = len(participants)
    n_m = len(messages)
    width = max(9.5, n_p * 1.65)
    height = max(5.2, 1.6 + n_m * 0.48)

    fig, ax = plt.subplots(figsize=(width, height))
    ax.set_xlim(0, width)
    ax.set_ylim(0, height)
    ax.axis('off')

    ax.text(width/2, height - 0.32, title, ha='center', va='center', fontsize=11.5, fontweight='bold', color='#102A43')

    xs = [0.85 + i * ((width - 1.7) / (n_p - 1)) for i in range(n_p)]
    top_y = height - 0.85
    bot_y = 0.55

    # Draw alt box if provided (start_idx, end_idx, label1, split_idx, label2)
    if alt_box:
        s_idx, e_idx, lbl1, sp_idx, lbl2 = alt_box
        y_top_box = top_y - 0.45 - s_idx * 0.46 + 0.22
        y_bot_box = top_y - 0.45 - e_idx * 0.46 - 0.22
        y_mid_box = top_y - 0.45 - sp_idx * 0.46 + 0.22
        rect = patches.Rectangle((0.35, y_bot_box), width - 0.7, y_top_box - y_bot_box,
                                 facecolor="#F8FAFC", edgecolor="#627D98", linewidth=1.2, linestyle="--", zorder=1)
        ax.add_patch(rect)
        ax.plot([0.35, width - 0.35], [y_mid_box, y_mid_box], color="#627D98", linewidth=1.0, linestyle="--", zorder=2)
        ax.text(0.45, y_top_box - 0.14, f"alt [{lbl1}]", fontsize=7.5, fontweight='bold', color='#334E68', zorder=3)
        ax.text(0.45, y_mid_box - 0.14, f"[{lbl2}]", fontsize=7.5, fontweight='bold', color='#334E68', zorder=3)

    # Lifelines & Header/Footer boxes
    for idx, p in enumerate(participants):
        x = xs[idx]
        ax.plot([x, x], [bot_y + 0.22, top_y - 0.22], color="#9FB3C8", linestyle="--", linewidth=1.2, zorder=2)
        for y_box in [top_y, bot_y]:
            box = patches.FancyBboxPatch((x - 0.68, y_box - 0.2), 1.36, 0.4,
                                         boxstyle="round,pad=0.03,rounding_size=0.08",
                                         facecolor="#E8F1FA", edgecolor="#1F4E79", linewidth=1.3, zorder=4)
            ax.add_patch(box)
            ax.text(x, y_box, p, ha='center', va='center', fontsize=8.2, fontweight='bold', color='#102A43', zorder=5)

    # Messages
    for m_idx, (src, dst, text, dashed) in enumerate(messages):
        y = top_y - 0.55 - m_idx * 0.46
        x1, x2 = xs[src], xs[dst]
        ls = "--" if dashed else "-"
        if src == dst:
            # Self-call loop
            loop_w = 0.45
            loop_h = 0.22
            ax.plot([x1, x1 + loop_w, x1 + loop_w, x1 + 0.04], [y + 0.08, y + 0.08, y - loop_h, y - loop_h],
                    color="#243B53", lw=1.2, ls=ls, zorder=4)
            ax.annotate("", xy=(x1, y - loop_h), xytext=(x1 + 0.12, y - loop_h),
                        arrowprops=dict(arrowstyle="-|>", color="#243B53", lw=1.2), zorder=5)
            ax.text(x1 + loop_w + 0.08, y - 0.06, text, ha='left', va='center', fontsize=7.5, color='#102A43',
                    bbox=dict(boxstyle="round,pad=0.1", facecolor="white", edgecolor="none", alpha=0.85), zorder=5)
        else:
            ax.annotate("", xy=(x2, y), xytext=(x1, y),
                        arrowprops=dict(arrowstyle="-|>", color="#243B53", lw=1.2, ls=ls, shrinkA=2, shrinkB=2), zorder=5)
            ax.text((x1 + x2)/2, y + 0.12, text, ha='center', va='center', fontsize=7.5, color='#102A43',
                    bbox=dict(boxstyle="round,pad=0.1", facecolor="white", edgecolor="none", alpha=0.85), zorder=5)

    save_fig(fig, filename)

# Seq 1: Startup and Dispatch
make_seq_diagram(
    "diagrams/seq1_startup.png",
    "Sequence Diagram 1 — Program Startup and Command Dispatch",
    ["User", "main.c", "cli.c", "Command Handler"],
    [
        (0, 1, "1. Execute router_demo with args", False),
        (1, 2, "2. Parse argc / argv", False),
        (2, 2, "3. Validate command & options", False),
        (2, 1, "4. Parsed command & input dir", True),
        (1, 3, "5. Dispatch requested operation", False),
        (3, 1, "6. Operation result / status", True),
        (1, 1, "7. Release allocated resources", False),
        (1, 0, "8. Exit status", True),
    ]
)

# Seq 2: Show Interfaces
make_seq_diagram(
    "diagrams/seq2_show_interfaces.png",
    "Sequence Diagram 2 — Show Interfaces (show-interfaces)",
    ["User", "main.c", "cli.c", "config_parser.c", "interface_manager.c", "output.c"],
    [
        (0, 1, "1. show-interfaces --input-dir ./sample", False),
        (1, 2, "2. Parse and validate arguments", False),
        (2, 1, "3. Command & input directory", True),
        (1, 3, "4. Load interfaces.json", False),
        (3, 3, "5. Parse & validate JSON", False),
        (3, 4, "6. Initialize interface records", False),
        (1, 4, "7. Request interface list & counters", False),
        (4, 1, "8. Interface records", True),
        (1, 5, "9. Format interface information", False),
        (5, 0, "10. Display state & RX/TX stats", True),
        (1, 0, "11. Free memory & exit", True),
    ]
)

# Seq 3: Build and Show Routes
make_seq_diagram(
    "diagrams/seq3_show_routes.png",
    "Sequence Diagram 3 — Build and Show Routing Table (show-routes)",
    ["User", "main.c", "config_parser.c", "interface_manager.c", "route_manager.c", "output.c"],
    [
        (0, 1, "1. show-routes --input-dir ./sample", False),
        (1, 2, "2. Load interfaces.json", False),
        (2, 3, "3. Initialize interface records", False),
        (1, 2, "4. Load static_routes.json", False),
        (2, 1, "5. Parsed static route configs", True),
        (1, 4, "6. Generate connected routes", False),
        (4, 3, "7. Query interface states & prefixes", False),
        (3, 4, "8. Active interface details", True),
        (4, 4, "9. Validate static routes & resolve next-hops", False),
        (4, 1, "10. Active routing table (linked list)", True),
        (1, 5, "11. Format routing table", False),
        (5, 0, "12. Display connected & static routes", True),
        (1, 0, "13. Free memory & exit", True),
    ]
)

# Seq 4: Lookup and Explain-Lookup
make_seq_diagram(
    "diagrams/seq4_lookup.png",
    "Sequence Diagram 4 — Lookup and Explain-Lookup",
    ["User", "main.c", "cli.c", "config_parser.c", "interface_manager.c", "route_manager.c", "routing_engine.c", "output.c"],
    [
        (0, 1, "1. lookup / explain-lookup <dest_ip>", False),
        (1, 2, "2. Validate command & IPv4 address", False),
        (2, 1, "3. Validated command & IP", True),
        (1, 3, "4. Load interfaces.json & static_routes.json", False),
        (3, 4, "5. Initialize interfaces", False),
        (1, 5, "6. Build active routing table", False),
        (5, 4, "7. Verify interface & next-hop reachability", False),
        (5, 1, "8. Active route list", True),
        (1, 6, "9. Lookup destination in active routes", False),
        (6, 6, "10. Match prefixes & select LPM winner", False),
        (6, 1, "11. Winning route & candidate list", True),
        (1, 7, "12. Format concise lookup result", False),
        (7, 0, "13. Output winning route & egress", True),
        (1, 7, "14. Format candidates & selection reasoning", False),
        (7, 0, "15. Output matches, reason, or failure", True),
        (1, 0, "16. Free memory & exit", True),
    ],
    alt_box=(11, 14, "Command is lookup", 13, "Command is explain-lookup")
)

print("All 6 diagrams generated successfully.")


```

```text
All 6 diagrams generated successfully.


```

```python
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

doc = Document()

# Page setup - 0.85 inch margins for clean executive engineering layout
for section in doc.sections:
    section.top_margin = Inches(0.85)
    section.bottom_margin = Inches(0.85)
    section.left_margin = Inches(0.85)
    section.right_margin = Inches(0.85)

# Color Palette
NAVY = RGBColor(16, 42, 67)       # #102A43
STEEL = RGBColor(31, 78, 121)     # #1F4E79
SLATE = RGBColor(72, 101, 129)    # #486581
TEXT_DARK = RGBColor(36, 59, 83)  # #243B53
MUTED = RGBColor(98, 125, 152)    # #627D98

# Base Normal Style
style_normal = doc.styles['Normal']
style_normal.font.name = 'Calibri'
style_normal.font.size = Pt(10.5)
style_normal.font.color.rgb = TEXT_DARK
style_normal.paragraph_format.space_after = Pt(6)
style_normal.paragraph_format.line_spacing = 1.15

# Helper XML functions
def set_cell_bg(cell, hex_color):
    shading = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{hex_color}"/>')
    cell._tc.get_or_add_tcPr().append(shading)

def set_cell_margins(cell, top=100, bottom=100, left=140, right=140):
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = OxmlElement('w:tcMar')
    for m, val in [('top', top), ('bottom', bottom), ('left', left), ('right', right)]:
        node = OxmlElement(f'w:{m}')
        node.set(qn('w:w'), str(val))
        node.set(qn('w:type'), 'dxa')
        tcMar.append(node)
    tcPr.append(tcMar)

def set_table_borders(table, border_color="CBD5E1"):
    tblPr = table._tbl.tblPr
    borders = parse_xml(f'''
        <w:tblBorders {nsdecls("w")}>
            <w:top w:val="single" w:sz="6" w:space="0" w:color="{border_color}"/>
            <w:bottom w:val="single" w:sz="8" w:space="0" w:color="1F4E79"/>
            <w:left w:val="none"/>
            <w:right w:val="none"/>
            <w:insideH w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>
            <w:insideV w:val="none"/>
        </w:tblBorders>
    ''')
    tblPr.append(borders)

def add_bottom_border(paragraph, color="1F4E79", sz="12"):
    pPr = paragraph._p.get_or_add_pPr()
    pBdr = parse_xml(f'''
        <w:pBdr {nsdecls("w")}>
            <w:bottom w:val="single" w:sz="{sz}" w:space="4" w:color="{color}"/>
        </w:pBdr>
    ''')
    pPr.append(pBdr)

def add_h1(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(16)
    p.paragraph_format.space_after = Pt(6)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(15)
    run.font.bold = True
    run.font.color.rgb = NAVY
    add_bottom_border(p, color="1F4E79", sz="8")
    return p

def add_h2(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(12)
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(12.5)
    run.font.bold = True
    run.font.color.rgb = STEEL
    return p

def add_h3(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(8)
    p.paragraph_format.space_after = Pt(3)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(11)
    run.font.bold = True
    run.font.color.rgb = SLATE
    return p

def add_body(text, bold_prefix=None, space_after=6):
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(space_after)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    r = p.add_run(text)
    return p

def add_bullet(text, bold_prefix=None):
    p = doc.add_paragraph(style='List Bullet')
    p.paragraph_format.space_after = Pt(3)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_num(text, bold_prefix=None):
    p = doc.add_paragraph(style='List Number')
    p.paragraph_format.space_after = Pt(3)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_code_block(code_text):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.8)
    set_cell_bg(cell, "F1F5F9")
    set_cell_margins(cell, top=110, bottom=110, left=160, right=160)
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'''
        <w:tcBorders {nsdecls("w")}>
            <w:left w:val="single" w:sz="18" w:space="0" w:color="1F4E79"/>
            <w:top w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
            <w:bottom w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
            <w:right w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
        </w:tcBorders>
    ''')
    tcPr.append(borders)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.1
    r = p.add_run(code_text.strip())
    r.font.name = 'Consolas'
    r.font.size = Pt(9.5)
    r.font.color.rgb = RGBColor(15, 23, 42)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_callout(title, body):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.8)
    set_cell_bg(cell, "EFF6FF")
    set_cell_margins(cell, top=110, bottom=110, left=160, right=160)
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'''
        <w:tcBorders {nsdecls("w")}>
            <w:left w:val="single" w:sz="24" w:space="0" w:color="1F4E79"/>
            <w:top w:val="none"/>
            <w:bottom w:val="none"/>
            <w:right w:val="none"/>
        </w:tcBorders>
    ''')
    tcPr.append(borders)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    r1 = p.add_run(title + " ")
    r1.bold = True
    r1.font.color.rgb = NAVY
    r2 = p.add_run(body)
    r2.font.color.rgb = TEXT_DARK
    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_styled_table(headers, rows, col_widths=None):
    tbl = doc.add_table(rows=len(rows) + 1, cols=len(headers))
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_borders(tbl)

    # Header row
    hdr_row = tbl.rows[0]
    trPr = hdr_row._tr.get_or_add_trPr()
    trPr.append(parse_xml(f'<w:tblHeader {nsdecls("w")}/>'))
    trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))

    for j, h_text in enumerate(headers):
        cell = hdr_row.cells[j]
        if col_widths:
            cell.width = Inches(col_widths[j])
        set_cell_bg(cell, "1F4E79")
        set_cell_margins(cell, top=110, bottom=110, left=130, right=130)
        p = cell.paragraphs[0]
        p.paragraph_format.space_after = Pt(0)
        r = p.add_run(h_text)
        r.bold = True
        r.font.size = Pt(10)
        r.font.color.rgb = RGBColor(255, 255, 255)

    # Data rows
    for i, row_data in enumerate(rows):
        row = tbl.rows[i + 1]
        r_trPr = row._tr.get_or_add_trPr()
        r_trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))
        bg = "F8FAFC" if i % 2 == 1 else "FFFFFF"
        for j, val in enumerate(row_data):
            cell = row.cells[j]
            if col_widths:
                cell.width = Inches(col_widths[j])
            set_cell_bg(cell, bg)
            set_cell_margins(cell, top=85, bottom=85, left=130, right=130)
            p = cell.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            r = p.add_run(val)
            r.font.size = Pt(9.5)
            if j == 0:
                r.bold = True
                r.font.color.rgb = NAVY
            else:
                r.font.color.rgb = TEXT_DARK

    doc.add_paragraph().paragraph_format.space_after = Pt(3)

def add_diagram(img_path, caption, width_in=6.6):
    p_img = doc.add_paragraph()
    p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_img.paragraph_format.space_before = Pt(6)
    p_img.paragraph_format.space_after = Pt(3)
    p_img.paragraph_format.keep_with_next = True
    run = p_img.add_run()
    run.add_picture(img_path, width=Inches(width_in))

    p_cap = doc.add_paragraph()
    p_cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_cap.paragraph_format.space_after = Pt(8)
    rc = p_cap.add_run(caption)
    rc.italic = True
    rc.font.size = Pt(9)
    rc.font.color.rgb = MUTED

# Header & Footer
header = doc.sections[0].header
hp = header.paragraphs[0]
hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
hrun = hp.add_run("VIRTUAL NETWORK ROUTER  |  SOFTWARE DESIGN DOCUMENT")
hrun.font.size = Pt(8.5)
hrun.font.color.rgb = MUTED

footer = doc.sections[0].footer
fp = footer.paragraphs[0]
fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
frun = fp.add_run("Version 1.0  •  Initial Design Baseline  •  C User-Space Implementation")
frun.font.size = Pt(8.5)
frun.font.color.rgb = MUTED

# ================= COVER / BANNER HEADER =================
banner = doc.add_table(rows=1, cols=1)
banner.alignment = WD_TABLE_ALIGNMENT.CENTER
b_cell = banner.cell(0, 0)
b_cell.width = Inches(6.8)
set_cell_bg(b_cell, "102A43")
set_cell_margins(b_cell, top=220, bottom=220, left=240, right=240)

bp1 = b_cell.paragraphs[0]
bp1.paragraph_format.space_after = Pt(4)
br1 = bp1.add_run("SOFTWARE DESIGN DOCUMENT")
br1.font.size = Pt(10)
br1.font.bold = True
br1.font.color.rgb = RGBColor(147, 197, 253)

bp2 = b_cell.add_paragraph()
bp2.paragraph_format.space_after = Pt(6)
br2 = bp2.add_run("VIRTUAL NETWORK ROUTER")
br2.font.size = Pt(22)
br2.font.bold = True
br2.font.color.rgb = RGBColor(255, 255, 255)

bp3 = b_cell.add_paragraph()
bp3.paragraph_format.space_after = Pt(0)
br3 = bp3.add_run("Version 1.0  |  Initial Design Baseline  |  Implementation Language: C (Linux User Space)")
br3.font.size = Pt(10)
br3.font.color.rgb = RGBColor(203, 213, 225)

doc.add_paragraph().paragraph_format.space_after = Pt(4)

# Metadata strip table
add_styled_table(
    ["Document Attribute", "Specification"],
    [
        ["System Name", "Virtual Network Router (router_demo)"],
        ["Document Status", "Initial Design Baseline (Pre-Implementation Review)"],
        ["Target Platform", "Linux User Space (GCC / Clang, Makefile build)"],
        ["Core Technologies", "C (C11/C99), cJSON Library, POSIX Sockets / IPv4"],
        ["Diagram Coverage", "1 Architecture Diagram, 1 Component Diagram, 4 Sequence Diagrams"]
    ],
    col_widths=[2.2, 4.6]
)

# ================= SECTION 1 =================
add_h1("1. Project Overview")

add_h2("1.1 Introduction")
add_body("The objective of this project is to implement a lightweight virtual network router in C within a Linux user-space environment. The application simulates core control-plane router functionality using configured network interfaces, automatically derived connected routes, and configured static routes.")
add_body("The router reads network topology and route definitions from local JSON configuration files, validates route reachability, constructs an active routing table, and exposes a Command-Line Interface (CLI) to inspect interfaces, view active routes, and perform IPv4 destination lookups with decision explanations.")
add_body("The application intentionally avoids kernel packet forwarding or physical NIC manipulation, focusing instead on accurate routing table construction, Longest Prefix Match (LPM) resolution, and transparent route-selection diagnostics.")

add_h2("1.2 Project Scope")

add_h3("Mandatory Requirements")
add_num("Read interface configuration and counters from interfaces.json.")
add_num("Read static route definitions from static_routes.json.")
add_num("Derive connected routes automatically from active interface IP addresses and CIDR subnet prefixes.")
add_num("Validate configured static routes against active interfaces and reachable next-hop subnets.")
add_num("Construct an active routing table containing only usable connected and static routes.")
add_num("Display interface administrative/operational states and basic RX/TX packet and byte statistics.")
add_num("Perform IPv4 Longest Prefix Match (LPM) route lookups.")
add_num("Provide an explain-lookup command detailing all matching prefix candidates, tie-breaking rules, and lookup failure reasons.")

add_h3("Out of Scope")
add_bullet("Actual data-plane packet forwarding or socket packet injection.")
add_bullet("Physical network interface access, raw sockets, or TAP/TUN device creation.")
add_bullet("Kernel modules or privileged networking system calls.")
add_bullet("Dynamic routing protocols (e.g., OSPF, BGP, RIP).")
add_bullet("IPv6 addressing and routing tables.")
add_bullet("Multiple VRFs or policy-based routing tables.")
add_bullet("DPDK and hugepages integration.")

add_h3("Future Enhancement")
add_body("Dynamic event processing (replay-events) is scoped as a bonus enhancement to be evaluated only after the mandatory baseline is completed and verified. Candidate event types include:")
add_bullet("Interface administrative or operational UP/DOWN state transitions.")
add_bullet("Dynamic static route addition and removal.")
add_bullet("Static next-hop reachability invalidation and recovery.")
add_bullet("Interface RX/TX packet and byte counter updates.")

# ================= SECTION 2 =================
add_h1("2. Design Decisions and Assumptions")
add_body("The following architectural and implementation parameters govern the initial baseline design:")

add_styled_table(
    ["Parameter", "Design Decision"],
    [
        ["Programming Language", "C"],
        ["JSON Parser", "cJSON"],
        ["Operating Environment", "Linux user space"],
        ["Compiler", "GCC / Clang"],
        ["Build System", "Makefile"],
        ["Routing Table Storage", "Singly linked list"],
        ["Address Family", "IPv4 only"],
        ["Routing Tables", "Single active routing table"],
        ["Execution Model", "Independent process per CLI command invocation"],
        ["Packet Forwarding", "Not implemented (control-plane simulation only)"],
        ["Connected Route Eligibility", "Administrative and operational interface states must both be UP"],
        ["Static Route (Next-Hop)", "Next-hop IP must be reachable through an active connected route"],
        ["Static Route (Interface)", "Specified egress interface must exist and have both states UP"],
        ["Primary Route Selection", "Longest Prefix Match (LPM)"],
        ["Equal-Prefix Tie-Break", "Lower numerical preference wins when preference values are configured"]
    ],
    col_widths=[2.4, 4.4]
)

add_callout("Design Note:", "The equal-prefix preference tie-breaking rule is an explicit implementation assumption to ensure deterministic route selection when identical CIDR prefixes exist.")

add_h2("2.1 Process and Configuration Lifecycle")
add_body("The application adopts a stateless, independent process execution model. Every CLI command launches a fresh instance of the router_demo executable, loads only the required configuration files from disk, executes the requested command, releases all heap-allocated memory, and exits cleanly.")
add_body("There is no persistent background daemon or shared inter-process memory between invocations. Any edits made to the JSON configuration files take effect immediately on the next CLI invocation.")

add_h3("Configuration Loading Requirements per Command")
add_styled_table(
    ["CLI Command", "Load interfaces.json", "Load static_routes.json", "Build Active Routing Table"],
    [
        ["show-interfaces", "Yes", "No", "No"],
        ["show-routes", "Yes", "Yes", "Yes"],
        ["lookup", "Yes", "Yes", "Yes"],
        ["explain-lookup", "Yes", "Yes", "Yes"]
    ],
    col_widths=[1.8, 1.6, 1.7, 1.7]
)
add_body("Because show-interfaces inspects only interface states and traffic counters, it bypasses static route parsing and routing table construction entirely.")

# ================= SECTION 3 =================
add_h1("3. System Architecture")

add_h2("3.1 Architecture Diagram")
add_body("The system is structured into seven logical layers separating CLI input handling, JSON configuration ingestion, state management, routing resolution, and output formatting.")

add_diagram("diagrams/arch_diagram.png", "Figure 1: High-Level System Architecture of the Virtual Network Router", width_in=6.7)

add_h2("3.2 Architecture Layers")
add_bullet("Accepts user commands (show-interfaces, show-routes, lookup, explain-lookup) and command-line flags from the terminal.", bold_prefix="CLI Layer: ")
add_bullet("Validates argument syntax, verifies target directories and IPv4 inputs, and dispatches execution to the appropriate subsystem.", bold_prefix="Command Processor: ")
add_bullet("Reads and validates interfaces.json and static_routes.json using the cJSON library.", bold_prefix="Configuration Parser: ")
add_bullet("Maintains interface records including interface name, IPv4 address/prefix, administrative/operational states, and RX/TX packet and byte counters.", bold_prefix="Interface Manager: ")
add_bullet("Derives connected routes from UP interfaces, validates static routes, resolves next hops, and constructs the active routing table.", bold_prefix="Route Manager: ")
add_bullet("Evaluates destination IPv4 addresses against active route prefixes, identifies all matching candidates, and selects the winning route via LPM.", bold_prefix="Routing Engine: ")
add_bullet("Formats interface tables, routing tables, concise lookup outputs, and detailed route-selection explanations for standard output.", bold_prefix="Output Formatter: ")

# ================= SECTION 4 =================
add_h1("4. Component Design and Interactions")

add_h2("4.1 Software Modules")
add_body("The codebase is modularized into cohesive C translation units with clear ownership boundaries:")

add_styled_table(
    ["Module", "Primary Responsibility"],
    [
        ["main.c", "Program entry point, top-level orchestration, and memory cleanup lifecycle"],
        ["cli.c", "Parse and validate command-line flags, subcommands, directories, and IP arguments"],
        ["config_parser.c", "Parse JSON files via cJSON, validate schemas/types, and populate internal structs"],
        ["interface_manager.c", "Store interface records, query states, and expose RX/TX interface counters"],
        ["route_manager.c", "Generate connected routes, validate static routes, and build the active routing table"],
        ["routing_engine.c", "Execute Longest Prefix Match (LPM) and return winning route and match candidates"],
        ["output.c", "Format and print tabular interface/route views, lookup results, and error diagnostics"]
    ],
    col_widths=[1.9, 4.9]
)

add_h2("4.2 Component Interaction Diagram")
add_body("Figure 2 illustrates compile-time and runtime dependencies across C modules, highlighting the logical separation between configured static routes and the validated active routing table.")

add_diagram("diagrams/comp_diagram.png", "Figure 2: C Module Component Interaction Diagram", width_in=6.7)

add_h2("4.3 Detailed Component Responsibilities")

add_h3("A. main.c")
add_bullet("Serves as the executable entry point and manages application lifecycle.")
add_bullet("Passes argc and argv to cli.c and inspects parsing/validation status.")
add_bullet("Coordinates configuration loading, manager initialization, and command execution.")
add_bullet("Guarantees deterministic release of all allocated structures prior to process exit.")

add_h3("B. cli.c")
add_bullet("Parses subcommands and options such as --input-dir <path>.")
add_bullet("Validates mandatory positional parameters (e.g., destination IPv4 for lookup commands).")
add_bullet("Populates a structured command request object returned to main.c.")

add_h3("C. config_parser.c")
add_bullet("Opens interfaces.json and static_routes.json from the target input directory.")
add_bullet("Parses JSON documents using cJSON and enforces required field presence and types.")
add_bullet("Translates raw JSON objects into strongly typed C interface and static route records.")

add_h3("D. interface_manager.c")
add_bullet("Maintains the collection of configured router interfaces.")
add_bullet("Provides fast interface lookup by name (e.g., eth0).")
add_bullet("Evaluates interface eligibility (both admin_state == UP and oper_state == UP).")

add_h3("E. route_manager.c")
add_bullet("Derives connected network prefixes by masking interface IP addresses with their CIDR prefix lengths.")
add_bullet("Validates static route entries by resolving next-hop IP addresses against active connected subnets or verifying explicit egress interfaces.")
add_bullet("Builds and maintains the active routing table as a linked list.")
add_callout("Logical Separation:", "Configured static routes and the active routing table are maintained separately. A static route whose next hop is unreachable or whose egress interface is DOWN remains in the configured list but is excluded from the active routing table.")

add_h3("F. routing_engine.c")
add_bullet("Accepts a parsed 32-bit IPv4 destination address and traverses the active routing table.")
add_bullet("Collects all active routes whose masked network prefix matches the destination.")
add_bullet("Selects the route with the highest prefix length, applying numerical preference tie-breaking on equal prefix lengths.")
add_bullet("Shares identical lookup logic across both lookup and explain-lookup commands.")

add_h3("G. output.c")
add_bullet("Renders human-readable tables for show-interfaces and show-routes.")
add_bullet("Prints concise winning route output for lookup and full candidate/reasoning breakdowns for explain-lookup.")
add_bullet("Formats standardized error and NO ROUTE FOUND diagnostics.")

# ================= SECTION 5 =================
add_h1("5. Data Structures")
add_body("Core router entities are represented using clean C structs. The active routing table is stored as a singly linked list to simplify dynamic insertion during route table construction.")

add_h2("5.1 Interface Structure")
add_styled_table(
    ["Field", "Data Type / Representation", "Description"],
    [
        ["name", "char[32]", "Interface identifier (e.g., eth0, eth1)"],
        ["ip_addr", "uint32_t / struct in_addr", "Configured IPv4 host address in network byte order"],
        ["prefix_len", "uint8_t", "CIDR subnet prefix length (0 to 32)"],
        ["admin_state", "enum / bool", "Administrative state (UP or DOWN)"],
        ["oper_state", "enum / bool", "Operational link state (UP or DOWN)"],
        ["rx_packets", "uint64_t", "Total received packet counter"],
        ["rx_bytes", "uint64_t", "Total received byte counter"],
        ["tx_packets", "uint64_t", "Total transmitted packet counter"],
        ["tx_bytes", "uint64_t", "Total transmitted byte counter"]
    ],
    col_widths=[1.6, 2.0, 3.2]
)

add_h2("5.2 Route Structure")
add_styled_table(
    ["Field", "Data Type / Representation", "Description"],
    [
        ["network_addr", "uint32_t / struct in_addr", "Masked IPv4 destination network prefix"],
        ["prefix_len", "uint8_t", "CIDR prefix length (0 to 32)"],
        ["type", "enum (CONNECTED, STATIC)", "Origin classification of the route"],
        ["has_next_hop", "bool", "Flag indicating whether a next-hop IPv4 is specified"],
        ["next_hop_ip", "uint32_t / struct in_addr", "Optional next-hop gateway IPv4 address"],
        ["egress_if", "char[32]", "Resolved outgoing interface name"],
        ["preference", "int32_t", "Route preference / administrative distance (lower wins)"],
        ["is_active", "bool", "Indicates whether the route passed validation for lookup"],
        ["next", "struct route_entry *", "Pointer to the next entry in the routing table linked list"]
    ],
    col_widths=[1.6, 2.0, 3.2]
)

# ================= SECTION 6 =================
add_h1("6. Routing Logic")

add_h2("6.1 Connected Route Derivation")
add_body("Connected routes are automatically generated for every interface whose administrative and operational states are both UP. The network address is calculated by applying a bitwise AND between the interface IPv4 address and its derived CIDR subnet mask.")
add_code_block("Interface      : eth0\nIP Prefix      : 10.0.0.1/24\nDerived Route  : 10.0.0.0/24  ->  Egress Interface: eth0 (Type: CONNECTED)")
add_body("If either admin_state or oper_state is DOWN, no connected route is installed into the active routing table.")

add_h2("6.2 Static Route Validation")
add_body("Static routes defined in static_routes.json support two next-hop resolution modes:")

add_h3("Mode 1: Next-Hop IP Address Resolution")
add_code_block('{\n    "prefix": "172.16.0.0/16",\n    "next_hop_ip": "192.168.1.254",\n    "preference": 10\n}')
add_body("Validation Rule: The configured next_hop_ip must fall within the subnet of an active connected route. If a matching active connected route exists, its egress interface is inherited by the static route. If the next hop is unreachable, the static route is marked inactive and excluded from the active routing table.")

add_h3("Mode 2: Direct Egress Interface Specification")
add_code_block('{\n    "prefix": "172.16.10.0/24",\n    "egress_interface": "eth0",\n    "preference": 20\n}')
add_body("Validation Rule: The named egress_interface must exist in the Interface Manager and must have both administrative and operational states UP. If the interface is missing or DOWN, the static route is marked inactive.")

add_h2("6.3 Longest Prefix Match (LPM)")
add_body("During lookup, the routing engine evaluates a destination IPv4 address against every entry in the active routing table using bitwise prefix masking:")
add_code_block("(destination_ip & subnet_mask) == network_address")
add_body("Among all matching active routes, the route with the largest prefix_len is selected as the winning route.")

add_h3("LPM Selection Example")
add_styled_table(
    ["Candidate Prefix", "Prefix Length", "Matches 172.16.10.5?", "Selection Outcome"],
    [
        ["172.16.0.0/16", "/16", "Yes (172.16.0.0 == 172.16.0.0)", "Candidate (Less Specific)"],
        ["172.16.10.0/24", "/24", "Yes (172.16.10.0 == 172.16.10.0)", "WINNER (Longest Prefix Match)"]
    ],
    col_widths=[1.7, 1.2, 2.1, 1.8]
)

add_h3("Tie-Breaking and Failure Behavior")
add_bullet("If two or more matching routes share the exact same longest prefix length, the route with the lower numerical preference value wins. Preference never overrides a longer prefix match.", bold_prefix="Equal Prefix Length: ")
add_bullet("If zero active routes match the destination IPv4 address, the engine returns NO ROUTE FOUND. The explain-lookup command additionally reports why candidate static routes were inactive or why no prefix matched.", bold_prefix="No Route Found: ")

add_h2("6.4 IPv4 Address Handling")
add_bullet("Parse dotted-decimal IPv4 strings strictly using inet_pton(AF_INET, ...).")
add_bullet("Perform all bitwise masking in consistent host or network byte order (using ntohl() / htonl()).")
add_bullet("Validate CIDR prefix lengths strictly within the inclusive range [0, 32].")
add_bullet("Handle edge-case prefix lengths /0 (mask 0x00000000, avoiding undefined 32-bit shift behavior in C) and /32 (mask 0xFFFFFFFF) explicitly.")

# ================= SECTION 7 =================
add_h1("7. CLI Command Sequence Diagrams")
add_body("The following four sequence diagrams specify the exact control flow across C modules for all mandatory CLI operations.")

add_h2("7.1 Sequence Diagram 1 — Program Startup and Command Dispatch")
add_body("Illustrates the common process lifecycle: argument parsing, command validation, handler dispatch, resource cleanup, and process termination.")
add_diagram("diagrams/seq1_startup.png", "Figure 3: Sequence Diagram 1 — Program Startup and Command Dispatch", width_in=6.5)
add_num("User invokes ./router_demo with a subcommand and options.")
add_num("main.c passes argc and argv to cli.c for syntactic validation.")
add_num("cli.c returns the parsed command structure and validated input directory.")
add_num("main.c dispatches execution to the target command workflow.")
add_num("Upon completion, main.c frees all allocated memory and returns an exit code.")

add_h2("7.2 Sequence Diagram 2 — Show Interfaces")
add_code_block("./router_demo show-interfaces --input-dir ./sample")
add_body("Loads interfaces.json, initializes interface records, and formats interface state and RX/TX counters without loading static routes.")
add_diagram("diagrams/seq2_show_interfaces.png", "Figure 4: Sequence Diagram 2 — Show Interfaces Execution Flow", width_in=6.7)

add_h2("7.3 Sequence Diagram 3 — Build and Show Routing Table")
add_code_block("./router_demo show-routes --input-dir ./sample")
add_body("Loads both JSON configuration files, derives connected routes from active interfaces, validates static routes, builds the active routing table, and renders the table.")
add_diagram("diagrams/seq3_show_routes.png", "Figure 5: Sequence Diagram 3 — Build and Show Routing Table Execution Flow", width_in=6.7)

add_h2("7.4 Sequence Diagram 4 — Lookup and Explain-Lookup")
add_code_block("./router_demo lookup 172.16.10.5 --input-dir ./sample\n./router_demo explain-lookup 172.16.10.5 --input-dir ./sample")
add_body("Executes the shared routing table construction and LPM engine, branching at output formatting to display either concise winning route details (lookup) or full candidate evaluation and reasoning (explain-lookup).")
add_diagram("diagrams/seq4_lookup.png", "Figure 6: Sequence Diagram 4 — Lookup and Explain-Lookup Execution Flow", width_in=6.8)

# ================= SECTION 8 =================
add_h1("8. Error Handling and Validation")
add_body("The application validates all CLI arguments, file paths, JSON schemas, and IP prefixes early, halting execution with clear diagnostic messages rather than operating on partial or corrupted state.")

add_styled_table(
    ["Error Condition", "Expected System Behavior"],
    [
        ["Invalid CLI command or flags", "Print CLI usage summary to stderr and exit with non-zero status"],
        ["Missing or unreadable --input-dir", "Report directory access error and terminate cleanly"],
        ["Missing JSON configuration file", "Report missing file path error and terminate cleanly"],
        ["Malformed JSON syntax", "Report cJSON parsing error and abort without partial state"],
        ["Missing required JSON fields", "Report schema validation error and reject configuration"],
        ["Invalid interface IPv4 string", "Reject malformed IP address and report configuration error"],
        ["Invalid CIDR prefix length (<0 or >32)", "Reject out-of-range prefix length and report validation error"],
        ["Unknown static egress interface", "Mark static route inactive; exclude from active routing table"],
        ["Static egress interface is DOWN", "Mark static route inactive; exclude from active routing table"],
        ["Unreachable static next-hop IP", "Mark static route inactive; exclude from active routing table"],
        ["Invalid destination IP in lookup", "Report invalid target IPv4 address error and exit"],
        ["No matching route in active table", "Display NO ROUTE FOUND (plus diagnostic reason in explain-lookup)"]
    ],
    col_widths=[2.5, 4.3]
)

# ================= SECTION 9 =================
add_h1("9. Build and Execution Interface")
add_body("The project compiles via a standard Makefile into a single Linux user-space binary named router_demo.")

add_code_block("# Build executable\nmake\n\n# Inspect configured interfaces and statistics\n./router_demo show-interfaces --input-dir ./sample\n\n# Build and display active routing table\n./router_demo show-routes --input-dir ./sample\n\n# Perform concise LPM lookup\n./router_demo lookup 172.16.10.5 --input-dir ./sample\n\n# Perform detailed LPM lookup with selection explanation\n./router_demo explain-lookup 172.16.10.5 --input-dir ./sample")

# ================= SECTION 10 =================
add_h1("10. Testing and Validation Approach")
add_body("A structured verification matrix will validate each module and end-to-end CLI command against normal, boundary, and error scenarios:")

add_styled_table(
    ["Test ID", "Test Scenario", "Expected Result"],
    [
        ["TC01", "Valid interfaces.json input", "All interface records and counters parsed accurately"],
        ["TC02", "Malformed or invalid interfaces.json", "Meaningful parsing error reported; clean exit"],
        ["TC03", "Interface RX/TX statistics display", "Accurate packet and byte counters formatted in output"],
        ["TC04", "Connected route derivation", "Correct masked network prefix derived for UP interfaces"],
        ["TC05", "Static route with reachable next-hop IP", "Static route validated and added to active routing table"],
        ["TC06", "Static route with UP egress interface", "Static route validated and added to active routing table"],
        ["TC07", "Static route with unreachable next hop", "Route marked inactive and excluded from active table"],
        ["TC08", "Static route with DOWN egress interface", "Route marked inactive and excluded from active table"],
        ["TC09", "Destination matching connected route", "Connected route selected with correct egress interface"],
        ["TC10", "Destination matching static route", "Static route selected with resolved next-hop/egress"],
        ["TC11", "Multiple overlapping matching prefixes", "Longest prefix (/24 over /16) selected via LPM"],
        ["TC12", "Destination with no matching route", "NO ROUTE FOUND displayed cleanly"],
        ["TC13", "Equal-prefix length candidate routes", "Lower numerical preference tie-breaker applied"],
        ["TC14", "Invalid destination IPv4 lookup input", "Input validation error displayed"],
        ["TC15", "Invalid CIDR prefix length in JSON", "Configuration validation error reported"],
        ["TC16", "Default route (/0) prefix handling", "Zero-mask handled safely without shift overflow"],
        ["TC17", "Host route (/32) prefix handling", "Exact 32-bit host match verified"]
    ],
    col_widths=[0.9, 2.7, 3.2]
)

add_body("For every executed test case, test inputs, expected outputs, actual outputs, pass/fail status, defect logs, and corrective actions will be recorded.")

# ================= SECTION 11 =================
add_h1("11. Future Enhancement — Dynamic Event Processing")
add_body("Dynamic event replay is deferred until all mandatory functionality is verified. If implemented, an event_manager module will ingest sequential state transitions from events.json:")

add_styled_table(
    ["Event Type", "Expected State Transition"],
    [
        ["Interface UP / DOWN", "Toggle interface operational state and trigger route table recalculation"],
        ["Static Route Addition", "Insert new configured static route and evaluate reachability"],
        ["Static Route Removal", "Remove static route from configuration and rebuild active table"],
        ["Static Next-Hop Unreachable", "Transition dependent static routes to inactive state"],
        ["Interface Counter Update", "Increment interface RX/TX packet and byte statistics"]
    ],
    col_widths=[2.4, 4.4]
)

add_body("Whenever an event modifies interface or route state, the Route Manager will recompute the active routing table so subsequent lookups reflect the latest topology.")

# ================= SECTION 12 =================
add_h1("12. Conclusion")
add_body("This Software Design Document establishes the baseline architecture, C module responsibilities, data structures, routing algorithms, and verification strategy for the Virtual Network Router.")
add_body("By decoupling CLI parsing, JSON ingestion, interface state management, route validation, and LPM lookup execution, the design ensures clean module boundaries, deterministic memory management, and straightforward testability. Implementation will proceed following review and sign-off of this baseline document.")

output_filename = "design.docx"
doc.save(output_filename)
print(f"Successfully generated {output_filename}")


```

```text
Traceback (most recent call last):
  File "<xbox-string>", line 399, in <module>
    add_diagram("diagrams/arch_diagram.png", "Figure 1: High-Level System Architecture of the Virtual Network Router", width_in=6.7)
  File "<xbox-string>", line 244, in add_diagram
    run.add_picture(img_path, width=Inches(width_in))
  File "run.py", line 79, in add_picture
    inline = self.part.new_pic_inline(image_path_or_stream, width, height)
  File "story.py", line 71, in new_pic_inline
    rId, image = self.get_or_add_image(image_descriptor)
  File "story.py", line 37, in get_or_add_image
    image_part = package.get_or_add_image_part(image_descriptor)
  File "package.py", line 31, in get_or_add_image_part
    return self.image_parts.get_or_add_image_part(image_descriptor)
  File "package.py", line 74, in get_or_add_image_part
    image = Image.from_file(image_descriptor)
  File "image.py", line 43, in from_file
    with open(path, "rb") as f:
FileNotFoundError: [Errno 2] No such file or directory: 'diagrams/arch_diagram.png'


```

```python
import os
import matplotlib.pyplot as plt
import matplotlib.patches as patches
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

os.makedirs("diagrams", exist_ok=True)

def save_fig(fig, path):
    fig.savefig(path, dpi=220, bbox_inches='tight', facecolor='white', edgecolor='none')
    plt.close(fig)

# 1. Architecture Diagram
def make_arch_diagram():
    fig, ax = plt.subplots(figsize=(10, 6.2))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 6.2)
    ax.axis('off')

    def rect_box(x, y, w, h, title, sub="", fc="#E8F1FA", ec="#1F4E79"):
        p = patches.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.05,rounding_size=0.12", facecolor=fc, edgecolor=ec, linewidth=1.5)
        ax.add_patch(p)
        if sub:
            ax.text(x + w/2, y + h*0.62, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')
            ax.text(x + w/2, y + h*0.30, sub, ha='center', va='center', fontsize=7.8, color='#334E68')
        else:
            ax.text(x + w/2, y + h/2, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')

    def arrow(x1, y1, x2, y2, label="", lx=0, ly=0):
        ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                    arrowprops=dict(arrowstyle="-|>", color="#486581", lw=1.4, shrinkA=2, shrinkB=2))
        if label:
            ax.text((x1+x2)/2 + lx, (y1+y2)/2 + ly, label, ha='center', va='center', fontsize=7.5, color='#243B53',
                    bbox=dict(boxstyle="round,pad=0.15", facecolor="white", edgecolor="none", alpha=0.85))

    ax.text(5, 5.95, "Virtual Network Router — High-Level System Architecture", ha='center', va='center', fontsize=12, fontweight='bold', color='#102A43')

    rect_box(0.3, 4.7, 1.7, 0.75, "User / Terminal", "CLI Invocation", fc="#F0F4F8", ec="#486581")
    rect_box(2.6, 4.7, 1.9, 0.75, "CLI Layer", "Arg Parsing", fc="#E8F1FA", ec="#1F4E79")
    rect_box(5.1, 4.7, 2.2, 0.75, "Command Processor", "Validation & Dispatch", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.9, 4.7, 1.8, 0.75, "Output Formatter", "CLI Display", fc="#EBF7EE", ec="#2E7D32")

    rect_box(0.3, 2.6, 1.7, 0.65, "interfaces.json", "Input Config", fc="#FFF8E7", ec="#B26A00")
    rect_box(0.3, 1.6, 1.7, 0.65, "static_routes.json", "Input Config", fc="#FFF8E7", ec="#B26A00")
    rect_box(2.6, 2.1, 2.1, 0.85, "Configuration Parser", "cJSON Reader", fc="#E8F1FA", ec="#1F4E79")

    rect_box(5.3, 2.7, 2.1, 0.85, "Interface Manager", "State & RX/TX Stats", fc="#E8F1FA", ec="#1F4E79")
    rect_box(5.3, 1.2, 2.1, 0.85, "Route Manager", "Connected & Static", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.9, 1.95, 1.8, 0.9, "Routing Engine", "IPv4 LPM Lookup", fc="#E8F1FA", ec="#1F4E79")

    arrow(2.0, 5.08, 2.6, 5.08, "args", 0, 0.16)
    arrow(4.5, 5.08, 5.1, 5.08, "parsed", 0, 0.16)
    arrow(7.3, 5.08, 7.9, 5.08, "results", 0, 0.16)
    ax.annotate("", xy=(1.15, 5.48), xytext=(8.8, 5.48),
                arrowprops=dict(arrowstyle="-|>", color="#2E7D32", lw=1.2, connectionstyle="arc3,rad=-0.12"))
    ax.text(5.0, 5.68, "Formatted CLI Output", ha='center', va='center', fontsize=7.5, color='#2E7D32')

    arrow(2.0, 2.92, 2.6, 2.65, "read", -0.05, 0.14)
    arrow(2.0, 1.92, 2.6, 2.35, "read", -0.05, -0.14)

    arrow(5.6, 4.7, 4.1, 2.95, "load config", -0.45, 0.05)
    arrow(4.7, 2.7, 5.3, 3.05, "ifaces", -0.05, 0.15)
    arrow(4.7, 2.3, 5.3, 1.75, "routes", -0.05, -0.15)

    arrow(6.35, 2.7, 6.35, 2.05, "state/prefixes", 0.55, 0)
    arrow(7.4, 1.65, 7.9, 2.2, "active table", 0.1, -0.18)
    arrow(6.7, 4.7, 8.5, 2.85, "lookup", 0.4, 0.1)
    arrow(8.8, 2.85, 8.8, 4.7, "match", 0.3, 0)
    arrow(6.6, 3.55, 8.1, 4.7, "show-ifaces", -0.35, 0.12)
    arrow(7.1, 2.05, 8.3, 4.7, "show-routes", 0.35, -0.15)

    save_fig(fig, "diagrams/arch_diagram.png")

# 2. Component Interaction Diagram
def make_comp_diagram():
    fig, ax = plt.subplots(figsize=(10, 6.0))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 6.0)
    ax.axis('off')

    def rect_box(x, y, w, h, title, sub="", fc="#E8F1FA", ec="#1F4E79"):
        p = patches.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.05,rounding_size=0.12", facecolor=fc, edgecolor=ec, linewidth=1.5)
        ax.add_patch(p)
        if sub:
            ax.text(x + w/2, y + h*0.62, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')
            ax.text(x + w/2, y + h*0.30, sub, ha='center', va='center', fontsize=7.8, color='#334E68')
        else:
            ax.text(x + w/2, y + h/2, title, ha='center', va='center', fontsize=9.5, fontweight='bold', color='#102A43')

    def arrow(x1, y1, x2, y2, label="", lx=0, ly=0):
        ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                    arrowprops=dict(arrowstyle="-|>", color="#486581", lw=1.4, shrinkA=2, shrinkB=2))
        if label:
            ax.text((x1+x2)/2 + lx, (y1+y2)/2 + ly, label, ha='center', va='center', fontsize=7.5, color='#243B53',
                    bbox=dict(boxstyle="round,pad=0.12", facecolor="white", edgecolor="none", alpha=0.85))

    ax.text(5, 5.75, "C Module Component Interaction Diagram", ha='center', va='center', fontsize=12, fontweight='bold', color='#102A43')

    rect_box(4.0, 4.6, 2.0, 0.75, "main.c", "Entry & Lifecycle", fc="#E8F1FA", ec="#1F4E79")
    rect_box(0.8, 4.6, 2.0, 0.75, "cli.c", "CLI Arg Validation", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.2, 4.6, 2.0, 0.75, "output.c", "Result Formatting", fc="#EBF7EE", ec="#2E7D32")

    rect_box(0.8, 2.6, 2.2, 0.8, "config_parser.c", "cJSON File Parser", fc="#E8F1FA", ec="#1F4E79")
    rect_box(0.8, 0.8, 2.2, 0.65, "JSON Files", "interfaces / static_routes", fc="#FFF8E7", ec="#B26A00")

    rect_box(4.0, 2.6, 2.2, 0.8, "interface_manager.c", "Interface Records", fc="#E8F1FA", ec="#1F4E79")
    rect_box(4.0, 0.8, 2.2, 0.85, "route_manager.c", "Active Routing Table", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.2, 1.7, 2.1, 0.85, "routing_engine.c", "LPM Selection", fc="#E8F1FA", ec="#1F4E79")

    ax.text(7.2, 0.75, "Note: Configured static routes\nare logically separate from\nthe active routing table.", fontsize=7.6, color="#7B341E",
            bbox=dict(boxstyle="round,pad=0.3", facecolor="#FFFBEB", edgecolor="#D69E2E", lw=1))

    arrow(4.0, 5.05, 2.8, 5.05, "parse", 0, 0.16)
    arrow(2.8, 4.85, 4.0, 4.85, "cmd struct", 0, -0.18)

    arrow(4.4, 4.6, 2.3, 3.4, "load config", -0.35, 0.1)
    arrow(1.9, 1.45, 1.9, 2.6, "read JSON", 0.45, 0)

    arrow(3.0, 3.0, 4.0, 3.0, "iface records", 0, 0.16)
    arrow(2.4, 2.6, 4.0, 1.4, "static configs", -0.35, -0.12)

    arrow(5.1, 2.6, 5.1, 1.65, "state & prefix", 0.55, 0)
    arrow(6.2, 1.25, 7.2, 1.9, "active list", 0.1, -0.18)
    arrow(5.6, 4.6, 7.8, 2.55, "lookup IP", 0.45, 0.1)

    arrow(6.0, 4.95, 7.2, 4.95, "display", 0, 0.16)
    arrow(5.8, 3.4, 7.6, 4.6, "ifaces", -0.3, 0.12)
    arrow(6.2, 1.5, 8.0, 4.6, "routes", 0.45, -0.1)
    arrow(8.25, 2.55, 8.25, 4.6, "LPM result", 0.45, 0)

    save_fig(fig, "diagrams/comp_diagram.png")

def make_seq_diagram(filename, title, participants, messages, alt_box=None):
    n_p = len(participants)
    n_m = len(messages)
    width = max(9.5, n_p * 1.65)
    height = max(5.2, 1.6 + n_m * 0.48)

    fig, ax = plt.subplots(figsize=(width, height))
    ax.set_xlim(0, width)
    ax.set_ylim(0, height)
    ax.axis('off')

    ax.text(width/2, height - 0.32, title, ha='center', va='center', fontsize=11.5, fontweight='bold', color='#102A43')

    xs = [0.85 + i * ((width - 1.7) / (n_p - 1)) for i in range(n_p)]
    top_y = height - 0.85
    bot_y = 0.55

    if alt_box:
        s_idx, e_idx, lbl1, sp_idx, lbl2 = alt_box
        y_top_box = top_y - 0.45 - s_idx * 0.46 + 0.22
        y_bot_box = top_y - 0.45 - e_idx * 0.46 - 0.22
        y_mid_box = top_y - 0.45 - sp_idx * 0.46 + 0.22
        rect = patches.Rectangle((0.35, y_bot_box), width - 0.7, y_top_box - y_bot_box,
                                 facecolor="#F8FAFC", edgecolor="#627D98", linewidth=1.2, linestyle="--", zorder=1)
        ax.add_patch(rect)
        ax.plot([0.35, width - 0.35], [y_mid_box, y_mid_box], color="#627D98", linewidth=1.0, linestyle="--", zorder=2)
        ax.text(0.45, y_top_box - 0.14, f"alt [{lbl1}]", fontsize=7.5, fontweight='bold', color='#334E68', zorder=3)
        ax.text(0.45, y_mid_box - 0.14, f"[{lbl2}]", fontsize=7.5, fontweight='bold', color='#334E68', zorder=3)

    for idx, p in enumerate(participants):
        x = xs[idx]
        ax.plot([x, x], [bot_y + 0.22, top_y - 0.22], color="#9FB3C8", linestyle="--", linewidth=1.2, zorder=2)
        for y_box in [top_y, bot_y]:
            box = patches.FancyBboxPatch((x - 0.68, y_box - 0.2), 1.36, 0.4,
                                         boxstyle="round,pad=0.03,rounding_size=0.08",
                                         facecolor="#E8F1FA", edgecolor="#1F4E79", linewidth=1.3, zorder=4)
            ax.add_patch(box)
            ax.text(x, y_box, p, ha='center', va='center', fontsize=8.2, fontweight='bold', color='#102A43', zorder=5)

    for m_idx, (src, dst, text, dashed) in enumerate(messages):
        y = top_y - 0.55 - m_idx * 0.46
        x1, x2 = xs[src], xs[dst]
        ls = "--" if dashed else "-"
        if src == dst:
            loop_w = 0.45
            loop_h = 0.22
            ax.plot([x1, x1 + loop_w, x1 + loop_w, x1 + 0.04], [y + 0.08, y + 0.08, y - loop_h, y - loop_h],
                    color="#243B53", lw=1.2, ls=ls, zorder=4)
            ax.annotate("", xy=(x1, y - loop_h), xytext=(x1 + 0.12, y - loop_h),
                        arrowprops=dict(arrowstyle="-|>", color="#243B53", lw=1.2), zorder=5)
            ax.text(x1 + loop_w + 0.08, y - 0.06, text, ha='left', va='center', fontsize=7.5, color='#102A43',
                    bbox=dict(boxstyle="round,pad=0.1", facecolor="white", edgecolor="none", alpha=0.85), zorder=5)
        else:
            ax.annotate("", xy=(x2, y), xytext=(x1, y),
                        arrowprops=dict(arrowstyle="-|>", color="#243B53", lw=1.2, ls=ls, shrinkA=2, shrinkB=2), zorder=5)
            ax.text((x1 + x2)/2, y + 0.12, text, ha='center', va='center', fontsize=7.5, color='#102A43',
                    bbox=dict(boxstyle="round,pad=0.1", facecolor="white", edgecolor="none", alpha=0.85), zorder=5)

    save_fig(fig, filename)

make_arch_diagram()
make_comp_diagram()

make_seq_diagram(
    "diagrams/seq1_startup.png",
    "Sequence Diagram 1 — Program Startup and Command Dispatch",
    ["User", "main.c", "cli.c", "Command Handler"],
    [
        (0, 1, "1. Execute router_demo with args", False),
        (1, 2, "2. Parse argc / argv", False),
        (2, 2, "3. Validate command & options", False),
        (2, 1, "4. Parsed command & input dir", True),
        (1, 3, "5. Dispatch requested operation", False),
        (3, 1, "6. Operation result / status", True),
        (1, 1, "7. Release allocated resources", False),
        (1, 0, "8. Exit status", True),
    ]
)

make_seq_diagram(
    "diagrams/seq2_show_interfaces.png",
    "Sequence Diagram 2 — Show Interfaces (show-interfaces)",
    ["User", "main.c", "cli.c", "config_parser.c", "interface_manager.c", "output.c"],
    [
        (0, 1, "1. show-interfaces --input-dir ./sample", False),
        (1, 2, "2. Parse and validate arguments", False),
        (2, 1, "3. Command & input directory", True),
        (1, 3, "4. Load interfaces.json", False),
        (3, 3, "5. Parse & validate JSON", False),
        (3, 4, "6. Initialize interface records", False),
        (1, 4, "7. Request interface list & counters", False),
        (4, 1, "8. Interface records", True),
        (1, 5, "9. Format interface information", False),
        (5, 0, "10. Display state & RX/TX stats", True),
        (1, 0, "11. Free memory & exit", True),
    ]
)

make_seq_diagram(
    "diagrams/seq3_show_routes.png",
    "Sequence Diagram 3 — Build and Show Routing Table (show-routes)",
    ["User", "main.c", "config_parser.c", "interface_manager.c", "route_manager.c", "output.c"],
    [
        (0, 1, "1. show-routes --input-dir ./sample", False),
        (1, 2, "2. Load interfaces.json", False),
        (2, 3, "3. Initialize interface records", False),
        (1, 2, "4. Load static_routes.json", False),
        (2, 1, "5. Parsed static route configs", True),
        (1, 4, "6. Generate connected routes", False),
        (4, 3, "7. Query interface states & prefixes", False),
        (3, 4, "8. Active interface details", True),
        (4, 4, "9. Validate static routes & resolve next-hops", False),
        (4, 1, "10. Active routing table (linked list)", True),
        (1, 5, "11. Format routing table", False),
        (5, 0, "12. Display connected & static routes", True),
        (1, 0, "13. Free memory & exit", True),
    ]
)

make_seq_diagram(
    "diagrams/seq4_lookup.png",
    "Sequence Diagram 4 — Lookup and Explain-Lookup",
    ["User", "main.c", "cli.c", "config_parser.c", "interface_manager.c", "route_manager.c", "routing_engine.c", "output.c"],
    [
        (0, 1, "1. lookup / explain-lookup <dest_ip>", False),
        (1, 2, "2. Validate command & IPv4 address", False),
        (2, 1, "3. Validated command & IP", True),
        (1, 3, "4. Load interfaces.json & static_routes.json", False),
        (3, 4, "5. Initialize interfaces", False),
        (1, 5, "6. Build active routing table", False),
        (5, 4, "7. Verify interface & next-hop reachability", False),
        (5, 1, "8. Active route list", True),
        (1, 6, "9. Lookup destination in active routes", False),
        (6, 6, "10. Match prefixes & select LPM winner", False),
        (6, 1, "11. Winning route & candidate list", True),
        (1, 7, "12. Format concise lookup result", False),
        (7, 0, "13. Output winning route & egress", True),
        (1, 7, "14. Format candidates & selection reasoning", False),
        (7, 0, "15. Output matches, reason, or failure", True),
        (1, 0, "16. Free memory & exit", True),
    ],
    alt_box=(11, 14, "Command is lookup", 13, "Command is explain-lookup")
)

# Now build design.docx
doc = Document()

for section in doc.sections:
    section.top_margin = Inches(0.85)
    section.bottom_margin = Inches(0.85)
    section.left_margin = Inches(0.85)
    section.right_margin = Inches(0.85)

NAVY = RGBColor(16, 42, 67)
STEEL = RGBColor(31, 78, 121)
SLATE = RGBColor(72, 101, 129)
TEXT_DARK = RGBColor(36, 59, 83)
MUTED = RGBColor(98, 125, 152)

style_normal = doc.styles['Normal']
style_normal.font.name = 'Calibri'
style_normal.font.size = Pt(10.5)
style_normal.font.color.rgb = TEXT_DARK
style_normal.paragraph_format.space_after = Pt(6)
style_normal.paragraph_format.line_spacing = 1.15

def set_cell_bg(cell, hex_color):
    shading = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{hex_color}"/>')
    cell._tc.get_or_add_tcPr().append(shading)

def set_cell_margins(cell, top=100, bottom=100, left=140, right=140):
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = OxmlElement('w:tcMar')
    for m, val in [('top', top), ('bottom', bottom), ('left', left), ('right', right)]:
        node = OxmlElement(f'w:{m}')
        node.set(qn('w:w'), str(val))
        node.set(qn('w:type'), 'dxa')
        tcMar.append(node)
    tcPr.append(tcMar)

def set_table_borders(table, border_color="CBD5E1"):
    tblPr = table._tbl.tblPr
    borders = parse_xml(f'''
        <w:tblBorders {nsdecls("w")}>
            <w:top w:val="single" w:sz="6" w:space="0" w:color="{border_color}"/>
            <w:bottom w:val="single" w:sz="8" w:space="0" w:color="1F4E79"/>
            <w:left w:val="none"/>
            <w:right w:val="none"/>
            <w:insideH w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>
            <w:insideV w:val="none"/>
        </w:tblBorders>
    ''')
    tblPr.append(borders)

def add_bottom_border(paragraph, color="1F4E79", sz="12"):
    pPr = paragraph._p.get_or_add_pPr()
    pBdr = parse_xml(f'''
        <w:pBdr {nsdecls("w")}>
            <w:bottom w:val="single" w:sz="{sz}" w:space="4" w:color="{color}"/>
        </w:pBdr>
    ''')
    pPr.append(pBdr)

def add_h1(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(16)
    p.paragraph_format.space_after = Pt(6)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(15)
    run.font.bold = True
    run.font.color.rgb = NAVY
    add_bottom_border(p, color="1F4E79", sz="8")
    return p

def add_h2(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(12)
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(12.5)
    run.font.bold = True
    run.font.color.rgb = STEEL
    return p

def add_h3(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(8)
    p.paragraph_format.space_after = Pt(3)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(11)
    run.font.bold = True
    run.font.color.rgb = SLATE
    return p

def add_body(text, bold_prefix=None, space_after=6):
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(space_after)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_bullet(text, bold_prefix=None):
    p = doc.add_paragraph(style='List Bullet')
    p.paragraph_format.space_after = Pt(3)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_num(text, bold_prefix=None):
    p = doc.add_paragraph(style='List Number')
    p.paragraph_format.space_after = Pt(3)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_code_block(code_text):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.8)
    set_cell_bg(cell, "F1F5F9")
    set_cell_margins(cell, top=110, bottom=110, left=160, right=160)
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'''
        <w:tcBorders {nsdecls("w")}>
            <w:left w:val="single" w:sz="18" w:space="0" w:color="1F4E79"/>
            <w:top w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
            <w:bottom w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
            <w:right w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
        </w:tcBorders>
    ''')
    tcPr.append(borders)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.1
    r = p.add_run(code_text.strip())
    r.font.name = 'Consolas'
    r.font.size = Pt(9.5)
    r.font.color.rgb = RGBColor(15, 23, 42)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_callout(title, body):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.8)
    set_cell_bg(cell, "EFF6FF")
    set_cell_margins(cell, top=110, bottom=110, left=160, right=160)
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'''
        <w:tcBorders {nsdecls("w")}>
            <w:left w:val="single" w:sz="24" w:space="0" w:color="1F4E79"/>
            <w:top w:val="none"/>
            <w:bottom w:val="none"/>
            <w:right w:val="none"/>
        </w:tcBorders>
    ''')
    tcPr.append(borders)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    r1 = p.add_run(title + " ")
    r1.bold = True
    r1.font.color.rgb = NAVY
    r2 = p.add_run(body)
    r2.font.color.rgb = TEXT_DARK
    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_styled_table(headers, rows, col_widths=None):
    tbl = doc.add_table(rows=len(rows) + 1, cols=len(headers))
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_borders(tbl)

    hdr_row = tbl.rows[0]
    trPr = hdr_row._tr.get_or_add_trPr()
    trPr.append(parse_xml(f'<w:tblHeader {nsdecls("w")}/>'))
    trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))

    for j, h_text in enumerate(headers):
        cell = hdr_row.cells[j]
        if col_widths:
            cell.width = Inches(col_widths[j])
        set_cell_bg(cell, "1F4E79")
        set_cell_margins(cell, top=110, bottom=110, left=130, right=130)
        p = cell.paragraphs[0]
        p.paragraph_format.space_after = Pt(0)
        r = p.add_run(h_text)
        r.bold = True
        r.font.size = Pt(10)
        r.font.color.rgb = RGBColor(255, 255, 255)

    for i, row_data in enumerate(rows):
        row = tbl.rows[i + 1]
        r_trPr = row._tr.get_or_add_trPr()
        r_trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))
        bg = "F8FAFC" if i % 2 == 1 else "FFFFFF"
        for j, val in enumerate(row_data):
            cell = row.cells[j]
            if col_widths:
                cell.width = Inches(col_widths[j])
            set_cell_bg(cell, bg)
            set_cell_margins(cell, top=85, bottom=85, left=130, right=130)
            p = cell.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            r = p.add_run(val)
            r.font.size = Pt(9.5)
            if j == 0:
                r.bold = True
                r.font.color.rgb = NAVY
            else:
                r.font.color.rgb = TEXT_DARK

    doc.add_paragraph().paragraph_format.space_after = Pt(3)

def add_diagram(img_path, caption, width_in=6.6):
    p_img = doc.add_paragraph()
    p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_img.paragraph_format.space_before = Pt(6)
    p_img.paragraph_format.space_after = Pt(3)
    p_img.paragraph_format.keep_with_next = True
    run = p_img.add_run()
    run.add_picture(img_path, width=Inches(width_in))

    p_cap = doc.add_paragraph()
    p_cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_cap.paragraph_format.space_after = Pt(8)
    rc = p_cap.add_run(caption)
    rc.italic = True
    rc.font.size = Pt(9)
    rc.font.color.rgb = MUTED

header = doc.sections[0].header
hp = header.paragraphs[0]
hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
hrun = hp.add_run("VIRTUAL NETWORK ROUTER  |  SOFTWARE DESIGN DOCUMENT")
hrun.font.size = Pt(8.5)
hrun.font.color.rgb = MUTED

footer = doc.sections[0].footer
fp = footer.paragraphs[0]
fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
frun = fp.add_run("Version 1.0  •  Initial Design Baseline  •  C User-Space Implementation")
frun.font.size = Pt(8.5)
frun.font.color.rgb = MUTED

banner = doc.add_table(rows=1, cols=1)
banner.alignment = WD_TABLE_ALIGNMENT.CENTER
b_cell = banner.cell(0, 0)
b_cell.width = Inches(6.8)
set_cell_bg(b_cell, "102A43")
set_cell_margins(b_cell, top=220, bottom=220, left=240, right=240)

bp1 = b_cell.paragraphs[0]
bp1.paragraph_format.space_after = Pt(4)
br1 = bp1.add_run("SOFTWARE DESIGN DOCUMENT")
br1.font.size = Pt(10)
br1.font.bold = True
br1.font.color.rgb = RGBColor(147, 197, 253)

bp2 = b_cell.add_paragraph()
bp2.paragraph_format.space_after = Pt(6)
br2 = bp2.add_run("VIRTUAL NETWORK ROUTER")
br2.font.size = Pt(22)
br2.font.bold = True
br2.font.color.rgb = RGBColor(255, 255, 255)

bp3 = b_cell.add_paragraph()
bp3.paragraph_format.space_after = Pt(0)
br3 = bp3.add_run("Version 1.0  |  Initial Design Baseline  |  Implementation Language: C (Linux User Space)")
br3.font.size = Pt(10)
br3.font.color.rgb = RGBColor(203, 213, 225)

doc.add_paragraph().paragraph_format.space_after = Pt(4)

add_styled_table(
    ["Document Attribute", "Specification"],
    [
        ["System Name", "Virtual Network Router (router_demo)"],
        ["Document Status", "Initial Design Baseline (Pre-Implementation Review)"],
        ["Target Platform", "Linux User Space (GCC / Clang, Makefile build)"],
        ["Core Technologies", "C (C11/C99), cJSON Library, POSIX Sockets / IPv4"],
        ["Diagram Coverage", "1 Architecture Diagram, 1 Component Diagram, 4 Sequence Diagrams"]
    ],
    col_widths=[2.2, 4.6]
)

add_h1("1. Project Overview")

add_h2("1.1 Introduction")
add_body("The objective of this project is to implement a lightweight virtual network router in C within a Linux user-space environment. The application simulates core control-plane router functionality using configured network interfaces, automatically derived connected routes, and configured static routes.")
add_body("The router reads network topology and route definitions from local JSON configuration files, validates route reachability, constructs an active routing table, and exposes a Command-Line Interface (CLI) to inspect interfaces, view active routes, and perform IPv4 destination lookups with decision explanations.")
add_body("The application intentionally avoids kernel packet forwarding or physical NIC manipulation, focusing instead on accurate routing table construction, Longest Prefix Match (LPM) resolution, and transparent route-selection diagnostics.")

add_h2("1.2 Project Scope")

add_h3("Mandatory Requirements")
add_num("Read interface configuration and counters from interfaces.json.")
add_num("Read static route definitions from static_routes.json.")
add_num("Derive connected routes automatically from active interface IP addresses and CIDR subnet prefixes.")
add_num("Validate configured static routes against active interfaces and reachable next-hop subnets.")
add_num("Construct an active routing table containing only usable connected and static routes.")
add_num("Display interface administrative/operational states and basic RX/TX packet and byte statistics.")
add_num("Perform IPv4 Longest Prefix Match (LPM) route lookups.")
add_num("Provide an explain-lookup command detailing all matching prefix candidates, tie-breaking rules, and lookup failure reasons.")

add_h3("Out of Scope")
add_bullet("Actual data-plane packet forwarding or socket packet injection.")
add_bullet("Physical network interface access, raw sockets, or TAP/TUN device creation.")
add_bullet("Kernel modules or privileged networking system calls.")
add_bullet("Dynamic routing protocols (e.g., OSPF, BGP, RIP).")
add_bullet("IPv6 addressing and routing tables.")
add_bullet("Multiple VRFs or policy-based routing tables.")
add_bullet("DPDK and hugepages integration.")

add_h3("Future Enhancement")
add_body("Dynamic event processing (replay-events) is scoped as a bonus enhancement to be evaluated only after the mandatory baseline is completed and verified. Candidate event types include:")
add_bullet("Interface administrative or operational UP/DOWN state transitions.")
add_bullet("Dynamic static route addition and removal.")
add_bullet("Static next-hop reachability invalidation and recovery.")
add_bullet("Interface RX/TX packet and byte counter updates.")

add_h1("2. Design Decisions and Assumptions")
add_body("The following architectural and implementation parameters govern the initial baseline design:")

add_styled_table(
    ["Parameter", "Design Decision"],
    [
        ["Programming Language", "C"],
        ["JSON Parser", "cJSON"],
        ["Operating Environment", "Linux user space"],
        ["Compiler", "GCC / Clang"],
        ["Build System", "Makefile"],
        ["Routing Table Storage", "Singly linked list"],
        ["Address Family", "IPv4 only"],
        ["Routing Tables", "Single active routing table"],
        ["Execution Model", "Independent process per CLI command invocation"],
        ["Packet Forwarding", "Not implemented (control-plane simulation only)"],
        ["Connected Route Eligibility", "Administrative and operational interface states must both be UP"],
        ["Static Route (Next-Hop)", "Next-hop IP must be reachable through an active connected route"],
        ["Static Route (Interface)", "Specified egress interface must exist and have both states UP"],
        ["Primary Route Selection", "Longest Prefix Match (LPM)"],
        ["Equal-Prefix Tie-Break", "Lower numerical preference wins when preference values are configured"]
    ],
    col_widths=[2.4, 4.4]
)

add_callout("Design Note:", "The equal-prefix preference tie-breaking rule is an explicit implementation assumption to ensure deterministic route selection when identical CIDR prefixes exist.")

add_h2("2.1 Process and Configuration Lifecycle")
add_body("The application adopts a stateless, independent process execution model. Every CLI command launches a fresh instance of the router_demo executable, loads only the required configuration files from disk, executes the requested command, releases all heap-allocated memory, and exits cleanly.")
add_body("There is no persistent background daemon or shared inter-process memory between invocations. Any edits made to the JSON configuration files take effect immediately on the next CLI invocation.")

add_h3("Configuration Loading Requirements per Command")
add_styled_table(
    ["CLI Command", "Load interfaces.json", "Load static_routes.json", "Build Active Routing Table"],
    [
        ["show-interfaces", "Yes", "No", "No"],
        ["show-routes", "Yes", "Yes", "Yes"],
        ["lookup", "Yes", "Yes", "Yes"],
        ["explain-lookup", "Yes", "Yes", "Yes"]
    ],
    col_widths=[1.8, 1.6, 1.7, 1.7]
)
add_body("Because show-interfaces inspects only interface states and traffic counters, it bypasses static route parsing and routing table construction entirely.")

add_h1("3. System Architecture")

add_h2("3.1 Architecture Diagram")
add_body("The system is structured into seven logical layers separating CLI input handling, JSON configuration ingestion, state management, routing resolution, and output formatting.")

add_diagram("diagrams/arch_diagram.png", "Figure 1: High-Level System Architecture of the Virtual Network Router", width_in=6.7)

add_h2("3.2 Architecture Layers")
add_bullet("Accepts user commands (show-interfaces, show-routes, lookup, explain-lookup) and command-line flags from the terminal.", bold_prefix="CLI Layer: ")
add_bullet("Validates argument syntax, verifies target directories and IPv4 inputs, and dispatches execution to the appropriate subsystem.", bold_prefix="Command Processor: ")
add_bullet("Reads and validates interfaces.json and static_routes.json using the cJSON library.", bold_prefix="Configuration Parser: ")
add_bullet("Maintains interface records including interface name, IPv4 address/prefix, administrative/operational states, and RX/TX packet and byte counters.", bold_prefix="Interface Manager: ")
add_bullet("Derives connected routes from UP interfaces, validates static routes, resolves next hops, and constructs the active routing table.", bold_prefix="Route Manager: ")
add_bullet("Evaluates destination IPv4 addresses against active route prefixes, identifies all matching candidates, and selects the winning route via LPM.", bold_prefix="Routing Engine: ")
add_bullet("Formats interface tables, routing tables, concise lookup outputs, and detailed route-selection explanations for standard output.", bold_prefix="Output Formatter: ")

add_h1("4. Component Design and Interactions")

add_h2("4.1 Software Modules")
add_body("The codebase is modularized into cohesive C translation units with clear ownership boundaries:")

add_styled_table(
    ["Module", "Primary Responsibility"],
    [
        ["main.c", "Program entry point, top-level orchestration, and memory cleanup lifecycle"],
        ["cli.c", "Parse and validate command-line flags, subcommands, directories, and IP arguments"],
        ["config_parser.c", "Parse JSON files via cJSON, validate schemas/types, and populate internal structs"],
        ["interface_manager.c", "Store interface records, query states, and expose RX/TX interface counters"],
        ["route_manager.c", "Generate connected routes, validate static routes, and build the active routing table"],
        ["routing_engine.c", "Execute Longest Prefix Match (LPM) and return winning route and match candidates"],
        ["output.c", "Format and print tabular interface/route views, lookup results, and error diagnostics"]
    ],
    col_widths=[1.9, 4.9]
)

add_h2("4.2 Component Interaction Diagram")
add_body("Figure 2 illustrates compile-time and runtime dependencies across C modules, highlighting the logical separation between configured static routes and the validated active routing table.")

add_diagram("diagrams/comp_diagram.png", "Figure 2: C Module Component Interaction Diagram", width_in=6.7)

add_h2("4.3 Detailed Component Responsibilities")

add_h3("A. main.c")
add_bullet("Serves as the executable entry point and manages application lifecycle.")
add_bullet("Passes argc and argv to cli.c and inspects parsing/validation status.")
add_bullet("Coordinates configuration loading, manager initialization, and command execution.")
add_bullet("Guarantees deterministic release of all allocated structures prior to process exit.")

add_h3("B. cli.c")
add_bullet("Parses subcommands and options such as --input-dir <path>.")
add_bullet("Validates mandatory positional parameters (e.g., destination IPv4 for lookup commands).")
add_bullet("Populates a structured command request object returned to main.c.")

add_h3("C. config_parser.c")
add_bullet("Opens interfaces.json and static_routes.json from the target input directory.")
add_bullet("Parses JSON documents using cJSON and enforces required field presence and types.")
add_bullet("Translates raw JSON objects into strongly typed C interface and static route records.")

add_h3("D. interface_manager.c")
add_bullet("Maintains the collection of configured router interfaces.")
add_bullet("Provides fast interface lookup by name (e.g., eth0).")
add_bullet("Evaluates interface eligibility (both admin_state == UP and oper_state == UP).")

add_h3("E. route_manager.c")
add_bullet("Derives connected network prefixes by masking interface IP addresses with their CIDR prefix lengths.")
add_bullet("Validates static route entries by resolving next-hop IP addresses against active connected subnets or verifying explicit egress interfaces.")
add_bullet("Builds and maintains the active routing table as a linked list.")
add_callout("Logical Separation:", "Configured static routes and the active routing table are maintained separately. A static route whose next hop is unreachable or whose egress interface is DOWN remains in the configured list but is excluded from the active routing table.")

add_h3("F. routing_engine.c")
add_bullet("Accepts a parsed 32-bit IPv4 destination address and traverses the active routing table.")
add_bullet("Collects all active routes whose masked network prefix matches the destination.")
add_bullet("Selects the route with the highest prefix length, applying numerical preference tie-breaking on equal prefix lengths.")
add_bullet("Shares identical lookup logic across both lookup and explain-lookup commands.")

add_h3("G. output.c")
add_bullet("Renders human-readable tables for show-interfaces and show-routes.")
add_bullet("Prints concise winning route output for lookup and full candidate/reasoning breakdowns for explain-lookup.")
add_bullet("Formats standardized error and NO ROUTE FOUND diagnostics.")

add_h1("5. Data Structures")
add_body("Core router entities are represented using clean C structs. The active routing table is stored as a singly linked list to simplify dynamic insertion during route table construction.")

add_h2("5.1 Interface Structure")
add_styled_table(
    ["Field", "Data Type / Representation", "Description"],
    [
        ["name", "char[32]", "Interface identifier (e.g., eth0, eth1)"],
        ["ip_addr", "uint32_t / struct in_addr", "Configured IPv4 host address in network byte order"],
        ["prefix_len", "uint8_t", "CIDR subnet prefix length (0 to 32)"],
        ["admin_state", "enum / bool", "Administrative state (UP or DOWN)"],
        ["oper_state", "enum / bool", "Operational link state (UP or DOWN)"],
        ["rx_packets", "uint64_t", "Total received packet counter"],
        ["rx_bytes", "uint64_t", "Total received byte counter"],
        ["tx_packets", "uint64_t", "Total transmitted packet counter"],
        ["tx_bytes", "uint64_t", "Total transmitted byte counter"]
    ],
    col_widths=[1.6, 2.0, 3.2]
)

add_h2("5.2 Route Structure")
add_styled_table(
    ["Field", "Data Type / Representation", "Description"],
    [
        ["network_addr", "uint32_t / struct in_addr", "Masked IPv4 destination network prefix"],
        ["prefix_len", "uint8_t", "CIDR prefix length (0 to 32)"],
        ["type", "enum (CONNECTED, STATIC)", "Origin classification of the route"],
        ["has_next_hop", "bool", "Flag indicating whether a next-hop IPv4 is specified"],
        ["next_hop_ip", "uint32_t / struct in_addr", "Optional next-hop gateway IPv4 address"],
        ["egress_if", "char[32]", "Resolved outgoing interface name"],
        ["preference", "int32_t", "Route preference / administrative distance (lower wins)"],
        ["is_active", "bool", "Indicates whether the route passed validation for lookup"],
        ["next", "struct route_entry *", "Pointer to the next entry in the routing table linked list"]
    ],
    col_widths=[1.6, 2.0, 3.2]
)

add_h1("6. Routing Logic")

add_h2("6.1 Connected Route Derivation")
add_body("Connected routes are automatically generated for every interface whose administrative and operational states are both UP. The network address is calculated by applying a bitwise AND between the interface IPv4 address and its derived CIDR subnet mask.")
add_code_block("Interface      : eth0\nIP Prefix      : 10.0.0.1/24\nDerived Route  : 10.0.0.0/24  ->  Egress Interface: eth0 (Type: CONNECTED)")
add_body("If either admin_state or oper_state is DOWN, no connected route is installed into the active routing table.")

add_h2("6.2 Static Route Validation")
add_body("Static routes defined in static_routes.json support two next-hop resolution modes:")

add_h3("Mode 1: Next-Hop IP Address Resolution")
add_code_block('{\n    "prefix": "172.16.0.0/16",\n    "next_hop_ip": "192.168.1.254",\n    "preference": 10\n}')
add_body("Validation Rule: The configured next_hop_ip must fall within the subnet of an active connected route. If a matching active connected route exists, its egress interface is inherited by the static route. If the next hop is unreachable, the static route is marked inactive and excluded from the active routing table.")

add_h3("Mode 2: Direct Egress Interface Specification")
add_code_block('{\n    "prefix": "172.16.10.0/24",\n    "egress_interface": "eth0",\n    "preference": 20\n}')
add_body("Validation Rule: The named egress_interface must exist in the Interface Manager and must have both administrative and operational states UP. If the interface is missing or DOWN, the static route is marked inactive.")

add_h2("6.3 Longest Prefix Match (LPM)")
add_body("During lookup, the routing engine evaluates a destination IPv4 address against every entry in the active routing table using bitwise prefix masking:")
add_code_block("(destination_ip & subnet_mask) == network_address")
add_body("Among all matching active routes, the route with the largest prefix_len is selected as the winning route.")

add_h3("LPM Selection Example")
add_styled_table(
    ["Candidate Prefix", "Prefix Length", "Matches 172.16.10.5?", "Selection Outcome"],
    [
        ["172.16.0.0/16", "/16", "Yes (172.16.0.0 == 172.16.0.0)", "Candidate (Less Specific)"],
        ["172.16.10.0/24", "/24", "Yes (172.16.10.0 == 172.16.10.0)", "WINNER (Longest Prefix Match)"]
    ],
    col_widths=[1.7, 1.2, 2.1, 1.8]
)

add_h3("Tie-Breaking and Failure Behavior")
add_bullet("If two or more matching routes share the exact same longest prefix length, the route with the lower numerical preference value wins. Preference never overrides a longer prefix match.", bold_prefix="Equal Prefix Length: ")
add_bullet("If zero active routes match the destination IPv4 address, the engine returns NO ROUTE FOUND. The explain-lookup command additionally reports why candidate static routes were inactive or why no prefix matched.", bold_prefix="No Route Found: ")

add_h2("6.4 IPv4 Address Handling")
add_bullet("Parse dotted-decimal IPv4 strings strictly using inet_pton(AF_INET, ...).")
add_bullet("Perform all bitwise masking in consistent host or network byte order (using ntohl() / htonl()).")
add_bullet("Validate CIDR prefix lengths strictly within the inclusive range [0, 32].")
add_bullet("Handle edge-case prefix lengths /0 (mask 0x00000000, avoiding undefined 32-bit shift behavior in C) and /32 (mask 0xFFFFFFFF) explicitly.")

add_h1("7. CLI Command Sequence Diagrams")
add_body("The following four sequence diagrams specify the exact control flow across C modules for all mandatory CLI operations.")

add_h2("7.1 Sequence Diagram 1 — Program Startup and Command Dispatch")
add_body("Illustrates the common process lifecycle: argument parsing, command validation, handler dispatch, resource cleanup, and process termination.")
add_diagram("diagrams/seq1_startup.png", "Figure 3: Sequence Diagram 1 — Program Startup and Command Dispatch", width_in=6.5)
add_num("User invokes ./router_demo with a subcommand and options.")
add_num("main.c passes argc and argv to cli.c for syntactic validation.")
add_num("cli.c returns the parsed command structure and validated input directory.")
add_num("main.c dispatches execution to the target command workflow.")
add_num("Upon completion, main.c frees all allocated memory and returns an exit code.")

add_h2("7.2 Sequence Diagram 2 — Show Interfaces")
add_code_block("./router_demo show-interfaces --input-dir ./sample")
add_body("Loads interfaces.json, initializes interface records, and formats interface state and RX/TX counters without loading static routes.")
add_diagram("diagrams/seq2_show_interfaces.png", "Figure 4: Sequence Diagram 2 — Show Interfaces Execution Flow", width_in=6.7)

add_h2("7.3 Sequence Diagram 3 — Build and Show Routing Table")
add_code_block("./router_demo show-routes --input-dir ./sample")
add_body("Loads both JSON configuration files, derives connected routes from active interfaces, validates static routes, builds the active routing table, and renders the table.")
add_diagram("diagrams/seq3_show_routes.png", "Figure 5: Sequence Diagram 3 — Build and Show Routing Table Execution Flow", width_in=6.7)

add_h2("7.4 Sequence Diagram 4 — Lookup and Explain-Lookup")
add_code_block("./router_demo lookup 172.16.10.5 --input-dir ./sample\n./router_demo explain-lookup 172.16.10.5 --input-dir ./sample")
add_body("Executes the shared routing table construction and LPM engine, branching at output formatting to display either concise winning route details (lookup) or full candidate evaluation and reasoning (explain-lookup).")
add_diagram("diagrams/seq4_lookup.png", "Figure 6: Sequence Diagram 4 — Lookup and Explain-Lookup Execution Flow", width_in=6.8)

add_h1("8. Error Handling and Validation")
add_body("The application validates all CLI arguments, file paths, JSON schemas, and IP prefixes early, halting execution with clear diagnostic messages rather than operating on partial or corrupted state.")

add_styled_table(
    ["Error Condition", "Expected System Behavior"],
    [
        ["Invalid CLI command or flags", "Print CLI usage summary to stderr and exit with non-zero status"],
        ["Missing or unreadable --input-dir", "Report directory access error and terminate cleanly"],
        ["Missing JSON configuration file", "Report missing file path error and terminate cleanly"],
        ["Malformed JSON syntax", "Report cJSON parsing error and abort without partial state"],
        ["Missing required JSON fields", "Report schema validation error and reject configuration"],
        ["Invalid interface IPv4 string", "Reject malformed IP address and report configuration error"],
        ["Invalid CIDR prefix length (<0 or >32)", "Reject out-of-range prefix length and report validation error"],
        ["Unknown static egress interface", "Mark static route inactive; exclude from active routing table"],
        ["Static egress interface is DOWN", "Mark static route inactive; exclude from active routing table"],
        ["Unreachable static next-hop IP", "Mark static route inactive; exclude from active routing table"],
        ["Invalid destination IP in lookup", "Report invalid target IPv4 address error and exit"],
        ["No matching route in active table", "Display NO ROUTE FOUND (plus diagnostic reason in explain-lookup)"]
    ],
    col_widths=[2.5, 4.3]
)

add_h1("9. Build and Execution Interface")
add_body("The project compiles via a standard Makefile into a single Linux user-space binary named router_demo.")

add_code_block("# Build executable\nmake\n\n# Inspect configured interfaces and statistics\n./router_demo show-interfaces --input-dir ./sample\n\n# Build and display active routing table\n./router_demo show-routes --input-dir ./sample\n\n# Perform concise LPM lookup\n./router_demo lookup 172.16.10.5 --input-dir ./sample\n\n# Perform detailed LPM lookup with selection explanation\n./router_demo explain-lookup 172.16.10.5 --input-dir ./sample")

add_h1("10. Testing and Validation Approach")
add_body("A structured verification matrix will validate each module and end-to-end CLI command against normal, boundary, and error scenarios:")

add_styled_table(
    ["Test ID", "Test Scenario", "Expected Result"],
    [
        ["TC01", "Valid interfaces.json input", "All interface records and counters parsed accurately"],
        ["TC02", "Malformed or invalid interfaces.json", "Meaningful parsing error reported; clean exit"],
        ["TC03", "Interface RX/TX statistics display", "Accurate packet and byte counters formatted in output"],
        ["TC04", "Connected route derivation", "Correct masked network prefix derived for UP interfaces"],
        ["TC05", "Static route with reachable next-hop IP", "Static route validated and added to active routing table"],
        ["TC06", "Static route with UP egress interface", "Static route validated and added to active routing table"],
        ["TC07", "Static route with unreachable next hop", "Route marked inactive and excluded from active table"],
        ["TC08", "Static route with DOWN egress interface", "Route marked inactive and excluded from active table"],
        ["TC09", "Destination matching connected route", "Connected route selected with correct egress interface"],
        ["TC10", "Destination matching static route", "Static route selected with resolved next-hop/egress"],
        ["TC11", "Multiple overlapping matching prefixes", "Longest prefix (/24 over /16) selected via LPM"],
        ["TC12", "Destination with no matching route", "NO ROUTE FOUND displayed cleanly"],
        ["TC13", "Equal-prefix length candidate routes", "Lower numerical preference tie-breaker applied"],
        ["TC14", "Invalid destination IPv4 lookup input", "Input validation error displayed"],
        ["TC15", "Invalid CIDR prefix length in JSON", "Configuration validation error reported"],
        ["TC16", "Default route (/0) prefix handling", "Zero-mask handled safely without shift overflow"],
        ["TC17", "Host route (/32) prefix handling", "Exact 32-bit host match verified"]
    ],
    col_widths=[0.9, 2.7, 3.2]
)

add_body("For every executed test case, test inputs, expected outputs, actual outputs, pass/fail status, defect logs, and corrective actions will be recorded.")

add_h1("11. Future Enhancement — Dynamic Event Processing")
add_body("Dynamic event replay is deferred until all mandatory functionality is verified. If implemented, an event_manager module will ingest sequential state transitions from events.json:")

add_styled_table(
    ["Event Type", "Expected State Transition"],
    [
        ["Interface UP / DOWN", "Toggle interface operational state and trigger route table recalculation"],
        ["Static Route Addition", "Insert new configured static route and evaluate reachability"],
        ["Static Route Removal", "Remove static route from configuration and rebuild active table"],
        ["Static Next-Hop Unreachable", "Transition dependent static routes to inactive state"],
        ["Interface Counter Update", "Increment interface RX/TX packet and byte statistics"]
    ],
    col_widths=[2.4, 4.4]
)

add_body("Whenever an event modifies interface or route state, the Route Manager will recompute the active routing table so subsequent lookups reflect the latest topology.")

add_h1("12. Conclusion")
add_body("This Software Design Document establishes the baseline architecture, C module responsibilities, data structures, routing algorithms, and verification strategy for the Virtual Network Router.")
add_body("By decoupling CLI parsing, JSON ingestion, interface state management, route validation, and LPM lookup execution, the design ensures clean module boundaries, deterministic memory management, and straightforward testability. Implementation will proceed following review and sign-off of this baseline document.")

doc.save("design.docx")
print("Generated design.docx successfully.")


```

```text
Generated design.docx successfully.


```

Your DOCX file is ready


### What's Included in `design.docx`

* **Document Banner & Metadata Table:** Structured header block detailing system specifications, C user-space environment, and baseline status.


* **Complete 12-Section Software Design Specification:** Covers project overview, scope, design decisions and assumptions, stateless CLI lifecycle, C module responsibilities (`main.c`, `cli.c`, `config_parser.c`, `interface_manager.c`, `route_manager.c`, `routing_engine.c`, `output.c`), data structures, connected/static route logic, Longest Prefix Match (LPM) rules, error handling, build/CLI usage, a 17-case test plan (`TC01`–`TC17`), and future dynamic event enhancements.


* **6 Embedded Architectural & Sequence Diagrams:** Rendered and embedded directly into the document (High-Level System Architecture, C Module Component Interaction Diagram, and all 4 CLI Command Sequence Diagrams).

### User
Generate the test document : in docx format.
 Write test cases - Have the test cases first and implement the tests once the project is ready to execute. This will help to understand and execute the project in better way. Provide as much as detail possible for each test cases. Goal is to have all the test cases with details before jumping into project implementation, more tests can be added later only if anything missed or required at the end.

### Assistant
```python
import os
import matplotlib.pyplot as plt
import matplotlib.patches as patches
from docx import Document
from docx.shared import Inches, Pt, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml import OxmlElement, parse_xml
from docx.oxml.ns import nsdecls, qn

os.makedirs("test_diagrams", exist_ok=True)

def save_fig(fig, path):
    fig.savefig(path, dpi=220, bbox_inches='tight', facecolor='white', edgecolor='none')
    plt.close(fig)

def make_test_harness_diagram():
    fig, ax = plt.subplots(figsize=(10, 4.8))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 4.8)
    ax.axis('off')

    def rect_box(x, y, w, h, title, sub="", fc="#E8F1FA", ec="#1F4E79"):
        p = patches.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.04,rounding_size=0.10", facecolor=fc, edgecolor=ec, linewidth=1.5)
        ax.add_patch(p)
        if sub:
            ax.text(x + w/2, y + h*0.64, title, ha='center', va='center', fontsize=9, fontweight='bold', color='#102A43')
            ax.text(x + w/2, y + h*0.30, sub, ha='center', va='center', fontsize=7.5, color='#334E68')
        else:
            ax.text(x + w/2, y + h/2, title, ha='center', va='center', fontsize=9, fontweight='bold', color='#102A43')

    def arrow(x1, y1, x2, y2, label="", lx=0, ly=0.14):
        ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                    arrowprops=dict(arrowstyle="-|>", color="#334E68", lw=1.4, shrinkA=2, shrinkB=2))
        if label:
            ax.text((x1+x2)/2 + lx, (y1+y2)/2 + ly, label, ha='center', va='center', fontsize=7.3, color='#102A43',
                    bbox=dict(boxstyle="round,pad=0.12", facecolor="white", edgecolor="none", alpha=0.85))

    ax.text(5, 4.52, "Pre-Implementation Test Harness & Fixture Execution Architecture", ha='center', va='center', fontsize=11.5, fontweight='bold', color='#102A43')

    rect_box(0.4, 2.8, 2.1, 0.9, "Test Fixtures", "interfaces.json & static_routes.json", fc="#FFF8E7", ec="#B26A00")
    rect_box(3.3, 2.8, 2.4, 0.9, "Test Runner / Script", "Automated CLI & Unit Suite", fc="#E8F1FA", ec="#1F4E79")
    rect_box(6.6, 2.8, 3.0, 0.9, "router_demo Binary", "Stateless Process per Command", fc="#EBF7EE", ec="#2E7D32")

    rect_box(0.4, 0.7, 2.8, 1.0, "Golden Expected Outputs", "Stdout, Stderr & Exit Codes", fc="#F0F4F8", ec="#486581")
    rect_box(3.8, 0.7, 2.8, 1.0, "Assertion & Diff Verifier", "Pass/Fail, Leak Check & Logs", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.2, 0.7, 2.4, 1.0, "Defect & Traceability Log", "TC01-TC24 Audit Record", fc="#FFF8E7", ec="#B26A00")

    arrow(2.5, 3.25, 3.3, 3.25, "fixtures", 0, 0.15)
    arrow(5.7, 3.25, 6.6, 3.25, "CLI args", 0, 0.15)
    ax.annotate("", xy=(5.7, 3.0), xytext=(6.6, 3.0),
                arrowprops=dict(arrowstyle="-|>", color="#2E7D32", lw=1.2, ls="--"))
    ax.text(6.15, 2.82, "stdout/stderr/rc", ha='center', va='center', fontsize=7.0, color='#2E7D32')

    arrow(3.2, 1.2, 3.8, 1.2, "expected", 0, 0.15)
    arrow(4.5, 2.8, 5.2, 1.7, "actual output", 0.45, 0.05)
    arrow(6.6, 1.2, 7.2, 1.2, "results", 0, 0.15)

    save_fig(fig, "test_diagrams/test_harness.png")

def make_lpm_decision_diagram():
    fig, ax = plt.subplots(figsize=(10, 4.4))
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 4.4)
    ax.axis('off')

    def rect_box(x, y, w, h, title, sub="", fc="#E8F1FA", ec="#1F4E79"):
        p = patches.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.04,rounding_size=0.10", facecolor=fc, edgecolor=ec, linewidth=1.4)
        ax.add_patch(p)
        if sub:
            ax.text(x + w/2, y + h*0.64, title, ha='center', va='center', fontsize=8.5, fontweight='bold', color='#102A43')
            ax.text(x + w/2, y + h*0.30, sub, ha='center', va='center', fontsize=7.2, color='#334E68')
        else:
            ax.text(x + w/2, y + h/2, title, ha='center', va='center', fontsize=8.5, fontweight='bold', color='#102A43')

    def arrow(x1, y1, x2, y2, label="", lx=0, ly=0.13):
        ax.annotate("", xy=(x2, y2), xytext=(x1, y1),
                    arrowprops=dict(arrowstyle="-|>", color="#334E68", lw=1.3, shrinkA=2, shrinkB=2))
        if label:
            ax.text((x1+x2)/2 + lx, (y1+y2)/2 + ly, label, ha='center', va='center', fontsize=7.2, color='#102A43',
                    bbox=dict(boxstyle="round,pad=0.1", facecolor="white", edgecolor="none", alpha=0.85))

    ax.text(5, 4.15, "Route Validation & LPM Test Verification Decision Flow", ha='center', va='center', fontsize=11, fontweight='bold', color='#102A43')

    rect_box(0.3, 2.5, 2.0, 0.85, "Interface Check", "admin=UP & oper=UP?", fc="#E8F1FA", ec="#1F4E79")
    rect_box(2.8, 2.5, 2.1, 0.85, "Connected Route", "Mask IP; add if UP", fc="#EBF7EE", ec="#2E7D32")
    rect_box(5.4, 2.5, 2.1, 0.85, "Static Route Check", "Next-hop or IF UP?", fc="#E8F1FA", ec="#1F4E79")
    rect_box(7.9, 2.5, 1.8, 0.85, "Active Table", "Usable routes only", fc="#EBF7EE", ec="#2E7D32")

    rect_box(0.5, 0.55, 2.4, 0.85, "Inactive / Excluded", "Stays in config; skipped", fc="#FFF5F5", ec="#C53030")
    rect_box(3.5, 0.55, 2.8, 0.85, "LPM Candidate Filter", "(dst & mask) == net", fc="#E8F1FA", ec="#1F4E79")
    rect_box(6.9, 0.55, 2.7, 0.85, "Winner & Tie-Break", "Max prefix; min pref", fc="#FFF8E7", ec="#B26A00")

    arrow(2.3, 2.92, 2.8, 2.92, "Yes", 0, 0.14)
    arrow(1.3, 2.5, 1.3, 1.4, "No", 0.25, 0)
    arrow(4.9, 2.92, 5.4, 2.92, "derived", 0, 0.14)
    arrow(7.5, 2.92, 7.9, 2.92, "valid", 0, 0.14)
    arrow(6.45, 2.5, 2.4, 1.4, "invalid/down", -0.3, 0.1)

    arrow(8.8, 2.5, 5.2, 1.4, "lookup IP", 0.35, 0.1)
    arrow(6.3, 0.98, 6.9, 0.98, "matches", 0, 0.14)

    save_fig(fig, "test_diagrams/lpm_flow.png")

make_test_harness_diagram()
make_lpm_decision_diagram()

doc = Document()

for section in doc.sections:
    section.top_margin = Inches(0.8)
    section.bottom_margin = Inches(0.8)
    section.left_margin = Inches(0.8)
    section.right_margin = Inches(0.8)

NAVY = RGBColor(16, 42, 67)
STEEL = RGBColor(31, 78, 121)
SLATE = RGBColor(72, 101, 129)
TEXT_DARK = RGBColor(36, 59, 83)
MUTED = RGBColor(98, 125, 152)

style_normal = doc.styles['Normal']
style_normal.font.name = 'Calibri'
style_normal.font.size = Pt(10)
style_normal.font.color.rgb = TEXT_DARK
style_normal.paragraph_format.space_after = Pt(5)
style_normal.paragraph_format.line_spacing = 1.15

def set_cell_bg(cell, hex_color):
    shading = parse_xml(f'<w:shd {nsdecls("w")} w:fill="{hex_color}"/>')
    cell._tc.get_or_add_tcPr().append(shading)

def set_cell_margins(cell, top=85, bottom=85, left=120, right=120):
    tcPr = cell._tc.get_or_add_tcPr()
    tcMar = OxmlElement('w:tcMar')
    for m, val in [('top', top), ('bottom', bottom), ('left', left), ('right', right)]:
        node = OxmlElement(f'w:{m}')
        node.set(qn('w:w'), str(val))
        node.set(qn('w:type'), 'dxa')
        tcMar.append(node)
    tcPr.append(tcMar)

def set_table_borders(table, border_color="CBD5E1"):
    tblPr = table._tbl.tblPr
    borders = parse_xml(f'''
        <w:tblBorders {nsdecls("w")}>
            <w:top w:val="single" w:sz="6" w:space="0" w:color="{border_color}"/>
            <w:bottom w:val="single" w:sz="8" w:space="0" w:color="1F4E79"/>
            <w:left w:val="none"/>
            <w:right w:val="none"/>
            <w:insideH w:val="single" w:sz="4" w:space="0" w:color="{border_color}"/>
            <w:insideV w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
        </w:tblBorders>
    ''')
    tblPr.append(borders)

def add_bottom_border(paragraph, color="1F4E79", sz="8"):
    pPr = paragraph._p.get_or_add_pPr()
    pBdr = parse_xml(f'''
        <w:pBdr {nsdecls("w")}>
            <w:bottom w:val="single" w:sz="{sz}" w:space="3" w:color="{color}"/>
        </w:pBdr>
    ''')
    pPr.append(pBdr)

def add_h1(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(14)
    p.paragraph_format.space_after = Pt(5)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(14.5)
    run.font.bold = True
    run.font.color.rgb = NAVY
    add_bottom_border(p)
    return p

def add_h2(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(11)
    p.paragraph_format.space_after = Pt(4)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(12)
    run.font.bold = True
    run.font.color.rgb = STEEL
    return p

def add_h3(text):
    p = doc.add_paragraph()
    p.paragraph_format.space_before = Pt(7)
    p.paragraph_format.space_after = Pt(2)
    p.paragraph_format.keep_with_next = True
    run = p.add_run(text)
    run.font.name = 'Calibri'
    run.font.size = Pt(10.5)
    run.font.bold = True
    run.font.color.rgb = SLATE
    return p

def add_body(text, bold_prefix=None, space_after=5):
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(space_after)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_bullet(text, bold_prefix=None):
    p = doc.add_paragraph(style='List Bullet')
    p.paragraph_format.space_after = Pt(2.5)
    if bold_prefix:
        r_pre = p.add_run(bold_prefix)
        r_pre.bold = True
        r_pre.font.color.rgb = NAVY
    p.add_run(text)
    return p

def add_code_block(code_text):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.9)
    set_cell_bg(cell, "F1F5F9")
    set_cell_margins(cell, top=85, bottom=85, left=140, right=140)
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'''
        <w:tcBorders {nsdecls("w")}>
            <w:left w:val="single" w:sz="18" w:space="0" w:color="1F4E79"/>
            <w:top w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
            <w:bottom w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
            <w:right w:val="single" w:sz="4" w:space="0" w:color="E2E8F0"/>
        </w:tcBorders>
    ''')
    tcPr.append(borders)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    p.paragraph_format.line_spacing = 1.08
    r = p.add_run(code_text.strip())
    r.font.name = 'Consolas'
    r.font.size = Pt(9)
    r.font.color.rgb = RGBColor(15, 23, 42)
    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_callout(title, body):
    tbl = doc.add_table(rows=1, cols=1)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    cell = tbl.cell(0, 0)
    cell.width = Inches(6.9)
    set_cell_bg(cell, "EFF6FF")
    set_cell_margins(cell, top=90, bottom=90, left=140, right=140)
    tcPr = cell._tc.get_or_add_tcPr()
    borders = parse_xml(f'''
        <w:tcBorders {nsdecls("w")}>
            <w:left w:val="single" w:sz="24" w:space="0" w:color="1F4E79"/>
            <w:top w:val="none"/>
            <w:bottom w:val="none"/>
            <w:right w:val="none"/>
        </w:tcBorders>
    ''')
    tcPr.append(borders)
    p = cell.paragraphs[0]
    p.paragraph_format.space_after = Pt(0)
    r1 = p.add_run(title + " ")
    r1.bold = True
    r1.font.color.rgb = NAVY
    r2 = p.add_run(body)
    r2.font.color.rgb = TEXT_DARK
    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_styled_table(headers, rows, col_widths=None):
    tbl = doc.add_table(rows=len(rows) + 1, cols=len(headers))
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_borders(tbl)

    hdr_row = tbl.rows[0]
    trPr = hdr_row._tr.get_or_add_trPr()
    trPr.append(parse_xml(f'<w:tblHeader {nsdecls("w")}/>'))
    trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))

    for j, h_text in enumerate(headers):
        cell = hdr_row.cells[j]
        if col_widths:
            cell.width = Inches(col_widths[j])
        set_cell_bg(cell, "1F4E79")
        set_cell_margins(cell, top=95, bottom=95, left=110, right=110)
        p = cell.paragraphs[0]
        p.paragraph_format.space_after = Pt(0)
        r = p.add_run(h_text)
        r.bold = True
        r.font.size = Pt(9.5)
        r.font.color.rgb = RGBColor(255, 255, 255)

    for i, row_data in enumerate(rows):
        row = tbl.rows[i + 1]
        r_trPr = row._tr.get_or_add_trPr()
        r_trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))
        bg = "F8FAFC" if i % 2 == 1 else "FFFFFF"
        for j, val in enumerate(row_data):
            cell = row.cells[j]
            if col_widths:
                cell.width = Inches(col_widths[j])
            set_cell_bg(cell, bg)
            set_cell_margins(cell, top=75, bottom=75, left=110, right=110)
            p = cell.paragraphs[0]
            p.paragraph_format.space_after = Pt(0)
            r = p.add_run(val)
            r.font.size = Pt(9)
            if j == 0:
                r.bold = True
                r.font.color.rgb = NAVY
            else:
                r.font.color.rgb = TEXT_DARK

    doc.add_paragraph().paragraph_format.space_after = Pt(2)

def add_tc_card(tc_id, title, category, priority, modules, precond, cmd_or_input, steps, expected, pass_criteria, notes):
    tbl = doc.add_table(rows=6, cols=2)
    tbl.alignment = WD_TABLE_ALIGNMENT.CENTER
    set_table_borders(tbl)

    # Row 0: Header banner across both columns
    c0 = tbl.cell(0, 0).merge(tbl.cell(0, 1))
    c0.width = Inches(6.9)
    set_cell_bg(c0, "102A43")
    set_cell_margins(c0, top=80, bottom=80, left=120, right=120)
    trPr0 = tbl.rows[0]._tr.get_or_add_trPr()
    trPr0.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))
    p0 = c0.paragraphs[0]
    p0.paragraph_format.space_after = Pt(0)
    r_id = p0.add_run(f"{tc_id}  |  ")
    r_id.bold = True
    r_id.font.size = Pt(10)
    r_id.font.color.rgb = RGBColor(147, 197, 253)
    r_title = p0.add_run(title)
    r_title.bold = True
    r_title.font.size = Pt(10)
    r_title.font.color.rgb = RGBColor(255, 255, 255)

    meta_pairs = [
        ("Category & Priority", f"{category}  |  Priority: {priority}  |  Target Modules: {modules}"),
        ("Preconditions", precond),
        ("Test Input & Command", cmd_or_input),
        ("Execution Steps", steps),
        ("Expected Result & Pass Criteria", f"{expected}\nPass Criteria: {pass_criteria}"),
    ]
    if notes:
        meta_pairs.append(("Design / Edge-Case Notes", notes))

    # Resize table rows if needed
    while len(tbl.rows) < len(meta_pairs) + 1:
        tbl.add_row()

    for idx, (label, val) in enumerate(meta_pairs):
        row = tbl.rows[idx + 1]
        r_trPr = row._tr.get_or_add_trPr()
        r_trPr.append(parse_xml(f'<w:cantSplit {nsdecls("w")}/>'))
        bg = "F8FAFC" if idx % 2 == 0 else "FFFFFF"

        left_cell = row.cells[0]
        right_cell = row.cells[1]
        left_cell.width = Inches(1.75)
        right_cell.width = Inches(5.15)
        set_cell_bg(left_cell, "EFF6FF")
        set_cell_bg(right_cell, bg)
        set_cell_margins(left_cell, top=65, bottom=65, left=100, right=100)
        set_cell_margins(right_cell, top=65, bottom=65, left=100, right=100)

        pl = left_cell.paragraphs[0]
        pl.paragraph_format.space_after = Pt(0)
        rl = pl.add_run(label)
        rl.bold = True
        rl.font.size = Pt(9)
        rl.font.color.rgb = STEEL

        pr = right_cell.paragraphs[0]
        pr.paragraph_format.space_after = Pt(0)
        pr.paragraph_format.line_spacing = 1.12
        rr = pr.add_run(val)
        rr.font.size = Pt(9)
        rr.font.color.rgb = TEXT_DARK

    doc.add_paragraph().paragraph_format.space_after = Pt(3)

def add_diagram(img_path, caption, width_in=6.7):
    p_img = doc.add_paragraph()
    p_img.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_img.paragraph_format.space_before = Pt(5)
    p_img.paragraph_format.space_after = Pt(2)
    p_img.paragraph_format.keep_with_next = True
    p_img.add_run().add_picture(img_path, width=Inches(width_in))

    p_cap = doc.add_paragraph()
    p_cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
    p_cap.paragraph_format.space_after = Pt(7)
    rc = p_cap.add_run(caption)
    rc.italic = True
    rc.font.size = Pt(9)
    rc.font.color.rgb = MUTED

# Header & Footer
header = doc.sections[0].header
hp = header.paragraphs[0]
hp.alignment = WD_ALIGN_PARAGRAPH.RIGHT
hrun = hp.add_run("VIRTUAL NETWORK ROUTER  |  PRE-IMPLEMENTATION TEST SPECIFICATION")
hrun.font.size = Pt(8.5)
hrun.font.color.rgb = MUTED

footer = doc.sections[0].footer
fp = footer.paragraphs[0]
fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
frun = fp.add_run("Version 1.0  •  Test-First Baseline (TC01–TC24)  •  Execution Post-Implementation")
frun.font.size = Pt(8.5)
frun.font.color.rgb = MUTED

# Banner
banner = doc.add_table(rows=1, cols=1)
banner.alignment = WD_TABLE_ALIGNMENT.CENTER
b_cell = banner.cell(0, 0)
b_cell.width = Inches(6.9)
set_cell_bg(b_cell, "102A43")
set_cell_margins(b_cell, top=200, bottom=200, left=220, right=220)

bp1 = b_cell.paragraphs[0]
bp1.paragraph_format.space_after = Pt(4)
br1 = bp1.add_run("PRE-IMPLEMENTATION TEST SPECIFICATION & EXECUTION PLAN")
br1.font.size = Pt(10)
br1.font.bold = True
br1.font.color.rgb = RGBColor(147, 197, 253)

bp2 = b_cell.add_paragraph()
bp2.paragraph_format.space_after = Pt(6)
br2 = bp2.add_run("VIRTUAL NETWORK ROUTER (router_demo)")
br2.font.size = Pt(21)
br2.font.bold = True
br2.font.color.rgb = RGBColor(255, 255, 255)

bp3 = b_cell.add_paragraph()
bp3.paragraph_format.space_after = Pt(0)
br3 = bp3.add_run("Test-First Design Baseline  |  24 Detailed Test Cases (TC01–TC24)  |  C User-Space Environment")
br3.font.size = Pt(10)
br3.font.color.rgb = RGBColor(203, 213, 225)

doc.add_paragraph().paragraph_format.space_after = Pt(3)

add_styled_table(
    ["Specification Attribute", "Details"],
    [
        ["Target System", "Virtual Network Router (router_demo) in C on Linux user space"],
        ["Document Purpose", "Complete pre-implementation test suite authored prior to writing C code"],
        ["Execution Timing", "Test scripts and fixtures are implemented/executed once router_demo is built"],
        ["Test Coverage", "24 detailed test cases (TC01–TC24) covering CLI, JSON parsing, interfaces, static/connected routes, IPv4/CIDR boundaries, LPM, explain-lookup, lifecycle, and bonus event handling"],
        ["Extension Policy", "Additional test cases will be added only if gaps or new requirements emerge"]
    ],
    col_widths=[2.1, 4.8]
)

# SECTION 1
add_h1("1. Test-First Strategy & Purpose")
add_body("This test document defines the complete verification specification for the Virtual Network Router before implementation begins. Authoring detailed test cases upfront clarifies ambiguous requirements, locks down boundary behaviors (such as /0 and /32 prefixes, UP/DOWN interface states, static route next-hop resolution, and equal-prefix tie-breaking), and gives developers an objective contract to build against.")
add_body("Actual test automation scripts and fixture execution will take place once the router_demo binary and its C modules (main.c, cli.c, config_parser.c, interface_manager.c, route_manager.c, routing_engine.c, output.c) are implemented. Additional test cases will only be introduced at the end if a genuine edge case or requirement was missed during initial design.")

add_callout("Test-First Rule:", "Treat every expected output, exit code, and validation rule in TC01–TC24 as an acceptance requirement during C implementation. Only append new test IDs (e.g., TC25+) if an overlooked scenario is discovered.")

add_diagram("test_diagrams/test_harness.png", "Figure 1: Planned Pre-Implementation Test Harness and Verification Workflow", width_in=6.7)

# SECTION 2
add_h1("2. Test Environment, Fixtures & Execution Protocol")

add_h2("2.1 Environment & Build Assumptions")
add_bullet("Linux user-space environment with GCC or Clang and GNU Make.")
add_bullet("External cJSON library linked cleanly during Makefile compilation.")
add_bullet("Stateless independent process model: each CLI command runs as a separate process, loads required JSON files from --input-dir, executes, frees memory, and exits.")
add_bullet("Memory leak and undefined-behavior checks (such as AddressSanitizer / LeakSanitizer or Valgrind) recommended during post-implementation test execution.")

add_h2("2.2 Standard Fixture Layout")
add_body("Each test scenario uses an isolated fixture directory (for example, ./tests/fixtures/tc01/) containing tailored versions of interfaces.json and static_routes.json (and events.json for bonus scenarios).")
add_code_block("tests/\n├── fixtures/\n│   ├── tc01_valid_ifaces/interfaces.json\n│   ├── tc02_malformed_json/interfaces.json\n│   ├── tc05_static_nexthop/  {interfaces.json, static_routes.json}\n│   ├── tc11_lpm_overlap/   {interfaces.json, static_routes.json}\n│   └── ...\n├── expected/\n└── run_tests.sh")

add_h2("2.3 Test Case Summary Matrix (TC01–TC24)")
add_styled_table(
    ["ID", "Test Name", "Category", "Priority"],
    [
        ["TC01", "Valid interface JSON loading", "Config / Interface", "P1 - Critical"],
        ["TC02", "Malformed or invalid interface JSON", "Error Handling", "P1 - Critical"],
        ["TC03", "Interface state and RX/TX statistics display", "CLI / Interface", "P1 - Critical"],
        ["TC04", "Connected route derivation from UP interfaces", "Route Mgmt", "P1 - Critical"],
        ["TC05", "Static route with reachable next-hop IP", "Static Route", "P1 - Critical"],
        ["TC06", "Static route with UP egress interface", "Static Route", "P1 - Critical"],
        ["TC07", "Static route with unreachable next-hop IP", "Static Route", "P1 - Critical"],
        ["TC08", "Static route with DOWN egress interface", "Static Route", "P1 - Critical"],
        ["TC09", "Destination lookup matching connected route", "LPM / Lookup", "P1 - Critical"],
        ["TC10", "Destination lookup matching static route", "LPM / Lookup", "P1 - Critical"],
        ["TC11", "Multiple matching prefixes — Longest Prefix Match", "LPM / Lookup", "P1 - Critical"],
        ["TC12", "No matching route — NO ROUTE FOUND handling", "LPM / Lookup", "P1 - Critical"],
        ["TC13", "Equal-prefix length tie-breaking by preference", "LPM / Lookup", "P1 - Critical"],
        ["TC14", "Invalid destination IPv4 address in lookup", "CLI / Validation", "P1 - Critical"],
        ["TC15", "Invalid CIDR prefix length (<0 or >32)", "IPv4 / Validation", "P1 - Critical"],
        ["TC16", "Default route (/0) subnet mask and lookup", "Boundary / IPv4", "P1 - Critical"],
        ["TC17", "Host route (/32) exact match and lookup", "Boundary / IPv4", "P1 - Critical"],
        ["TC18", "Explain-lookup detailed candidate & win explanation", "Explain Lookup", "P1 - Critical"],
        ["TC19", "Explain-lookup failure & inactive route diagnostics", "Explain Lookup", "P2 - High"],
        ["TC20", "Disconnected / DOWN interface route exclusion", "Interface / Route", "P2 - High"],
        ["TC21", "show-interfaces isolation from static_routes.json", "CLI / Lifecycle", "P2 - High"],
        ["TC22", "Invalid CLI command, missing flags, bad input dir", "CLI / Error", "P2 - High"],
        ["TC23", "Stateless independent process & config reload", "Lifecycle", "P2 - High"],
        ["TC24", "Bonus: Dynamic event replay (replay-events)", "Bonus / Events", "P3 - Bonus"]
    ],
    col_widths=[0.7, 2.9, 1.8, 1.5]
)

add_diagram("test_diagrams/lpm_flow.png", "Figure 2: Route Validation and Longest Prefix Match Decision Flow Tested in Suite", width_in=6.7)

# SECTION 3: DETAILED TEST CASES
add_h1("3. Detailed Test Cases (TC01–TC24)")

# TC01
add_tc_card(
    "TC01", "Valid Interface JSON Loading", "Configuration & Interface Management", "P1 - Critical",
    "config_parser.c, interface_manager.c, main.c",
    "router_demo binary is built; fixture directory contains a valid interfaces.json file with multiple interfaces (e.g., eth0, eth1).",
    "interfaces.json with valid name, ip, prefix_len, admin_state, oper_state, rx_packets, rx_bytes, tx_packets, tx_bytes.\nCommand: ./router_demo show-interfaces --input-dir ./tests/fixtures/tc01",
    "1. Invoke router_demo with show-interfaces and --input-dir.\n2. Verify config_parser.c reads and parses JSON via cJSON.\n3. Verify interface_manager.c stores all records without truncation or field swap.",
    "All interface entries are parsed cleanly into internal structs and displayed accurately; process exits with code 0.",
    "Every configured interface name, IPv4 address, CIDR prefix length, state, and counter matches the JSON fixture; zero parser errors on stderr.",
    "Serves as baseline smoke test for JSON ingestion and interface table initialization."
)

# TC02
add_tc_card(
    "TC02", "Malformed or Invalid Interface JSON", "Error Handling & JSON Parsing", "P1 - Critical",
    "config_parser.c, cli.c, output.c, main.c",
    "router_demo binary is built; fixture directory contains syntactically broken JSON (missing brace/quote) or missing required fields.",
    "Malformed interfaces.json (e.g., invalid JSON syntax or missing required 'ip' field).\nCommand: ./router_demo show-interfaces --input-dir ./tests/fixtures/tc02",
    "1. Run show-interfaces pointing to the malformed JSON fixture.\n2. Observe parser error handling before interface table output.",
    "Application reports a clear JSON parse/validation error message, does not output partial/corrupted interface state, and exits with non-zero status.",
    "Exit status != 0; descriptive error message emitted on stderr; no segmentation fault or memory leak.",
    "Validates that cJSON parse failures abort safely rather than continuing with partial data."
)

# TC03
add_tc_card(
    "TC03", "Interface State and RX/TX Statistics Display", "CLI Output & Interface Management", "P1 - Critical",
    "interface_manager.c, output.c",
    "Valid interfaces.json includes interfaces in UP/UP, UP/DOWN, and DOWN/DOWN states with distinct 64-bit RX/TX packet and byte counters.",
    "interfaces.json with e.g. eth0 (UP/UP, rx_packets=1200, rx_bytes=1536000, tx_packets=950, tx_bytes=840000) and eth1 (UP/DOWN).\nCommand: ./router_demo show-interfaces --input-dir ./tests/fixtures/tc03",
    "1. Execute show-interfaces on fixture.\n2. Inspect formatted output for each interface's administrative state, operational state, and RX/TX counters.",
    "Output displays each interface name, IP/prefix, admin and operational states, and exact RX/TX packet and byte counts.",
    "Exit code 0; all counter values match fixture integers accurately, including large byte counts.",
    "Confirms 64-bit counter handling and clean tabular rendering in output.c."
)

# TC04
add_tc_card(
    "TC04", "Connected Route Derivation from UP Interfaces", "Route Management", "P1 - Critical",
    "interface_manager.c, route_manager.c, output.c",
    "interfaces.json contains active (admin=UP, oper=UP) interfaces with host IPs inside subnets (e.g., 10.0.0.1/24, 192.168.1.1/24).",
    "interfaces.json with eth0 = 10.0.0.1/24 (UP/UP) and eth1 = 192.168.1.1/24 (UP/UP); empty or minimal static_routes.json.\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc04",
    "1. Run show-routes.\n2. Verify route_manager.c masks interface IPs with subnet masks to derive network prefixes (10.0.0.0/24, 192.168.1.0/24).\n3. Confirm derived routes are marked CONNECTED with matching egress interfaces.",
    "Active routing table displays derived connected routes 10.0.0.0/24 (egress eth0) and 192.168.1.0/24 (egress eth1) with exit status 0.",
    "Network addresses are properly masked (host bits zeroed); route type is CONNECTED; egress interface matches source interface.",
    "Tests bitwise masking of host IP + CIDR prefix into network prefix."
)

# TC05
add_tc_card(
    "TC05", "Static Route with Reachable Next-Hop IP", "Static Route Validation", "P1 - Critical",
    "config_parser.c, interface_manager.c, route_manager.c",
    "eth0 is UP/UP with 192.168.1.1/24 (active connected route 192.168.1.0/24); static_routes.json defines route 172.16.0.0/16 with next_hop_ip 192.168.1.254.",
    "interfaces.json (eth0: 192.168.1.1/24 UP/UP) + static_routes.json (172.16.0.0/16 via next_hop_ip 192.168.1.254, preference 10).\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc05",
    "1. Run show-routes.\n2. Verify route_manager.c checks if 192.168.1.254 is reachable via an active connected route.\n3. Verify 172.16.0.0/16 is added to the active routing table with resolved egress interface eth0.",
    "Static route 172.16.0.0/16 appears in active routing table with next hop 192.168.1.254 and egress eth0; exit status 0.",
    "Next-hop reachability succeeds; route is present in active table; egress interface resolves to eth0.",
    "Tests Mode 1 static route validation (next-hop subnet reachability)."
)

# TC06
add_tc_card(
    "TC06", "Static Route with UP Egress Interface", "Static Route Validation", "P1 - Critical",
    "config_parser.c, interface_manager.c, route_manager.c",
    "eth0 exists and has both admin_state=UP and oper_state=UP; static route specifies prefix 172.16.10.0/24 and egress_interface eth0.",
    "interfaces.json (eth0 UP/UP) + static_routes.json (172.16.10.0/24 via egress_interface eth0, preference 20).\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc06",
    "1. Run show-routes.\n2. Verify route_manager.c confirms eth0 exists and is UP.\n3. Verify static route is added to active routing table.",
    "Static route 172.16.10.0/24 is active in the routing table with egress interface eth0; exit status 0.",
    "Route appears in active table output; exit status is 0; no validation error blocks active table build.",
    "Tests Mode 2 static route validation (explicit UP egress interface)."
)

# TC07
add_tc_card(
    "TC07", "Static Route with Unreachable Next-Hop IP", "Static Route Validation & Logical Separation", "P1 - Critical",
    "route_manager.c, output.c",
    "Active connected networks cover only 10.0.0.0/24; static route specifies prefix 172.16.50.0/24 with next_hop_ip 198.51.100.1 (not in any active connected subnet).",
    "interfaces.json (10.0.0.1/24 UP/UP) + static_routes.json (172.16.50.0/24 via next_hop_ip 198.51.100.1).\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc07",
    "1. Run show-routes.\n2. Verify route_manager.c detects 198.51.100.1 is unreachable via active connected routes.\n3. Verify route is marked inactive and omitted from active routing table.",
    "Route 172.16.50.0/24 is NOT included in the active routing table; program handles it cleanly without crashing.",
    "172.16.50.0/24 absent from active routes; configured static route remains logically separate/inactive; clean exit.",
    "Enforces core design point: configured static routes and active routing table are logically separate."
)

# TC08
add_tc_card(
    "TC08", "Static Route with DOWN Egress Interface", "Static Route Validation", "P1 - Critical",
    "interface_manager.c, route_manager.c",
    "eth1 is configured with admin_state=DOWN or oper_state=DOWN (or missing); static route specifies egress_interface eth1.",
    "interfaces.json (eth1 DOWN) + static_routes.json (192.168.20.0/24 via egress_interface eth1).\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc08",
    "1. Run show-routes.\n2. Verify route_manager.c checks eth1 state.\n3. Verify static route is excluded from active routing table.",
    "Static route 192.168.20.0/24 is not present in the active routing table; application exits cleanly.",
    "Route excluded from active table; exit status 0 for show-routes; no crash or invalid dereference.",
    "Prevents routing traffic toward an interface that cannot pass traffic."
)

# TC09
add_tc_card(
    "TC09", "Destination Lookup Matching Connected Route", "Routing Engine & LPM", "P1 - Critical",
    "route_manager.c, routing_engine.c, output.c",
    "Active routing table includes connected route 10.1.0.0/24 on eth0; destination IP is 10.1.0.42.",
    "interfaces.json (eth0: 10.1.0.1/24 UP/UP) + static_routes.json ([]).\nCommand: ./router_demo lookup 10.1.0.42 --input-dir ./tests/fixtures/tc09",
    "1. Execute lookup for 10.1.0.42.\n2. Verify routing_engine.c matches 10.1.0.0/24 and selects it.\n3. Verify output shows winning route and egress interface eth0.",
    "Lookup succeeds, selects connected route 10.1.0.0/24 with egress eth0, and exits with status 0.",
    "Winning prefix 10.1.0.0/24 and egress interface eth0 reported; exit code 0.",
    "Verifies basic lookup hit against a directly connected subnet."
)

# TC10
add_tc_card(
    "TC10", "Destination Lookup Matching Static Route", "Routing Engine & LPM", "P1 - Critical",
    "route_manager.c, routing_engine.c, output.c",
    "Active routing table contains a valid static route 172.16.10.0/24 (via next hop or UP egress interface); destination is 172.16.10.5.",
    "Valid static route 172.16.10.0/24 active in routing table.\nCommand: ./router_demo lookup 172.16.10.5 --input-dir ./tests/fixtures/tc10",
    "1. Execute lookup for 172.16.10.5.\n2. Verify routing_engine.c matches 172.16.10.0/24 and resolves next-hop / egress interface.\n3. Verify output displays selected static route details.",
    "Lookup returns static route 172.16.10.0/24 with its resolved next-hop IP (if any) and egress interface; exit status 0.",
    "Selected route matches 172.16.10.0/24; egress interface and next-hop displayed accurately; exit code 0.",
    "Verifies end-to-end static route activation and lookup selection."
)

# TC11
add_tc_card(
    "TC11", "Multiple Matching Prefixes — Longest Prefix Match", "Routing Engine & LPM", "P1 - Critical",
    "routing_engine.c, output.c",
    "Active routing table has overlapping routes: 172.16.0.0/16 (prefix len 16) and 172.16.10.0/24 (prefix len 24); destination is 172.16.10.5.",
    "Routes 172.16.0.0/16 and 172.16.10.0/24 both active.\nCommand: ./router_demo lookup 172.16.10.5 --input-dir ./tests/fixtures/tc11",
    "1. Execute lookup for 172.16.10.5.\n2. Verify routing_engine.c identifies both /16 and /24 as matching.\n3. Verify /24 wins over /16 because prefix length 24 > 16.",
    "Winning route is 172.16.10.0/24 (more specific /24 wins over /16); exit status 0.",
    "Output selects 172.16.10.0/24 rather than 172.16.0.0/16; exit code 0.",
    "Core LPM requirement: most specific subnet mask always wins."
)

# TC12
add_tc_card(
    "TC12", "No Matching Route — NO ROUTE FOUND Handling", "Routing Engine & Lookup Failure", "P1 - Critical",
    "routing_engine.c, output.c",
    "Active routing table has routes (e.g., 10.0.0.0/24) that do NOT match destination IP 203.0.113.99, and no /0 default route exists.",
    "Active routes: 10.0.0.0/24 only.\nCommand: ./router_demo lookup 203.0.113.99 --input-dir ./tests/fixtures/tc12",
    "1. Execute lookup for 203.0.113.99.\n2. Verify routing_engine.c finds zero matching prefixes.\n3. Verify output reports NO ROUTE FOUND.",
    "Output displays NO ROUTE FOUND clearly without crashing or returning a bogus route.",
    "NO ROUTE FOUND present in output; clean termination with documented status code.",
    "Tests unmatched IPv4 destination behavior when no default route is present."
)

# TC13
add_tc_card(
    "TC13", "Equal-Prefix Length Tie-Breaking by Preference", "Routing Engine & Tie-Breaking", "P1 - Critical",
    "routing_engine.c",
    "Two active routes share identical prefix length (e.g., 192.168.50.0/24 with preference=50 and 192.168.50.0/24 with preference=10); destination is 192.168.50.25.",
    "Two /24 routes for 192.168.50.0/24 with preferences 50 and 10.\nCommand: ./router_demo lookup 192.168.50.25 --input-dir ./tests/fixtures/tc13",
    "1. Execute lookup for 192.168.50.25.\n2. Verify both routes tie on prefix length /24.\n3. Verify lower numerical preference (10) wins over preference 50.",
    "Route with preference 10 is selected as winner; exit status 0.",
    "Route with lower numerical preference (10) chosen; exit code 0.",
    "Validates implementation assumption that lower preference breaks equal-prefix ties."
)

# TC14
add_tc_card(
    "TC14", "Invalid Destination IPv4 Address in Lookup", "CLI & IPv4 Input Validation", "P1 - Critical",
    "cli.c, output.c, main.c",
    "router_demo binary is built; valid fixture directory exists.",
    "Malformed destination IP strings such as '999.999.999.999', '172.16.10', or 'not_an_ip'.\nCommand: ./router_demo lookup 999.999.999.999 --input-dir ./tests/fixtures/tc14",
    "1. Pass invalid destination IPv4 string to lookup (and explain-lookup).\n2. Verify cli.c rejects input via inet_pton() validation before route lookup.",
    "Application reports an invalid IPv4 destination error and exits with non-zero status.",
    "Exit status != 0; clear invalid IP error message emitted; no lookup performed.",
    "Ensures malformed lookup arguments are caught early by CLI validation."
)

# TC15
add_tc_card(
    "TC15", "Invalid CIDR Prefix Length (<0 or >32)", "IPv4 Address & Prefix Validation", "P1 - Critical",
    "config_parser.c, route_manager.c",
    "JSON configuration contains prefix lengths outside [0, 32] (e.g., /33, /-1, or non-numeric prefix).",
    "interfaces.json or static_routes.json with prefix '10.0.0.0/33' or '10.0.0.0/-1'.\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc15",
    "1. Execute show-routes against invalid prefix fixture.\n2. Verify prefix parser rejects lengths < 0 or > 32.",
    "Configuration validation rejects invalid CIDR prefix length with a clear error message and non-zero exit status.",
    "Exit code != 0; validation error reported; invalid prefix never enters active routing table.",
    "Enforces strict CIDR range bounds [0, 32]."
)

# TC16
add_tc_card(
    "TC16", "Default Route (/0) Subnet Mask and Lookup", "Boundary Conditions & IPv4 Math", "P1 - Critical",
    "route_manager.c, routing_engine.c",
    "Active routing table contains a /0 route (0.0.0.0/0) and possibly a more specific route (e.g., 10.0.0.0/24).",
    "Active routes include 0.0.0.0/0 and 10.0.0.0/24.\nCommands:\n./router_demo lookup 8.8.8.8 --input-dir ./tests/fixtures/tc16\n./router_demo lookup 10.0.0.5 --input-dir ./tests/fixtures/tc16",
    "1. Lookup 8.8.8.8 (matches only /0) and verify 0.0.0.0/0 is selected with zero-mask 0x00000000.\n2. Lookup 10.0.0.5 (matches both /0 and /24) and verify 10.0.0.0/24 beats /0.",
    "8.8.8.8 matches 0.0.0.0/0 cleanly without 32-bit shift undefined behavior; 10.0.0.5 selects 10.0.0.0/24.",
    "Both lookups succeed with exit code 0; /0 mask handled explicitly without shift overflow.",
    "Critical C boundary test: shifting a 32-bit integer by 32 is undefined behavior in C and must be handled explicitly."
)

# TC17
add_tc_card(
    "TC17", "Host Route (/32) Exact Match and Lookup", "Boundary Conditions & IPv4 Math", "P1 - Critical",
    "route_manager.c, routing_engine.c",
    "Active routing table includes a /32 route (e.g., 192.168.100.50/32) alongside a /24 route (192.168.100.0/24).",
    "Active routes include 192.168.100.0/24 and 192.168.100.50/32.\nCommands:\n./router_demo lookup 192.168.100.50 --input-dir ./tests/fixtures/tc17\n./router_demo lookup 192.168.100.51 --input-dir ./tests/fixtures/tc17",
    "1. Lookup exact host IP 192.168.100.50 and verify 192.168.100.50/32 wins.\n2. Lookup adjacent IP 192.168.100.51 and verify it falls back to 192.168.100.0/24.",
    "192.168.100.50 selects /32 host route; 192.168.100.51 selects /24 subnet route; both exit with code 0.",
    "Exact 32-bit mask (0xFFFFFFFF) matches only the target host IP; exit code 0.",
    "Verifies maximum prefix length (/32) behavior and boundary precision."
)

# TC18
add_tc_card(
    "TC18", "Explain-Lookup Detailed Candidate & Win Explanation", "Explain-Lookup Diagnostics", "P1 - Critical",
    "routing_engine.c, output.c",
    "Multiple matching routes exist for destination 172.16.10.5 (e.g., 172.16.0.0/16 and 172.16.10.0/24).",
    "Overlapping routes 172.16.0.0/16 and 172.16.10.0/24 active.\nCommand: ./router_demo explain-lookup 172.16.10.5 --input-dir ./tests/fixtures/tc18",
    "1. Run explain-lookup for 172.16.10.5.\n2. Inspect output for candidate prefixes, LPM comparison, and winning route justification.",
    "Output lists matching candidate routes, identifies 172.16.10.0/24 as winner, and explains why it was selected (longer prefix / tie-break).",
    "Matching candidates and selection reason clearly shown; winning route matches standard lookup; exit code 0.",
    "Differentiates explain-lookup from concise lookup output while sharing identical LPM logic."
)

# TC19
add_tc_card(
    "TC19", "Explain-Lookup Failure & Inactive Route Diagnostics", "Explain-Lookup Diagnostics", "P2 - High",
    "route_manager.c, routing_engine.c, output.c",
    "Destination IP has no active matching route, and/or static routes were marked inactive due to unreachable next hop or DOWN interface.",
    "Fixture with inactive static route and non-matching destination IP.\nCommand: ./router_demo explain-lookup 198.51.100.20 --input-dir ./tests/fixtures/tc19",
    "1. Run explain-lookup for non-matching destination.\n2. Verify output reports NO ROUTE FOUND plus reason/context (e.g., no matching active prefix / inactive route status).",
    "Output reports NO ROUTE FOUND and provides clear explanation of why no route was selected.",
    "NO ROUTE FOUND and explanatory diagnostic present in output; clean exit.",
    "Ensures explain-lookup aids troubleshooting when lookups fail."
)

# TC20
add_tc_card(
    "TC20", "Disconnected / DOWN Interface Route Exclusion", "Interface State & Connected Routes", "P2 - High",
    "interface_manager.c, route_manager.c",
    "interfaces.json contains interfaces where admin_state=DOWN or oper_state=DOWN (e.g., eth2 admin=UP, oper=DOWN; eth3 admin=DOWN, oper=UP).",
    "interfaces.json with eth0 (UP/UP: 10.0.0.1/24), eth2 (UP/DOWN: 10.2.0.1/24), eth3 (DOWN/UP: 10.3.0.1/24).\nCommand: ./router_demo show-routes --input-dir ./tests/fixtures/tc20",
    "1. Run show-routes.\n2. Verify only eth0 (UP/UP) generates connected route 10.0.0.0/24.\n3. Verify 10.2.0.0/24 and 10.3.0.0/24 are NOT present in active routing table.",
    "Only connected route for fully UP interface (10.0.0.0/24) appears in active routing table; DOWN interfaces produce no active connected routes.",
    "10.0.0.0/24 present; 10.2.0.0/24 and 10.3.0.0/24 absent; exit code 0.",
    "Verifies strict rule that both administrative and operational states must be UP."
)

# TC21
add_tc_card(
    "TC21", "show-interfaces Isolation from static_routes.json", "Command Lifecycle & Scoping", "P2 - High",
    "main.c, config_parser.c, interface_manager.c",
    "Fixture directory contains a valid interfaces.json alongside a missing or malformed static_routes.json.",
    "Valid interfaces.json + missing or broken static_routes.json.\nCommand: ./router_demo show-interfaces --input-dir ./tests/fixtures/tc21",
    "1. Run show-interfaces against fixture.\n2. Verify static_routes.json is not required for show-interfaces.",
    "show-interfaces succeeds, displays interface states and counters, and exits with status 0 despite missing/broken static_routes.json.",
    "Exit code 0; interface table displayed cleanly; static_routes.json error does not block show-interfaces.",
    "Confirms per-command configuration loading matrix in design specification."
)

# TC22
add_tc_card(
    "TC22", "Invalid CLI Command, Missing Flags, Bad Input Dir", "CLI Argument & Path Validation", "P2 - High",
    "cli.c, output.c, main.c",
    "router_demo binary is built.",
    "Invocations: unknown subcommand ('./router_demo bogus'), missing --input-dir, or nonexistent input directory ('--input-dir /no/such/dir').",
    "1. Run each invalid CLI invocation.\n2. Verify cli.c prints usage or directory/argument error and exits non-zero.",
    "Clear error/usage message displayed; non-zero exit code returned; no crash.",
    "Non-zero exit status on all invalid invocations; descriptive message on stderr.",
    "Covers standard negative CLI usability and error-reporting paths."
)

# TC23
add_tc_card(
    "TC23", "Stateless Independent Process & Config Reload", "Process & Configuration Lifecycle", "P2 - High",
    "main.c, config_parser.c, route_manager.c, routing_engine.c",
    "Fixture directory has initial static route pointing to gateway A; test harness modifies static_routes.json between invocations.",
    "1. Run lookup against initial static_routes.json.\n2. Update static_routes.json on disk.\n3. Run second lookup command in a new process invocation.",
    "1. Execute first lookup and record result.\n2. Modify static_routes.json in fixture directory.\n3. Execute second lookup without restarting any daemon.",
    "Second invocation immediately reflects updated JSON configuration because each command runs as an independent stateless process.",
    "First output reflects initial config; second output reflects updated config; both exit cleanly.",
    "Validates stateless per-command execution model and clean memory release on exit."
)

# TC24
add_tc_card(
    "TC24", "Bonus: Dynamic Event Replay (replay-events)", "Future Enhancement / Bonus", "P3 - Bonus",
    "event_manager (optional), interface_manager.c, route_manager.c",
    "Optional bonus event-processing feature is implemented; fixture provides interfaces.json, static_routes.json, and events.json.",
    "events.json containing mocked interface UP/DOWN, static route add/remove, next-hop unreachable, or counter update events.\nCommand: ./router_demo replay-events --input-dir ./tests/fixtures/tc24",
    "1. Execute replay-events if bonus feature is enabled.\n2. Verify state transitions and active routing table rebuilds occur in sequence.\n3. Verify final state matches expected post-event topology.",
    "Events apply sequentially, active routing table updates accurately, and final state/lookups match expected post-event values.",
    "All mocked events applied in order; active routes reflect final topology; clean exit.",
    "Scoped as post-mandatory bonus feature; skipped or marked N/A if bonus feature is deferred."
)

# SECTION 4: POST-IMPLEMENTATION EXECUTION & EXTENSION PLAN
add_h1("4. Post-Implementation Execution & Extension Protocol")

add_h2("4.1 Execution Workflow Once Project Is Ready")
add_body("Once the C implementation and Makefile build are complete, execute the test suite in the following sequence:")
add_styled_table(
    ["Phase", "Action", "Exit Gate"],
    [
        ["Phase 1: Build", "Compile router_demo cleanly with warnings enabled (-Wall -Wextra) and link cJSON.", "Zero compilation errors; binary produced."],
        ["Phase 2: Smoke & CLI", "Run TC01–TC03, TC14, TC21–TC23 to verify CLI parsing, JSON loading, and process lifecycle.", "Core CLI and config ingestion pass."],
        ["Phase 3: Route & LPM", "Run TC04–TC13 and TC15–TC20 to verify connected/static rules, IPv4 boundaries, LPM, and explain-lookup.", "All mandatory routing rules pass."],
        ["Phase 4: Memory & Bonus", "Run memory-sanitizer/leak checks across suite; execute TC24 only if bonus event replay is built.", "Zero leaks/crashes; pass/fail log completed."]
    ],
    col_widths=[1.5, 3.6, 1.8]
)

add_h2("4.2 Test Execution Log Template (For Post-Implementation Runs)")
add_body("During execution, record results for each test case using the fields below:")
add_styled_table(
    ["Log Field", "Description"],
    [
        ["Test ID & Name", "Identifier and title from TC01–TC24"],
        ["Execution Timestamp & Build", "Date/time of run and git commit / compiler version"],
        ["Actual Output & Exit Code", "Observed stdout, stderr, and process exit status"],
        ["Status", "PASS, FAIL, BLOCKED, or N/A (for deferred bonus TC24)"],
        ["Defect ID & Corrective Action", "Issue reference and code fix applied if FAIL"]
    ],
    col_widths=[2.2, 4.7]
)

add_h2("4.3 Adding Additional Test Cases at the End")
add_body("This baseline suite is intentionally front-loaded before implementation so coding proceeds with clear targets. New test cases (e.g., TC25+) should only be added at the end if implementation or integration reveals an edge case, error path, or requirement not already covered by TC01–TC24.")

doc.save("router_test_cases.docx")
print("Generated router_test_cases.docx successfully.")


```

```text
Generated router_test_cases.docx successfully.


```

Your DOCX file is ready


### Test Specification Overview (`router_test_cases.docx`)

* **Test-First Baseline Before Implementation:** Defines all 24 test cases (`TC01`–`TC24`) up front so they guide the C implementation and build process, with test scripts and fixtures executed once `router_demo` is ready and new test cases added at the end only if gaps are found.


* **Comprehensive Test Coverage (`TC01`–`TC24`):** Each test case includes priority, target C modules, preconditions, sample inputs/CLI commands, execution steps, expected results, pass criteria, and edge-case notes across JSON parsing (`cJSON`), interface states and RX/TX counters, connected route derivation, static route next-hop/interface validation, IPv4/CIDR boundaries (`/0` and `/32`), Longest Prefix Match (LPM), equal-prefix preference tie-breaking, `explain-lookup` diagnostics, stateless process lifecycle, and bonus `replay-events` handling.


* **Execution & Tracking Plan:** Includes a 4-phase post-implementation execution sequence, a test execution log template, and two workflow diagrams.