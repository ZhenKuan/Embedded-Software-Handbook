# Book Status

最後更新：2026-07-17（Asia/Taipei）

Legend:

- `TODO`：尚未開始。
- `WRITING`：目前正在編寫；全書同時最多一章。
- `DRAFT`：完整初稿已存在，front matter 為 `Draft for Review`。
- `REVIEWED`：已由人工審閱。
- `LOCKED`：未經使用者明確要求不得修改。

## Resolved inventory exception

`AGENTS.md` 的既有內容清單將 Volume 02 Chapter 03 記為已有初稿，但初始工作區與 Git 歷史都找不到該檔案。Chapter 04 依使用者指定的 exact next task 先完成後，Chapter 03 已重建為完整 `DRAFT`，Roadmap 現在依 Canonical order 繼續推進。

## Volume 01 — Computer Fundamentals

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 01 | 01 | What Happens When You Press Power | DRAFT | `volumes/Volume01-Computer-Fundamentals/Part01-How-Computer-Really-Works/Chapter01-What-Happens-When-You-Press-Power.md` |
| 01 | 02 | CPU and Instruction Execution | DRAFT | `volumes/Volume01-Computer-Fundamentals/Part02-How-Program-Is-Executed/Chapter02-CPU-How-It-Executes-Code.md` |
| 01 | 03 | Memory, Address Space and Data Layout | DRAFT | `volumes/Volume01-Computer-Fundamentals/Part03-Process-Memory/Chapter03-Memory-Address-Space-and-Data-Layout.md` |
| 01 | 04 | Registers and CPU State | DRAFT | `volumes/Volume01-Computer-Fundamentals/Part04-Undefined-Behavior/Chapter04-Register-How-CPU-Holds-and-Uses-Data.md` |

## Volume 02 — Modern C Language

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 02 | 01 | Variables, Objects, Types and Values | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter01-Variables-Objects-Types-and-Values.md` |
| 02 | 02 | Integers, Operators, Promotions and Conversions | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md` |
| 02 | 03 | Control Flow, Branches, Loops and Error Paths | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter03-Control-Flow-Branches-Loops-and-Error-Paths.md` |
| 02 | 04 | Functions, Parameters, Return Values and API Contracts | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md` |
| 02 | 05 | Arrays and Multidimensional Arrays | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter05-Arrays-and-Multidimensional-Arrays.md` |
| 02 | 06 | Character Data, C Strings and Null Termination | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter06-Character-Data-C-Strings-and-Null-Termination.md` |
| 02 | 07 | Structures, Unions, Enums, Typedef and Data Modeling | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter07-Structures-Unions-Enums-Typedef-and-Data-Modeling.md` |
| 02 | 08 | `const`, `volatile`, `restrict` and `_Atomic` | DRAFT | `volumes/Volume02-Modern-C-Language/Part01-Language-Foundations/Chapter08-Const-Volatile-Restrict-and-Atomic.md` |
| 02 | 09 | Declarations, Definitions, Headers and Translation Units | DRAFT | `volumes/Volume02-Modern-C-Language/Part02-Translation-and-Compile-time-Model/Chapter09-Declarations-Definitions-Headers-and-Translation-Units.md` |
| 02 | 10 | `static`, `extern`, `inline`, Linkage and Module Boundaries | DRAFT | `volumes/Volume02-Modern-C-Language/Part02-Translation-and-Compile-time-Model/Chapter10-Static-Extern-Inline-Linkage-and-Module-Boundaries.md` |
| 02 | 11 | Preprocessor, Macros and Conditional Compilation | WRITING | `volumes/Volume02-Modern-C-Language/Part02-Translation-and-Compile-time-Model/Chapter11-Preprocessor-Macros-and-Conditional-Compilation.md` |
| 02 | 12 | Undefined, Unspecified and Implementation-defined Behavior | TODO | `volumes/Volume02-Modern-C-Language/Part02-Translation-and-Compile-time-Model/Chapter12-Undefined-Unspecified-and-Implementation-defined-Behavior.md` |
| 02 | 13 | Standard Library for Embedded C | TODO | `volumes/Volume02-Modern-C-Language/Part02-Translation-and-Compile-time-Model/Chapter13-Standard-Library-for-Embedded-C.md` |
| 02 | 14 | Compiler Warnings, Static Analysis, Sanitizers and Unit Tests | TODO | `volumes/Volume02-Modern-C-Language/Part02-Translation-and-Compile-time-Model/Chapter14-Compiler-Warnings-Static-Analysis-Sanitizers-and-Unit-Tests.md` |

## Volume 03 — Memory and Pointer Mastery

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 03 | 01 | Address and Pointer Fundamentals | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter01-Address-and-Pointer-Fundamentals.md` |
| 03 | 02 | Pointer Arithmetic and Object Boundaries | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter02-Pointer-Arithmetic-and-Object-Boundaries.md` |
| 03 | 03 | Arrays, Pointer Decay and `sizeof` | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter03-Arrays-Pointer-Decay-and-Sizeof.md` |
| 03 | 04 | Multidimensional Arrays and Pointer-to-Array | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter04-Multidimensional-Arrays-and-Pointer-to-Array.md` |
| 03 | 05 | Pointer Qualification, `const` and Ownership | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter05-Pointer-Qualification-Const-and-Ownership.md` |
| 03 | 06 | Function Pointers, Callbacks and Dispatch Tables | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter06-Function-Pointers-Callbacks-and-Dispatch-Tables.md` |
| 03 | 07 | Dynamic Memory, Allocation and Fragmentation | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter07-Dynamic-Memory-Allocation-and-Fragmentation.md` |
| 03 | 08 | `memcpy`, `memmove`, `memset` and Raw Memory APIs | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter08-Memcpy-Memmove-Memset-and-Raw-Memory-APIs.md` |
| 03 | 09 | `strlen`, `strcpy`, `strncpy`, `strcmp` and String APIs | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter09-String-Length-Copy-and-Comparison-APIs.md` |
| 03 | 10 | Struct / Union Layout, Alignment, Packing and Endianness | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter10-Struct-Union-Layout-Alignment-Packing-and-Endianness.md` |
| 03 | 11 | Effective Type, Strict Aliasing and Type Punning | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter11-Effective-Type-Strict-Aliasing-and-Type-Punning.md` |
| 03 | 12 | Dangling Pointer, Use-after-free, Overflow and Memory Corruption | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter12-Dangling-Pointer-Use-after-free-Overflow-and-Memory-Corruption.md` |
| 03 | 13 | Ownership, Lifetime and Defensive Memory Design | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter13-Ownership-Lifetime-and-Defensive-Memory-Design.md` |
| 03 | 14 | Memory Debugging, Sanitizers, Watchpoints and Fault Analysis | TODO | `volumes/Volume03-Memory-and-Pointer-Mastery/Chapter14-Memory-Debugging-Sanitizers-Watchpoints-and-Fault-Analysis.md` |

## Volume 04 — Embedded Programming

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 04 | 01 | `volatile` and Memory-Mapped I/O | TODO | `volumes/Volume04-Embedded-Programming/Chapter01-Volatile-and-Memory-Mapped-IO.md` |
| 04 | 02 | Peripheral Register Access and Bit-field Design | TODO | `volumes/Volume04-Embedded-Programming/Chapter02-Peripheral-Register-Access-and-Bit-field-Design.md` |
| 04 | 03 | Interrupts, Exceptions and ISR Design | TODO | `volumes/Volume04-Embedded-Programming/Chapter03-Interrupts-Exceptions-and-ISR-Design.md` |
| 04 | 04 | DMA, Cache and Coherency | TODO | `volumes/Volume04-Embedded-Programming/Chapter04-DMA-Cache-and-Coherency.md` |
| 04 | 05 | Memory Barriers, Atomics and Ordering | TODO | `volumes/Volume04-Embedded-Programming/Chapter05-Memory-Barriers-Atomics-and-Ordering.md` |
| 04 | 06 | Ring Buffer and Lock-free Basics | TODO | `volumes/Volume04-Embedded-Programming/Chapter06-Ring-Buffer-and-Lock-free-Basics.md` |
| 04 | 07 | Critical Sections and Concurrency | TODO | `volumes/Volume04-Embedded-Programming/Chapter07-Critical-Sections-and-Concurrency.md` |
| 04 | 08 | RTOS Tasks, Scheduling and Context Switch | TODO | `volumes/Volume04-Embedded-Programming/Chapter08-RTOS-Tasks-Scheduling-and-Context-Switch.md` |
| 04 | 09 | Mutex, Semaphore, Queue and Event | TODO | `volumes/Volume04-Embedded-Programming/Chapter09-Mutex-Semaphore-Queue-and-Event.md` |
| 04 | 10 | Driver, HAL and BSP Architecture | TODO | `volumes/Volume04-Embedded-Programming/Chapter10-Driver-HAL-and-BSP-Architecture.md` |
| 04 | 11 | Timer, Watchdog, Timeout and Low Power | TODO | `volumes/Volume04-Embedded-Programming/Chapter11-Timer-Watchdog-Timeout-and-Low-Power.md` |
| 04 | 12 | Bootloader, Firmware Update and Recovery | TODO | `volumes/Volume04-Embedded-Programming/Chapter12-Bootloader-Firmware-Update-and-Recovery.md` |

## Volume 05 — Modern C++

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 05 | 01 | C++ Object Model and Classes | TODO | `volumes/Volume05-Modern-Cpp/Chapter01-Cpp-Object-Model-and-Classes.md` |
| 05 | 02 | Constructors, Destructors and RAII | TODO | `volumes/Volume05-Modern-Cpp/Chapter02-Constructors-Destructors-and-RAII.md` |
| 05 | 03 | Inheritance, Virtual Functions and Polymorphism | TODO | `volumes/Volume05-Modern-Cpp/Chapter03-Inheritance-Virtual-Functions-and-Polymorphism.md` |
| 05 | 04 | Templates and Type Deduction | TODO | `volumes/Volume05-Modern-Cpp/Chapter04-Templates-and-Type-Deduction.md` |
| 05 | 05 | STL Containers and Iterators | TODO | `volumes/Volume05-Modern-Cpp/Chapter05-STL-Containers-and-Iterators.md` |
| 05 | 06 | Smart Pointers and Ownership | TODO | `volumes/Volume05-Modern-Cpp/Chapter06-Smart-Pointers-and-Ownership.md` |
| 05 | 07 | Move Semantics and Perfect Forwarding | TODO | `volumes/Volume05-Modern-Cpp/Chapter07-Move-Semantics-and-Perfect-Forwarding.md` |
| 05 | 08 | Exceptions, RTTI and Embedded Policy | TODO | `volumes/Volume05-Modern-Cpp/Chapter08-Exceptions-RTTI-and-Embedded-Policy.md` |
| 05 | 09 | `constexpr`, `enum class`, `span` and `string_view` | TODO | `volumes/Volume05-Modern-Cpp/Chapter09-Constexpr-Enum-Class-Span-and-String-View.md` |
| 05 | 10 | Embedded C++ Architecture and Testing | TODO | `volumes/Volume05-Modern-Cpp/Chapter10-Embedded-Cpp-Architecture-and-Testing.md` |

## Volume 06 — Operating Systems and Linux

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 06 | 01 | Process, Thread and Execution Context | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter01-Process-Thread-and-Execution-Context.md` |
| 06 | 02 | Virtual Memory and Address Translation | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter02-Virtual-Memory-and-Address-Translation.md` |
| 06 | 03 | System Calls and User / Kernel Boundary | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter03-System-Calls-and-User-Kernel-Boundary.md` |
| 06 | 04 | Scheduling and Synchronization | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter04-Scheduling-and-Synchronization.md` |
| 06 | 05 | Linux Boot and User Space | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter05-Linux-Boot-and-User-Space.md` |
| 06 | 06 | Linux Device Model | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter06-Linux-Device-Model.md` |
| 06 | 07 | Kernel Module Fundamentals | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter07-Kernel-Module-Fundamentals.md` |
| 06 | 08 | Character Device Driver | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter08-Character-Device-Driver.md` |
| 06 | 09 | I2C, SPI and GPIO Drivers | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter09-I2C-SPI-and-GPIO-Drivers.md` |
| 06 | 10 | Device Tree | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter10-Device-Tree.md` |
| 06 | 11 | DMA and Cache in Linux | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter11-DMA-and-Cache-in-Linux.md` |
| 06 | 12 | Debugging, Tracing and Kernel Security | TODO | `volumes/Volume06-Operating-Systems-and-Linux/Chapter12-Debugging-Tracing-and-Kernel-Security.md` |

## Volume 07 — Algorithms for Embedded Interviews

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 07 | 01 | Complexity and Resource Constraints | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter01-Complexity-and-Resource-Constraints.md` |
| 07 | 02 | Arrays and Strings | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter02-Arrays-and-Strings.md` |
| 07 | 03 | Linked List, Stack and Queue | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter03-Linked-List-Stack-and-Queue.md` |
| 07 | 04 | Hash Table | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter04-Hash-Table.md` |
| 07 | 05 | Sorting and Binary Search | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter05-Sorting-and-Binary-Search.md` |
| 07 | 06 | Two Pointers and Sliding Window | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter06-Two-Pointers-and-Sliding-Window.md` |
| 07 | 07 | Prefix Sum | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter07-Prefix-Sum.md` |
| 07 | 08 | Recursion, DFS and BFS | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter08-Recursion-DFS-and-BFS.md` |
| 07 | 09 | Dynamic Programming and Kadane | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter09-Dynamic-Programming-and-Kadane.md` |
| 07 | 10 | Bit Algorithms | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter10-Bit-Algorithms.md` |
| 07 | 11 | Embedded Constraints and Streaming Algorithms | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter11-Embedded-Constraints-and-Streaming-Algorithms.md` |
| 07 | 12 | Interview Pattern Recognition | TODO | `volumes/Volume07-Algorithms-for-Embedded-Interviews/Chapter12-Interview-Pattern-Recognition.md` |

## Volume 08 — Embedded Security

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 08 | 01 | Threat Modeling and Security Requirements | TODO | `volumes/Volume08-Embedded-Security/Chapter01-Threat-Modeling-and-Security-Requirements.md` |
| 08 | 02 | Cryptographic Foundations | TODO | `volumes/Volume08-Embedded-Security/Chapter02-Cryptographic-Foundations.md` |
| 08 | 03 | Key Lifecycle and Secure Storage | TODO | `volumes/Volume08-Embedded-Security/Chapter03-Key-Lifecycle-and-Secure-Storage.md` |
| 08 | 04 | Secure Boot | TODO | `volumes/Volume08-Embedded-Security/Chapter04-Secure-Boot.md` |
| 08 | 05 | Measured Boot and Attestation | TODO | `volumes/Volume08-Embedded-Security/Chapter05-Measured-Boot-and-Attestation.md` |
| 08 | 06 | TPM 2.0 | TODO | `volumes/Volume08-Embedded-Security/Chapter06-TPM-2-0.md` |
| 08 | 07 | DICE | TODO | `volumes/Volume08-Embedded-Security/Chapter07-DICE.md` |
| 08 | 08 | SPDM | TODO | `volumes/Volume08-Embedded-Security/Chapter08-SPDM.md` |
| 08 | 09 | HSM, Secure Element and Root of Trust | TODO | `volumes/Volume08-Embedded-Security/Chapter09-HSM-Secure-Element-and-Root-of-Trust.md` |
| 08 | 10 | FIPS, Common Criteria and Certification | TODO | `volumes/Volume08-Embedded-Security/Chapter10-FIPS-Common-Criteria-and-Certification.md` |
| 08 | 11 | Secure Firmware Update and Anti-rollback | TODO | `volumes/Volume08-Embedded-Security/Chapter11-Secure-Firmware-Update-and-Anti-rollback.md` |
| 08 | 12 | Debug Authentication and Production Lifecycle | TODO | `volumes/Volume08-Embedded-Security/Chapter12-Debug-Authentication-and-Production-Lifecycle.md` |
| 08 | 13 | Post-Quantum Cryptography | TODO | `volumes/Volume08-Embedded-Security/Chapter13-Post-Quantum-Cryptography.md` |
| 08 | 14 | Secure Coding and Firmware Vulnerabilities | TODO | `volumes/Volume08-Embedded-Security/Chapter14-Secure-Coding-and-Firmware-Vulnerabilities.md` |

## Volume 09 — Firmware Architecture

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 09 | 01 | Requirements, Interfaces and Constraints | TODO | `volumes/Volume09-Firmware-Architecture/Chapter01-Requirements-Interfaces-and-Constraints.md` |
| 09 | 02 | Layering, HAL and BSP | TODO | `volumes/Volume09-Firmware-Architecture/Chapter02-Layering-HAL-and-BSP.md` |
| 09 | 03 | State Machine and Event-driven Architecture | TODO | `volumes/Volume09-Firmware-Architecture/Chapter03-State-Machine-and-Event-driven-Architecture.md` |
| 09 | 04 | Error Handling and Recovery Architecture | TODO | `volumes/Volume09-Firmware-Architecture/Chapter04-Error-Handling-and-Recovery-Architecture.md` |
| 09 | 05 | Configuration and Non-volatile State | TODO | `volumes/Volume09-Firmware-Architecture/Chapter05-Configuration-and-Non-volatile-State.md` |
| 09 | 06 | Logging, Telemetry and Crash Diagnostics | TODO | `volumes/Volume09-Firmware-Architecture/Chapter06-Logging-Telemetry-and-Crash-Diagnostics.md` |
| 09 | 07 | Testability and Dependency Injection in C | TODO | `volumes/Volume09-Firmware-Architecture/Chapter07-Testability-and-Dependency-Injection-in-C.md` |
| 09 | 08 | Bootloader / Application Partitioning | TODO | `volumes/Volume09-Firmware-Architecture/Chapter08-Bootloader-Application-Partitioning.md` |
| 09 | 09 | Multi-core and Inter-processor Communication | TODO | `volumes/Volume09-Firmware-Architecture/Chapter09-Multi-core-and-Inter-processor-Communication.md` |
| 09 | 10 | Performance, Memory and Power Budget | TODO | `volumes/Volume09-Firmware-Architecture/Chapter10-Performance-Memory-and-Power-Budget.md` |
| 09 | 11 | Versioning, Compatibility and Migration | TODO | `volumes/Volume09-Firmware-Architecture/Chapter11-Versioning-Compatibility-and-Migration.md` |
| 09 | 12 | Production Firmware Case Studies | TODO | `volumes/Volume09-Firmware-Architecture/Chapter12-Production-Firmware-Case-Studies.md` |

## Volume 10 — Interview Handbook

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 10 | 01 | C Language Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter01-C-Language-Questions.md` |
| 10 | 02 | Pointer and Memory Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter02-Pointer-and-Memory-Questions.md` |
| 10 | 03 | Embedded and Hardware Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter03-Embedded-and-Hardware-Questions.md` |
| 10 | 04 | OS and Linux Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter04-OS-and-Linux-Questions.md` |
| 10 | 05 | C++ Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter05-Cpp-Questions.md` |
| 10 | 06 | Algorithm Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter06-Algorithm-Questions.md` |
| 10 | 07 | Security Questions | TODO | `volumes/Volume10-Interview-Handbook/Chapter07-Security-Questions.md` |
| 10 | 08 | Firmware System Design | TODO | `volumes/Volume10-Interview-Handbook/Chapter08-Firmware-System-Design.md` |
| 10 | 09 | Debugging Scenarios | TODO | `volumes/Volume10-Interview-Handbook/Chapter09-Debugging-Scenarios.md` |
| 10 | 10 | Mock Interviews | TODO | `volumes/Volume10-Interview-Handbook/Chapter10-Mock-Interviews.md` |
| 10 | 11 | Company-style Practice Sets | TODO | `volumes/Volume10-Interview-Handbook/Chapter11-Company-style-Practice-Sets.md` |
| 10 | 12 | Answer Rubrics and Evaluation Guide | TODO | `volumes/Volume10-Interview-Handbook/Chapter12-Answer-Rubrics-and-Evaluation-Guide.md` |
