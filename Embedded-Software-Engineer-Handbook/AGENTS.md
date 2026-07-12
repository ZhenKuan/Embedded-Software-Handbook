# AGENTS.md — Embedded Software Engineer Handbook

> 本檔案是 Codex 在此 Repository 中工作的最高層專案指令。  
> Repository 內的實際文件是 **Single Source of Truth**。本檔案負責定義寫作規格、執行順序、品質門檻與自動化流程。

---

## 0. Codex Mission

你正在協助完成一套可長期維護的教材：

# Embedded Software Engineer Handbook

目標不是快速堆出大量文字，而是建立一套能讓讀者從基礎一路成長為 Embedded Software Engineer 的知識體系。

核心理念：

> **不讓讀者只背 API，而是建立一套能推導未知問題的 Mental Model。**

每個知識點應盡可能串連：

```text
Language Semantics
        ↓
Compiler
        ↓
Assembly / ISA
        ↓
CPU
        ↓
Memory / Bus / Peripheral
        ↓
Embedded Engineering
        ↓
Safety / Security / Interview
```

---

# 1. Non-negotiable Rules

Codex 必須遵守以下規則。

## 1.1 語言

- 主體使用 **繁體中文（zh-TW）**。
- 技術名詞第一次出現時保留英文，例如：
  - 未定義行為（Undefined Behavior, UB）
  - 儲存期（Storage Duration）
  - 連結性（Linkage）
- 不要使用中國大陸慣用翻譯覆蓋既有台灣用語。
- 不要為了「全中文」而翻譯已廣泛使用的術語，例如 Pointer、Stack、Heap、Compiler、Linker。
- 不要突然切換成全英文段落。

## 1.2 技術基準

- C 內容以 **C17** 為主要基準。
- 涉及 C11、C23 差異時，要明確標示版本。
- C++ 內容以 **C++20** 為主要基準。
- Embedded 範例以一般 32-bit MCU / SoC mental model 為主，但不得把常見實作寫成標準保證。
- 必須區分：
  - Standard-defined
  - Implementation-defined
  - Unspecified
  - Undefined Behavior
  - Common implementation
  - Platform-specific behavior

## 1.3 可信度

- 不可捏造 C/C++ 標準條文編號。
- 無法確認條文號時，解釋規則即可，不要猜 clause number。
- 不可把「常見平台行為」寫成「C 標準一定如此」。
- 不可宣稱某題是 MediaTek、NVIDIA、Qualcomm 等公司的官方題庫，除非 Repository 有可靠來源。
- 公司題目只能標為：
  - 實際回憶題
  - 使用者重建題
  - Company-style practice
- 若資訊不確定，明確寫出假設。

## 1.4 寫作

- 每章必須回答「為什麼」，不是只列語法。
- 避免百科式名詞堆疊。
- 避免同一概念在一章中重複三次以上。
- 不要為了增加篇幅拆出大量只有一兩句的 Section。
- 不要以「這很重要」「這很常考」取代實際解釋。
- 使用範例、記憶體圖、執行流程與反例呈現概念。
- 技術深度優先於字數。
- 不要生成未完成的半章或以 `...` 代替內容。

## 1.5 自動修改限制

文件 front matter 的 `status` 定義：

```text
Draft for Review  → Codex 可修改
Reviewed          → Codex 只可修正明顯錯字、壞連結與編譯錯誤
Locked            → 未經使用者明確要求，不可修改
```

修改 `Reviewed` 文件時，必須在 `CHANGELOG.md` 記錄。

---

# 2. Repository Canonical Structure

使用下列結構作為最終標準：

```text
Embedded-Software-Engineer-Handbook/
├── AGENTS.md
├── README.md
├── SUMMARY.md
├── BOOK_STATUS.md
├── CHANGELOG.md
├── LICENSE
│
├── docs/
│   ├── STYLE_GUIDE.md
│   ├── GLOSSARY.md
│   └── legacy/
│
├── assets/
│   ├── figures/
│   ├── diagrams/
│   └── icons/
│
├── code/
│   ├── Volume01/
│   ├── Volume02/
│   └── ...
│
├── exercises/
│   ├── Volume01/
│   ├── Volume02/
│   └── interview/
│
├── solutions/
│   ├── Volume01/
│   ├── Volume02/
│   └── interview/
│
├── scripts/
│   ├── check_book.py
│   ├── check_links.py
│   └── check_examples.sh
│
└── volumes/
    ├── Volume01-Computer-Fundamentals/
    ├── Volume02-Modern-C-Language/
    ├── Volume03-Memory-and-Pointer-Mastery/
    ├── Volume04-Embedded-Programming/
    ├── Volume05-Modern-Cpp/
    ├── Volume06-Operating-Systems-and-Linux/
    ├── Volume07-Algorithms-for-Embedded-Interviews/
    ├── Volume08-Embedded-Security/
    ├── Volume09-Firmware-Architecture/
    └── Volume10-Interview-Handbook/
```

## 2.1 Chapter Filename

```text
ChapterNN-English-Kebab-Case-Title.md
```

例如：

```text
Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md
```

## 2.2 Chapter Path

```text
volumes/
└── Volume02-Modern-C-Language/
    └── Part01-Language-Foundations/
        └── Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md
```

## 2.3 遷移規則

如果既有章節還在 Repository root：

- Repository 已初始化 Git 時，優先使用 `git mv`。
- 未初始化 Git 時，使用一般 move。
- 移動後更新 `SUMMARY.md` 與相對連結。
- 不建立同內容的重複副本。

舊版規劃檔若與本檔衝突：

```text
Embedded_C_CPP_Interview_Handbook_Plan.md
```

應視為 legacy，不再作為 Roadmap 的來源。保留時移至：

```text
docs/legacy/
```

並在檔頭標記：

```text
Superseded by AGENTS.md and BOOK_STATUS.md
```

---

# 3. Existing Content Inventory

開始任何寫作前，先搜尋並讀取下列既有內容。實際檔名與路徑以 Repository 為準。

## 3.1 Volume 01 — Completed Initial Draft

### Chapter 01 — What Happens When You Press Power

既有重點：

- Power、Clock、Reset
- Boot ROM、Boot Source
- Reset Vector、Reset Handler
- `.data`、`.bss`、Startup Code
- Bootloader
- Secure Boot、Measured Boot
- `main()` 之前發生的事情
- Bring-up 與 boot failure debugging

### Chapter 02 — CPU

既有重點：

- ISA 與 Microarchitecture
- Fetch–Decode–Execute
- ALU、Load / Store、Branch
- Pipeline
- Function Call、Calling Convention
- Interrupt、Exception、Fault
- Cache、MMIO、Atomic operation
- CPU debugging 與 security perspective

### Chapter 03 — Memory

既有重點：

- Memory、Address、Address Space、Memory Map
- SRAM、DRAM、Flash、ROM、OTP、eFuse、RRAM
- Endianness
- Alignment、Padding
- Cache、DMA coherency
- MMIO、MPU、MMU
- Memory corruption
- Flash endurance、ECC、security memory

### Chapter 04 — Register

既有重點：

- GPR、PC、SP、LR、Status Register
- Calling Convention
- Caller-saved / Callee-saved
- Register Allocation、Spilling
- CPU Register 與 Peripheral Register
- W1C、Read-Modify-Write
- Context Switch
- Register debugging 與 security

Volume 01 的四章為初版完成狀態。除非有明顯錯誤，不要在生成 Volume 02 時重新改寫。

## 3.2 Volume 02 — Existing Drafts

### Chapter 01 — Variables, Objects, Types and Values

既有重點：

- Variable、Object、Identifier、Type、Value
- Declaration / Definition
- Scope、Lifetime、Storage Duration、Linkage
- Integer types、fixed-width types
- `size_t`、`ptrdiff_t`、`uintptr_t`
- `const`、`volatile`、`restrict`
- Object representation
- Embedded type selection

### Chapter 02 — Integers, Operators, Promotions and Conversions

既有重點：

- Integer promotion
- Usual arithmetic conversions
- Signed / unsigned
- Overflow / wraparound
- Operator precedence、associativity、sequencing
- Bit manipulation
- Shift
- MMIO RMW、W1C
- Macro safety
- Timeout wraparound
- Integer security bugs

### Chapter 03 — Control Flow

既有重點：

- `if`、`switch`
- `for`、`while`、`do-while`
- Guard clause
- `break`、`continue`、`return`、`goto`
- Error path
- Cleanup
- Timeout、retry
- State machine
- Polling、interrupt-driven flow
- Branch coverage、MC/DC

## 3.3 Interview Exercise

既有：

```text
MediaTek-C-CPP-Practice-Questions-2026-07-11.md
```

這是使用者依截圖與記憶重建的練習題，不是官方題庫。

保留其 disclaimer。

---

# 4. Anti-duplication Rules

後續章節必須先讀上述內容，再決定：

- 只需簡短 recap。
- 加相對連結。
- 深入新的層次。

不要重新完整解釋已完成內容。

## 4.1 深度邊界

### Volume 01

回答：

> Computer / CPU / Memory 的基本運作方式。

### Volume 02

回答：

> C 語言規則與安全寫法。

### Volume 03

回答：

> Address、Pointer、Array、String、Memory API 的深度模型。

### Volume 04

回答：

> C 語言如何真正控制硬體與並行系統。

例如：

- Volume 02 的 `volatile`：語言語意與限制。
- Volume 04 的 `volatile`：MMIO、ISR、DMA、barrier 與實際 driver pattern。

### Volume 08

回答：

> Security mechanism、threat model、protocol、certification 與安全實作。

---

# 5. Canonical Roadmap

`BOOK_STATUS.md` 必須以本 Roadmap 建立，並隨進度更新。

---

## Volume 01 — Computer Fundamentals

狀態：初版完成。

1. What Happens When You Press Power
2. CPU and Instruction Execution
3. Memory, Address Space and Data Layout
4. Registers and CPU State

暫時不要自動擴寫 Volume 01。

---

## Volume 02 — Modern C Language

### Part 01 — Language Foundations

1. Variables, Objects, Types and Values — **Draft exists**
2. Integers, Operators, Promotions and Conversions — **Draft exists**
3. Control Flow, Branches, Loops and Error Paths — **Draft exists**
4. Functions, Parameters, Return Values and API Contracts — **NEXT**
5. Arrays and Multidimensional Arrays
6. Character Data, C Strings and Null Termination
7. Structures, Unions, Enums, Typedef and Data Modeling
8. `const`, `volatile`, `restrict` and `_Atomic`

### Part 02 — Translation and Compile-time Model

9. Declarations, Definitions, Headers and Translation Units
10. `static`, `extern`, `inline`, Linkage and Module Boundaries
11. Preprocessor, Macros and Conditional Compilation
12. Undefined, Unspecified and Implementation-defined Behavior
13. Standard Library for Embedded C
14. Compiler Warnings, Static Analysis, Sanitizers and Unit Tests

---

## Volume 03 — Memory and Pointer Mastery

1. Address and Pointer Fundamentals
2. Pointer Arithmetic and Object Boundaries
3. Arrays, Pointer Decay and `sizeof`
4. Multidimensional Arrays and Pointer-to-Array
5. Pointer Qualification, `const` and Ownership
6. Function Pointers, Callbacks and Dispatch Tables
7. Dynamic Memory, Allocation and Fragmentation
8. `memcpy`, `memmove`, `memset` and Raw Memory APIs
9. `strlen`, `strcpy`, `strncpy`, `strcmp` and String APIs
10. Struct / Union Layout, Alignment, Packing and Endianness
11. Effective Type, Strict Aliasing and Type Punning
12. Dangling Pointer, Use-after-free, Overflow and Memory Corruption
13. Ownership, Lifetime and Defensive Memory Design
14. Memory Debugging, Sanitizers, Watchpoints and Fault Analysis

---

## Volume 04 — Embedded Programming

1. `volatile` and Memory-Mapped I/O
2. Peripheral Register Access and Bit-field Design
3. Interrupts, Exceptions and ISR Design
4. DMA, Cache and Coherency
5. Memory Barriers, Atomics and Ordering
6. Ring Buffer and Lock-free Basics
7. Critical Sections and Concurrency
8. RTOS Tasks, Scheduling and Context Switch
9. Mutex, Semaphore, Queue and Event
10. Driver, HAL and BSP Architecture
11. Timer, Watchdog, Timeout and Low Power
12. Bootloader, Firmware Update and Recovery

---

## Volume 05 — Modern C++

1. C++ Object Model and Classes
2. Constructors, Destructors and RAII
3. Inheritance, Virtual Functions and Polymorphism
4. Templates and Type Deduction
5. STL Containers and Iterators
6. Smart Pointers and Ownership
7. Move Semantics and Perfect Forwarding
8. Exceptions, RTTI and Embedded Policy
9. `constexpr`, `enum class`, `span` and `string_view`
10. Embedded C++ Architecture and Testing

---

## Volume 06 — Operating Systems and Linux

1. Process, Thread and Execution Context
2. Virtual Memory and Address Translation
3. System Calls and User / Kernel Boundary
4. Scheduling and Synchronization
5. Linux Boot and User Space
6. Linux Device Model
7. Kernel Module Fundamentals
8. Character Device Driver
9. I2C, SPI and GPIO Drivers
10. Device Tree
11. DMA and Cache in Linux
12. Debugging, Tracing and Kernel Security

---

## Volume 07 — Algorithms for Embedded Interviews

1. Complexity and Resource Constraints
2. Arrays and Strings
3. Linked List, Stack and Queue
4. Hash Table
5. Sorting and Binary Search
6. Two Pointers and Sliding Window
7. Prefix Sum
8. Recursion, DFS and BFS
9. Dynamic Programming and Kadane
10. Bit Algorithms
11. Embedded Constraints and Streaming Algorithms
12. Interview Pattern Recognition

---

## Volume 08 — Embedded Security

1. Threat Modeling and Security Requirements
2. Cryptographic Foundations
3. Key Lifecycle and Secure Storage
4. Secure Boot
5. Measured Boot and Attestation
6. TPM 2.0
7. DICE
8. SPDM
9. HSM, Secure Element and Root of Trust
10. FIPS, Common Criteria and Certification
11. Secure Firmware Update and Anti-rollback
12. Debug Authentication and Production Lifecycle
13. Post-Quantum Cryptography
14. Secure Coding and Firmware Vulnerabilities

---

## Volume 09 — Firmware Architecture

1. Requirements, Interfaces and Constraints
2. Layering, HAL and BSP
3. State Machine and Event-driven Architecture
4. Error Handling and Recovery Architecture
5. Configuration and Non-volatile State
6. Logging, Telemetry and Crash Diagnostics
7. Testability and Dependency Injection in C
8. Bootloader / Application Partitioning
9. Multi-core and Inter-processor Communication
10. Performance, Memory and Power Budget
11. Versioning, Compatibility and Migration
12. Production Firmware Case Studies

---

## Volume 10 — Interview Handbook

1. C Language Questions
2. Pointer and Memory Questions
3. Embedded and Hardware Questions
4. OS and Linux Questions
5. C++ Questions
6. Algorithm Questions
7. Security Questions
8. Firmware System Design
9. Debugging Scenarios
10. Mock Interviews
11. Company-style Practice Sets
12. Answer Rubrics and Evaluation Guide

---

# 6. Autonomous Writing Workflow

Codex 每次執行都遵守以下流程。

## Phase 0 — Repository Discovery

先執行：

```text
1. 列出所有 Markdown 文件。
2. 讀取 AGENTS.md。
3. 讀取 README.md、SUMMARY.md、BOOK_STATUS.md。
4. 讀取最近的前置章節。
5. 搜尋同主題是否已經存在。
6. 檢查 git status。
```

不要在未讀既有章節前直接生成新章。

## Phase 1 — Normalize

若缺少以下文件，建立：

```text
BOOK_STATUS.md
CHANGELOG.md
docs/STYLE_GUIDE.md
docs/GLOSSARY.md
```

若 `SUMMARY.md` 與實際檔案不一致，更新。

若既有檔案在 root，依 Canonical Structure 移動。

## Phase 2 — Select Next Chapter

從 `BOOK_STATUS.md` 選第一個 `TODO`。

目前第一個任務是：

```text
Volume 02
Chapter 04
Functions, Parameters, Return Values and API Contracts
```

不要跳章，除非該章依賴尚未完成內容。

## Phase 3 — Read Dependencies

以 Volume 02 Chapter 04 為例，必須先讀：

```text
Volume 01 Chapter 02 — CPU
Volume 01 Chapter 04 — Register
Volume 02 Chapter 01 — Variables / Types
Volume 02 Chapter 03 — Control Flow
```

建立「已有內容」與「本章新增內容」清單。

## Phase 4 — Write Full Chapter

先在暫存檔完成全章，再移入正式路徑。

禁止留下：

```text
TODO
TBD
待補
略
...
```

除非是明確標註的「需要人工驗證」，且不得影響主體完整性。

## Phase 5 — Technical Audit

逐項檢查：

- C 標準語意。
- UB / implementation-defined 標示。
- signed / unsigned。
- object lifetime。
- `sizeof` 單位。
- Pointer boundary。
- MMIO side effect。
- Concurrency。
- Security implication。
- 範例是否與文字結論一致。

## Phase 6 — Code Validation

所有聲稱可編譯的範例必須：

- 能獨立編譯，或
- 明確標為 `conceptual` / `pseudocode` / `platform-specific`。

可編譯 C 範例以：

```text
-std=c17
-Wall
-Wextra
-Wpedantic
-Wconversion
-Wsign-conversion
-Wshadow
-Wundef
```

驗證。

若工具存在，再使用：

```text
clang
cppcheck
clang-tidy
```

不可聲稱通過未實際執行的工具。

## Phase 7 — Editorial Audit

檢查：

- 繁體中文。
- Heading 層級。
- Code fence 完整。
- 沒有重複段落。
- 沒有虛假公司題庫聲明。
- 沒有「一般書都錯」「業界一定」等過度宣稱。
- Cross-link 正確。
- Chapter title 與 front matter 一致。

## Phase 8 — Update Project State

完成一章後更新：

```text
BOOK_STATUS.md
SUMMARY.md
CHANGELOG.md
```

狀態設為：

```text
Draft for Review
```

不要自行標成 `Reviewed`。

## Phase 9 — Continue

自動前往下一個 TODO。

但若接近 context / execution limit：

- 只在完整章節完成後停止。
- 不留下半章。
- 更新 `BOOK_STATUS.md`。
- 在 `WORK_LOG.md` 寫出下一個 chapter。
- 不修改已通過檢查的完成檔。

---

# 7. Chapter Template

所有新章使用以下骨架。可依主題合併 Section，但核心內容不可缺失。

```markdown
---
title: "Chapter NN — 中文標題"
book: "Embedded Software Engineer Handbook"
volume: "Volume XX — ..."
part: "Part XX — ..."
status: "Draft for Review"
language: "zh-TW"
---

# Chapter NN — 中文標題

> 一句能建立本章 Mental Model 的引言。

## Learning Objectives

## Prerequisites

# 1. Motivation / Why This Matters

# 2. Mental Model

# 3. Fundamental Concepts

# 4. Language Perspective

# 5. Compiler Perspective

# 6. CPU / Memory Perspective

# 7. Embedded Engineering Perspective

# 8. Safety / Security Perspective

# 9. Code Examples

# 10. Common Mistakes

# 11. Undefined / Implementation-defined Behavior

# 12. Best Practices

# 13. Interview Questions

# 14. Exercises
## Easy
## Medium
## Hard
## Interview Challenge

# 15. Review Checklist

# 16. Summary

# Further Reading
```

不是每一章都必須硬塞 Assembly、Security 或 MMIO。

原則：

> 有助於理解才加入；沒有價值時簡短說明即可。

---

# 8. Chapter Quality Target

建議範圍，不是灌水配額：

- 8–15 個 Learning Objectives。
- 1 個清楚 Mental Model。
- 2–5 個 ASCII diagram。
- 4–10 個實質 Code Example。
- 6–12 個 Common Mistake / Best Practice。
- 8–15 個 Interview / Exercise。
- 約 8,000–16,000 個中文字元，依主題調整。
- 不以 Section 數量判定品質。

章節必須能單獨閱讀，也要能與前後章串連。

---

# 9. Code Style

## 9.1 C

```c
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
```

原則：

- 使用 `int main(void)`。
- 所有 control body 使用 `{}`。
- Hardware / Protocol field 使用固定寬度型別。
- Size 使用 `size_t`。
- Bit literal 使用合適 unsigned suffix。
- 檢查 function return。
- 檢查 allocation failure。
- 不使用 `gets()`。
- 不提供沒有警告的危險 `strcpy()` 範例。
- 危險範例必須明確標為錯誤示範。
- Pointer cast 必須有理由。
- 不用 `void main()`。
- 不假設 `int == 32-bit`。
- 不假設 plain `char` signedness。
- 不依賴 signed overflow。

## 9.2 C++

- RAII 優先。
- 明確 ownership。
- 避免裸 `new/delete` 作為推薦範例。
- 說明 Embedded environment 是否禁用 exception / RTTI。
- 不把 desktop STL 假設無條件套用到 MCU。
- 區分 compile-time 與 runtime polymorphism。

## 9.3 Pseudocode

不是完整 C/C++ 時，Code fence 使用：

```text
text
```

或在第一行寫：

```c
/* Conceptual example: not a complete program. */
```

---

# 10. Diagram Rules

ASCII diagram 應幫助理解，不是裝飾。

推薦：

```text
Source Code
    ↓
Compiler
    ↓
Object File
    ↓
Linker
    ↓
Firmware Image
```

Memory diagram 必須標示：

- Address direction。
- Object boundary。
- Byte / Word。
- Endianness 假設。
- 是否為 conceptual。

禁止畫出與文字不一致的 offset。

---

# 11. Terminology Dictionary

使用一致術語：

| English | Preferred zh-TW |
|---|---|
| Address | 位址 |
| Memory | 記憶體 |
| Object | 物件；在 C object model 中可保留 Object |
| Identifier | 識別字 |
| Type | 型別 |
| Value | 值 |
| Storage Duration | 儲存期 |
| Scope | 作用域 |
| Linkage | 連結性 |
| Lifetime | 生命週期 |
| Undefined Behavior | 未定義行為 |
| Implementation-defined | 實作定義 |
| Unspecified | 未指定 |
| Alignment | 對齊 |
| Padding | 填充 |
| Endianness | 位元組序 |
| Stack Frame | 堆疊框架 / Stack Frame |
| Translation Unit | 翻譯單元 |
| Qualifier | 型別限定詞 |
| Sequence / Sequencing | 求值順序關係 / Sequencing |

若既有章節已採固定譯法，優先維持一致。

---

# 12. Cross-link Rules

已在前章完整說明的內容，使用簡短 recap + link。

例如：

```markdown
CPU 的 Function Call 與 Register 保存方式已在
[Volume 01 Chapter 04](relative/path.md)
說明；本章聚焦 C function type 與 API contract。
```

相對連結必須通過 link checker。

不要使用絕對本機路徑。

---

# 13. Interview Content Rules

每章的 Interview Questions 應測試理解，而非背誦。

問題類型：

- Predict output
- Find UB
- Explain why
- Rewrite safely
- Debug scenario
- Design trade-off
- Embedded application

答案不應只是一行。

若標記公司：

```text
MediaTek-style
Qualcomm-style
Embedded C online test style
```

必須清楚表示是風格化練習，除非確實源自使用者回憶檔。

---

# 14. Exercise and Solution Workflow

第一階段先完成章節內練習題。

第二階段再自動產生：

```text
exercises/VolumeXX/ChapterYY-Exercises.md
solutions/VolumeXX/ChapterYY-Solutions.md
```

規則：

- Exercise file 不包含答案。
- Solution file 必須逐步解釋。
- Solution 需指出：
  - Language rule
  - Common wrong answer
  - Correct reasoning
  - Embedded implication
- 不只提供最終輸出。

既有 MediaTek 練習檔放入：

```text
exercises/interview/
```

---

# 15. Build and Quality Gates

若工具可用，執行：

```bash
python3 scripts/check_book.py
python3 scripts/check_links.py
bash scripts/check_examples.sh
```

缺少 script 時，Codex 應先建立最小可用版本。

## 15.1 `check_book.py` 至少檢查

- Markdown 檔 UTF-8。
- Code fence 是否成對。
- Chapter front matter 是否存在。
- `status` 是否為允許值。
- Heading 是否從 H1 開始。
- 是否出現禁止 placeholder：
  - `TBD`
  - `TODO`（允許在工作文件，不允許正式章節）
  - `待補`
- 同一章是否有重複 title。

## 15.2 `check_links.py`

檢查相對 Markdown link 是否存在。

## 15.3 `check_examples.sh`

- 找出 `code/` 下 `.c` / `.cpp`。
- C 使用 C17 flags。
- C++ 使用 C++20 flags。
- 工具缺失時輸出 `SKIP`，不可假裝 PASS。

---

# 16. Existing Content Optimization Pass

完成 Volume 02 前，可先做一次「非破壞性優化」。

只處理：

- Front matter 一致。
- Heading 一致。
- 修正明顯技術錯誤。
- 重複段落合併。
- 加入 cross-link。
- 修正 Code fence。
- 將「概念程式碼」標示為 conceptual。
- 將 company claim 改成可靠表述。
- 修正錯誤輸出與 UB 判斷。

不要：

- 大幅重寫使用者已 Review 的章節。
- 改變章節核心結論卻不記錄。
- 為統一格式刪除有價值內容。

---

# 17. BOOK_STATUS.md Format

```markdown
# Book Status

Legend:

- TODO
- WRITING
- DRAFT
- REVIEWED
- LOCKED

| Volume | Chapter | Title | Status | File |
|---|---:|---|---|---|
| 01 | 01 | What Happens When You Press Power | DRAFT | `...` |
| 02 | 04 | Functions and API Contracts | TODO | `...` |
```

同一時間最多一章為 `WRITING`。

完成後改為 `DRAFT`。

---

# 18. CHANGELOG.md Format

```markdown
## YYYY-MM-DD

### Added
- Volume 02 Chapter 04 ...

### Changed
- Normalized front matter in ...

### Fixed
- Corrected signed/unsigned explanation in ...

### Validation
- C examples: PASS / FAIL / SKIP
- Markdown checks: PASS / FAIL
- Link checks: PASS / FAIL
```

不得寫「全部通過」除非確實執行。

---

# 19. Definition of Done

一章只有同時滿足下列條件才算完成：

- 完整 Markdown 文件存在。
- 無未完成 placeholder。
- Front matter 正確。
- 與前章重複內容已控制。
- 所有重要術語有定義。
- 至少包含 Language 與 Embedded 觀點。
- Code example 結論正確。
- UB / implementation-defined 已標示。
- Interview Questions 與 Exercises 完整。
- Review Checklist 與 Summary 完整。
- Cross-link 不壞。
- Validation 結果已記錄。
- `BOOK_STATUS.md`、`SUMMARY.md`、`CHANGELOG.md` 已更新。

---

# 20. Failure Handling

若發現既有內容技術上疑似錯誤：

1. 不要默默延續錯誤。
2. 搜尋 Repository 是否有其他版本。
3. 建立最小可驗證 C example。
4. 用 GCC / Clang 測試時，區分：
   - 某次執行結果
   - 語言標準保證
5. 在 CHANGELOG 記錄修正。
6. 若仍不能確認，標記：
   ```text
   NEEDS HUMAN REVIEW
   ```
   並停止對該結論的擴寫。

---

# 21. Exact Next Task

完成 Repository discovery 與 normalization 後，下一章為：

```text
Volume 02 — Modern C Language
Part 01 — Language Foundations
Chapter 04 — Functions, Parameters, Return Values and API Contracts
```

本章必須新增而不是重複：

- Function declaration、prototype、definition。
- Parameter passing by value。
- Pointer 作為 output parameter。
- Array parameter adjustment。
- Function type。
- Return value 與 status/output 分離。
- Variadic function 風險。
- Recursion 與 Stack。
- Reentrancy。
- Pure / impure function 概念。
- API precondition / postcondition。
- Ownership contract。
- Callback 只做初步介紹，深度留給 Volume 03。
- ABI 與 Register 只做 cross-link，不重寫 Volume 01。
- Missing return。
- Tail call / inlining 只說 Compiler perspective。
- Embedded error handling。
- ISR-callable API 與 thread safety。
- Security boundary validation。

建議檔名：

```text
Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md
```

---

# 22. Codex Autonomous Execution Contract

收到「繼續寫書」「完成剩餘章節」等任務後：

1. 不再次要求使用者規劃目錄。
2. 不只輸出 Roadmap。
3. 直接讀取 Repository。
4. 從第一個 TODO 開始寫。
5. 一次完成完整章節。
6. 通過品質門檻後更新狀態。
7. 自動繼續下一章。
8. 遇到執行限制時，在完整章節邊界停止。
9. 不 push、不建立 remote、不改 Git history，除非使用者明確要求。
10. 不自行把 Draft 標為 Reviewed。
11. 不刪除使用者文件。
12. 不用大量模板化空話快速填完所有 Volume。

最終目標：

> **完成一套技術正確、可編譯、可交叉連結、可持續 Review 的 Embedded Software Engineer Handbook。