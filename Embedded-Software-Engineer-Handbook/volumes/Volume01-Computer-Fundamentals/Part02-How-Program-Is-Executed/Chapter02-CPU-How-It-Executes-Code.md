---
title: "Chapter 02 — CPU 到底是什麼？它如何執行程式？"
book: "Embedded Software Engineer Handbook"
volume: "Volume 01 — Computer Fundamentals for Embedded Engineers"
part: "Part 01 — How Computer Really Works"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 02 — CPU 到底是什麼？它如何執行程式？

> CPU 不會執行 C 語言。  
> CPU 只會從記憶體取出一串 bit，依照指令集規則解碼，然後改變 Register、Memory 與控制流程。

---

## Learning Objectives

完成本章後，你應該能夠：

- 用工程語言說明 CPU 的基本組成。
- 解釋 Instruction Set Architecture（ISA）與 CPU microarchitecture 的差異。
- 說明 Fetch、Decode、Execute、Memory Access、Write-back 的基本流程。
- 理解 Program Counter、Stack Pointer、General-purpose Register、Status Register 的角色。
- 理解 ALU、Load/Store Unit、Branch Unit、Control Unit 各自負責什麼。
- 說明 C 程式如何經由 Compiler 轉成 CPU 可執行的指令。
- 理解 Function Call、Return、Stack Frame 在 CPU 層的基本機制。
- 理解 Interrupt、Exception、Fault 如何改變 CPU 執行流程。
- 分辨 MCU CPU 與 Application Processor 的主要差異。
- 用 JTAG / SWD / Debugger 觀察 CPU 真正在做什麼。
- 回答常見 Embedded / Firmware 面試題。

---

## Prerequisites

閱讀本章前，建議先理解上一章內容：

- Power、Clock、Reset。
- Boot ROM、Reset Handler。
- CPU 從 reset vector 開始執行。
- `main()` 之前有 startup code。

本章不要求你先會 Assembly，但會逐步建立最基本的 Assembly 閱讀能力。

---

# 1. CPU 不是「計算很快的黑盒子」

很多人對 CPU 的理解停留在：

> CPU 是電腦的大腦。

這句話很直觀，但對 Embedded Engineer 幾乎沒有實用價值。

工程上更精確的說法是：

> **CPU 是一個依照 Instruction Set Architecture，持續讀取、解碼並執行 machine instruction 的狀態機。**

CPU 的執行本質可以簡化成：

```text
讀取一條指令
    ↓
判斷這條指令要做什麼
    ↓
讀取需要的 Register / Memory
    ↓
執行運算或跳轉
    ↓
寫回結果
    ↓
取得下一條指令
```

這個過程每秒可以發生數百萬、數億，甚至數十億次。

---

# 2. CPU 看到的世界

假設你寫：

```c
int add(int a, int b)
{
    return a + b;
}
```

你看到的是：

- 變數
- 函式
- 型別
- return
- `+`

CPU 看不到這些抽象概念。

CPU 看到的更接近：

```text
把輸入參數放入某些 Register
把兩個 Register 相加
把結果放到回傳值 Register
跳回呼叫者
```

例如概念上的 Assembly：

```asm
ADD r0, r0, r1
BX  lr
```

這裡：

- `r0`：可能放第一個參數。
- `r1`：可能放第二個參數。
- `ADD`：執行加法。
- `lr`：可能保存 return address。
- `BX lr`：返回呼叫者。

不同 ISA、ABI 與 Compiler 會生成不同指令，但核心概念一致。

---

# 3. CPU 的主要組成

一個 CPU 可以先用下列模型理解：

```text
+---------------------------------------------------+
|                     CPU Core                      |
|                                                   |
|  +-----------+       +-------------------------+  |
|  | Registers |<----->| Arithmetic / Logic Unit |  |
|  +-----------+       +-------------------------+  |
|        ^                         ^                |
|        |                         |                |
|  +-----------+       +-------------------------+  |
|  | Control   |------>| Load / Store Unit       |--+--> Memory
|  | Unit      |       +-------------------------+  |
|  +-----------+                                  |
|        |                                         |
|  +-----------+       +-------------------------+  |
|  | Fetch /   |------>| Branch / Exception Unit |  |
|  | Decode    |       +-------------------------+  |
|  +-----------+                                  |
+---------------------------------------------------+
```

實際 CPU 可能還有：

- Pipeline
- Cache
- Branch Predictor
- Floating-point Unit
- SIMD / Vector Unit
- Memory Management Unit
- Debug Unit
- Performance Monitor
- Security Extension
- Multiple execution units

但初學者先掌握以下五個核心：

1. Register
2. ALU
3. Control Unit
4. Load / Store Unit
5. Program Counter / Branch mechanism

---

# 4. Instruction Set Architecture 是什麼？

## 4.1 ISA 的定義

Instruction Set Architecture，簡稱 ISA。

它定義 CPU 對軟體呈現的規則，例如：

- 有哪些指令。
- 有哪些 Register。
- 指令如何編碼。
- 如何讀寫 Memory。
- Exception 如何進入。
- privilege mode 如何區分。
- Atomic operation 如何做。
- Endianness 如何處理。
- Address width 是多少。

常見 ISA：

- ARM
- AArch64
- RISC-V
- x86 / x86-64
- MIPS
- PowerPC

---

## 4.2 ISA 與 Microarchitecture 不一樣

這是非常重要的面試觀念。

### ISA

回答：

> 軟體可以使用哪些指令與規則？

### Microarchitecture

回答：

> CPU 內部實際怎麼實作這些指令？

兩顆 CPU 可以支援同一個 ISA，但內部設計完全不同。

例如：

```text
CPU A：5-stage pipeline
CPU B：8-stage pipeline
CPU C：Out-of-order
CPU D：In-order
```

只要它們對外都正確執行同一套 ISA，Compiler 產生的程式就可能都能執行。

---

## 4.3 為什麼 Embedded Engineer 要懂 ISA？

因為你會遇到：

- Fault register
- Interrupt entry
- Register dump
- Calling convention
- Inline Assembly
- Context switch
- Boot code
- Exception vector
- Atomic instruction
- Memory barrier

如果完全不懂 ISA，很多低階問題只能靠猜。

---

# 5. Register：CPU 最直接操作的儲存空間

## 5.1 Register 是什麼？

Register 是 CPU core 內部可直接操作的高速儲存單元。

你可以把它理解為：

> CPU 手邊的工作桌。

Memory 像倉庫；Register 像桌面。

CPU 做運算時，資料通常要先進 Register。

---

## 5.2 常見 Register 類型

### General-purpose Register

用來存：

- 函式參數
- 暫存變數
- 位址
- 運算結果

### Program Counter

Program Counter，簡稱 PC。

它表示下一條或目前相關執行指令的位置。

### Stack Pointer

Stack Pointer，簡稱 SP。

它指向目前 stack 的頂端或相關位置。

### Link Register

某些架構用 Link Register 保存 return address。

例如 ARM 常見 `LR`。

### Status Register

保存狀態，例如：

- Zero flag
- Carry flag
- Negative flag
- Overflow flag
- Interrupt mask
- Current privilege state

### Special-purpose Register

例如：

- Vector table base
- Control register
- Fault status
- System configuration
- Page table base

---

# 6. ALU：算術與邏輯運算的核心

ALU 是 Arithmetic Logic Unit。

常見工作：

- Addition
- Subtraction
- AND
- OR
- XOR
- Shift
- Compare
- Increment
- Decrement

例如：

```c
x = a + b;
```

可能轉成：

```asm
ADD r0, r1, r2
```

概念上表示：

```text
r0 = r1 + r2
```

---

## 6.1 Compare 通常怎麼做？

很多 ISA 的 compare 指令不會保存結果，只更新 status flag。

例如：

```asm
CMP r0, #0
BEQ zero_case
```

概念：

```text
比較 r0 和 0
如果相等，Zero flag = 1
BEQ 根據 Zero flag 決定是否跳轉
```

---

## 6.2 C 的 `if` 最後會變成什麼？

```c
if (x == 0) {
    y = 1;
}
```

概念上：

```asm
CMP r0, #0
BNE skip
MOV r1, #1
skip:
```

所以 C 的條件判斷，最後通常是：

```text
Compare
→ Update flags
→ Conditional branch
```

---

# 7. Load / Store：CPU 如何讀寫 Memory？

大多數 RISC CPU 使用 Load / Store model。

這代表：

- 運算主要在 Register 之間進行。
- 讀 Memory 用 Load。
- 寫 Memory 用 Store。

例如：

```c
int x = *p;
```

概念：

```asm
LDR r0, [r1]
```

其中：

- `r1` 放位址 `p`
- 從 `[r1]` 指向的 Memory 讀資料
- 放入 `r0`

例如：

```c
*p = x;
```

概念：

```asm
STR r0, [r1]
```

---

## 7.1 Pointer 的 CPU 真相

C 程式：

```c
int *p = &x;
```

CPU 層面其實是：

> 某個 Register 或 Memory 位置裡，存放了 `x` 的 address。

Dereference：

```c
*p
```

CPU 層面就是：

> 使用 `p` 中的 address，發出一次 Memory read 或 write。

所以 Pointer 不是魔法。

Pointer 是地址，而 `*p` 是一次間接記憶體存取。

---

# 8. Fetch–Decode–Execute Cycle

最經典的 CPU 模型：

```text
Fetch
→ Decode
→ Execute
```

但現代 CPU 常拆得更細：

```text
Fetch
→ Decode
→ Read operands
→ Execute
→ Memory access
→ Write-back
```

---

## 8.1 Fetch

CPU 根據 Program Counter 從 instruction memory 取出指令。

```text
PC = 0x08000100
Memory[0x08000100] = instruction bits
```

---

## 8.2 Decode

CPU 判斷：

- 這是哪個 opcode？
- 使用哪些 Register？
- 是否有 immediate value？
- 是否為 branch？
- 是否要讀 Memory？
- 是否要更新 flags？

---

## 8.3 Execute

由對應 unit 執行：

- ALU 做加法。
- Branch Unit 判斷跳轉。
- Load/Store Unit 算 address。
- FPU 做浮點運算。

---

## 8.4 Memory Access

Load / Store 類指令會與 Memory subsystem 互動。

可能經過：

```text
CPU
→ Cache
→ Bus
→ SRAM / DRAM / Peripheral
```

---

## 8.5 Write-back

運算結果寫回 Register。

例如：

```text
r0 = r1 + r2
```

---

# 9. Pipeline：為什麼 CPU 可以同時處理多條指令？

如果每條指令都完整做完才開始下一條：

```text
Instruction 1：Fetch Decode Execute
Instruction 2：Fetch Decode Execute
Instruction 3：Fetch Decode Execute
```

效率有限。

Pipeline 允許階段重疊：

```text
Cycle 1：I1 Fetch
Cycle 2：I1 Decode | I2 Fetch
Cycle 3：I1 Execute | I2 Decode | I3 Fetch
```

這像工廠生產線。

---

## 9.1 Pipeline Hazard

常見 hazard：

### Data Hazard

後一條指令需要前一條尚未產生的結果。

```asm
ADD r0, r1, r2
SUB r3, r0, r4
```

第二條依賴 `r0`。

### Control Hazard

Branch 讓 CPU 不知道下一條該取哪裡。

```asm
CMP r0, #0
BEQ target
```

### Structural Hazard

多個操作競爭同一硬體資源。

---

## 9.2 Embedded Engineer 為什麼要知道 Pipeline？

因為它影響：

- Branch cost
- Interrupt latency
- Timing predictability
- Barrier instruction
- Self-modifying code
- Cache coherency
- Performance measurement

對 hard real-time system 特別重要。

---

# 10. Program Counter 與 Branch

## 10.1 Program Counter

PC 讓 CPU 知道下一條指令從哪裡取。

正常執行時：

```text
PC = PC + instruction_size
```

遇到 branch：

```text
PC = target_address
```

---

## 10.2 Branch 類型

- Unconditional branch
- Conditional branch
- Function call
- Function return
- Exception entry
- Interrupt return

---

## 10.3 `while` 迴圈最後是什麼？

```c
while (n > 1) {
    ret *= n--;
}
```

概念 Assembly：

```asm
loop:
    CMP   r0, #1
    BLE   done
    MUL   r1, r1, r0
    SUB   r0, r0, #1
    B     loop

done:
```

C 的 `while` 最後通常就是：

```text
比較
→ 條件跳轉
→ 執行 body
→ 跳回
```

---

# 11. Function Call 在 CPU 層發生什麼？

假設：

```c
int square(int x)
{
    return x * x;
}

int main(void)
{
    int y = square(5);
}
```

Function call 通常涉及：

1. 放置參數。
2. 保存 return address。
3. 跳到 function。
4. 建立 stack frame，必要時。
5. 執行 function。
6. 放置 return value。
7. 回到呼叫者。

---

## 11.1 Calling Convention

Calling Convention 定義：

- 參數放哪些 Register。
- 多餘參數放哪裡。
- 回傳值放哪個 Register。
- 哪些 Register 由 caller 保存。
- 哪些 Register 由 callee 保存。
- Stack alignment。
- Struct 如何傳遞。

這些規則屬於 ABI 的一部分。

---

## 11.2 Caller-saved 與 Callee-saved

### Caller-saved

呼叫者若想保留，自己先保存。

### Callee-saved

被呼叫函式若要使用，必須先保存，返回前恢復。

---

## 11.3 Stack Frame

典型 stack frame 可能包含：

- Local variable
- Saved register
- Return address
- Previous frame pointer
- Spilled temporary value

示意：

```text
High Address
+----------------------+
| Function arguments   |
+----------------------+
| Return address       |
+----------------------+
| Saved registers      |
+----------------------+
| Local variables      |
+----------------------+
Low Address
```

不同架構與最佳化選項會不同。

---

# 12. 為什麼有些 local variable 不在 Stack？

你寫：

```c
int add_one(int x)
{
    int y = x + 1;
    return y;
}
```

Compiler 可能完全不建立 stack frame。

因為：

- `x` 可以放 Register。
- `y` 可以放 Register。
- Function 很短。
- 沒有需要保存的 local state。

可能只產生：

```asm
ADD r0, r0, #1
BX  lr
```

所以：

> C 的 local variable 不等於一定存在 Stack。

Compiler 只要保持可觀察行為正確，就可以選擇 Register、Stack，甚至完全消除變數。

---

# 13. Optimization 如何改變 CPU 執行？

例如：

```c
int x = 3;
int y = x * 4;
```

Compiler 可能直接產生：

```text
y = 12
```

甚至如果 `y` 沒被使用，整段消失。

---

## 13.1 Constant Folding

編譯期直接算出常數。

## 13.2 Dead Code Elimination

刪除沒有可觀察效果的程式。

## 13.3 Inlining

把 function body 直接插入 caller，避免 call overhead。

## 13.4 Register Allocation

決定哪些值放在哪些 Register。

## 13.5 Loop Optimization

可能做：

- Unrolling
- Strength reduction
- Vectorization
- Loop-invariant code motion

---

## 13.6 為什麼 Debug Build 與 Release Build 行為不同？

因為 Optimization 改變：

- Instruction 排列
- Variable 位置
- Function 是否 inline
- 無用程式是否刪除
- Timing
- Stack usage

這也是為什麼某些 bug 只在 `-O2` 出現。

如果程式有 Undefined Behavior，最佳化後差異可能更明顯。

---

# 14. CPU 如何處理 `volatile`？

假設：

```c
volatile uint32_t *status =
    (volatile uint32_t *)0x40000000U;

while ((*status & 1U) == 0U) {
}
```

`volatile` 告訴 Compiler：

> 每次存取都必須保留，不能假設值不會被外部改變。

CPU 層面通常會產生重複 Load：

```asm
loop:
    LDR r0, [r1]
    TST r0, #1
    BEQ loop
```

沒有 `volatile` 時，Compiler 可能認為值不變，而把 Load 移出 loop。

但要注意：

> `volatile` 不是 CPU cache coherence，也不是 memory barrier，更不是 thread synchronization。

這些會在 Embedded Programming Volume 深入說明。

---

# 15. Interrupt 是什麼？

Interrupt 是外部或內部事件要求 CPU 暫時改變執行流程。

例如：

- Timer
- UART RX
- GPIO edge
- DMA complete
- Watchdog
- Network packet
- Security event

典型流程：

```text
CPU 執行一般程式
        ↓
Interrupt pending
        ↓
保存必要 context
        ↓
跳到 ISR
        ↓
處理事件
        ↓
恢復 context
        ↓
回到原程式
```

---

## 15.1 Interrupt 與 Polling

### Polling

CPU 一直讀 status：

```c
while ((UART->STATUS & RX_READY) == 0U) {
}
```

### Interrupt

硬體在事件發生時通知 CPU。

Polling 簡單，但可能浪費 CPU。

Interrupt 效率高，但系統複雜度增加。

---

# 16. Exception、Fault、Trap 的概念

不同 ISA 命名不同，但可以先用以下概念理解：

### Interrupt

通常由非同步外部事件造成。

### Exception

廣義上，CPU 進入特殊處理流程。

### Fault

執行錯誤，例如：

- Illegal instruction
- Misaligned access
- Bus error
- Memory protection violation
- Divide by zero
- Page fault

### System Call / Trap

軟體主動要求進入較高 privilege handler。

---

# 17. Cortex-M 的 Exception Model

Cortex-M 常見 exception：

- Reset
- NMI
- HardFault
- MemManage
- BusFault
- UsageFault
- SVCall
- PendSV
- SysTick
- External IRQ

Exception 進入時，硬體可能自動保存部分 context。

典型包含：

- r0-r3
- r12
- lr
- pc
- xPSR

這讓 ISR 可以更快進入。

---

# 18. HardFault 為什麼重要？

HardFault 是 Cortex-M 開發最常見的低階問題之一。

可能原因：

- Invalid pointer
- Stack corruption
- Illegal instruction
- Invalid return address
- Bus access failure
- Usage fault escalation

Debug 時應查看：

- Stacked PC
- Stacked LR
- CFSR
- HFSR
- BFAR
- MMFAR
- Stack Pointer
- Disassembly around PC

---

# 19. CPU Privilege Level

現代 CPU 不會讓所有程式擁有相同權限。

常見區分：

- User mode
- Kernel / Supervisor mode
- Machine mode
- Hypervisor mode
- Secure / Non-secure world

---

## 19.1 為什麼要有 Privilege？

為了限制：

- 哪些 instruction 可執行。
- 哪些 memory 可存取。
- 哪些 system register 可修改。
- 是否可以關閉 interrupt。
- 是否可以改 page table。
- 是否可以控制 debug / security state。

---

## 19.2 MCU 也有 Privilege 嗎？

有些 MCU 有。

例如 Cortex-M 可區分：

- Privileged Thread mode
- Unprivileged Thread mode
- Handler mode

再加上 MPU，可建立基本隔離。

---

# 20. MCU CPU 與 Application Processor

## 20.1 MCU CPU

典型特性：

- In-order
- Pipeline 較短
- Cache 小或沒有
- 通常沒有 MMU
- 記憶體延遲較可預測
- 功耗低
- Interrupt latency 較重要

例子：

- ARM Cortex-M
- 部分 RISC-V MCU core

---

## 20.2 Application Processor

典型特性：

- 多核心
- Out-of-order
- 大型 Cache
- MMU
- Branch Prediction
- Speculative Execution
- 高效能
- 執行 Linux / Android 等 OS

例子：

- ARM Cortex-A
- x86-64 CPU
- 高階 RISC-V application core

---

## 20.3 為什麼兩者思考方式不同？

MCU 常強調：

- Deterministic timing
- Low latency
- Low power
- Direct hardware control

Application Processor 常強調：

- Throughput
- Virtual memory
- Multi-process isolation
- Cache performance
- OS scheduling

---

# 21. In-order 與 Out-of-order

## In-order

指令大致依程式順序執行。

優點：

- 硬體簡單
- 功耗低
- Timing 較容易推估

## Out-of-order

CPU 可以在不破壞可觀察結果的前提下，重新安排內部執行順序。

優點：

- 更高效能
- 隱藏 Memory latency

缺點：

- 複雜
- 功耗高
- 對 memory ordering、security 有更多影響

---

# 22. Cache 與 CPU

CPU 很快，DRAM 很慢。

Cache 用來縮小速度差距。

```text
CPU Register
    ↓
L1 Cache
    ↓
L2 Cache
    ↓
L3 Cache
    ↓
DRAM
```

但 Cache 帶來新問題：

- Cache coherence
- DMA visibility
- Stale data
- Cache maintenance
- Memory ordering
- Timing unpredictability

這些將在後續章節深入說明。

---

# 23. Memory-Mapped I/O

Embedded CPU 常透過 Memory Address 操作 peripheral。

例如：

```c
#define GPIO_OUT (*(volatile uint32_t *)0x50000000U)

GPIO_OUT |= (1U << 3);
```

`|=` 不是單純的一次 Store，而是對 `GPIO_OUT` 的 volatile Read-Modify-Write：

```text
Read GPIO_OUT
→ OR mask
→ Write GPIO_OUT
```

在典型 MMIO 實作中，這會形成一次 bus read 與一次 bus write。只有當該 register 可安全讀取、所有 bit 都支援一般 RW 語意，而且沒有硬體同步更新競爭時，這種寫法才安全；遇到 W1C、read side effect、write-only 或專用 SET/CLEAR register 時，必須依 datasheet 改用對應操作。

平台的 address decoder 會把這些 MMIO read / write 送到 GPIO peripheral，而不是一般 RAM。

```text
CPU Load / Store
   ↓
System Bus
   ↓
Address Decoder
   ↓
GPIO Register
```

這就是 Memory-Mapped I/O。

---

# 24. CPU 與 Bus

CPU 不會直接接所有裝置。

中間通常有 Bus / Interconnect：

- AHB
- APB
- AXI
- TileLink
- Proprietary interconnect

CPU 的 Load / Store 會被轉換為 bus transaction。

Peripheral 則透過 memory address 被選中。

---

# 25. Multi-core CPU 的基本問題

多核心代表：

```text
Core 0
Core 1
Core 2
Core 3
```

可能同時存取相同 Memory。

這會帶來：

- Race condition
- Cache coherence
- Atomicity
- Memory ordering
- Lock
- Interrupt affinity
- Inter-processor interrupt

所以 Multi-core 不只是「更快」。

它要求軟體處理同步與一致性。

---

# 26. Atomic Operation

假設兩個 context 同時做：

```c
counter++;
```

你可能以為這是一個動作。

CPU 層面可能是：

```text
Load counter
Add 1
Store counter
```

如果中間被另一個 CPU 或 ISR 插入，就可能 lost update。

Atomic instruction 可讓某些 read-modify-write 操作不可分割。

常見機制：

- Exclusive load/store
- Compare-and-swap
- Atomic add
- Lock-prefixed instruction

---

# 27. C 程式到 Machine Code

完整流程：

```text
source.c
   ↓
Preprocessor
   ↓
Compiler
   ↓
Assembly
   ↓
Assembler
   ↓
Object file
   ↓
Linker
   ↓
Executable / Firmware image
   ↓
Loader / Boot ROM
   ↓
CPU executes instructions
```

本章聚焦最後一步：

> CPU 如何執行已經生成的 instruction。

Compiler、Assembler、Linker 會在後續章節深入說明。

---

# 28. 一個完整範例：C 到 CPU

C 程式：

```c
int sum_to_n(int n)
{
    int sum = 0;

    while (n > 0) {
        sum += n;
        n--;
    }

    return sum;
}
```

此範例有一個必要前置條件：所有中間累加結果都必須能由 `int` 表示。若 `sum += n` 超出 `int` 範圍，會發生 signed integer overflow，並構成 Undefined Behavior。

概念 Assembly：

```asm
MOV  r1, #0

loop:
CMP  r0, #0
BLE  done

ADD  r1, r1, r0
SUB  r0, r0, #1
B    loop

done:
MOV  r0, r1
BX   lr
```

逐步解釋：

```text
r0：輸入 n
r1：sum
CMP：比較 n 與 0
BLE：若 n <= 0 跳到 done
ADD：sum += n
SUB：n--
B：回到 loop
MOV：把 sum 放到 return register
BX lr：返回
```

---

# 29. CPU Debug：工程師真正要看什麼？

Debugger 常見資訊：

- PC
- SP
- LR
- General registers
- Status register
- Call stack
- Disassembly
- Memory
- Breakpoint
- Watchpoint
- Fault register

---

## 29.1 Breakpoint

讓 CPU 在某個 instruction address 停下。

用途：

- 確認是否執行到某處。
- 觀察 Register。
- 單步執行。

---

## 29.2 Watchpoint

監控某個 Memory address 的讀寫。

例如：

> 誰把這個變數改壞？

Watchpoint 可以在該 address 被寫入時停住。

---

## 29.3 Register Dump

系統 crash 時，至少保存：

- PC
- LR
- SP
- Status
- Fault registers
- General-purpose registers

這常足以定位問題。

---

# 30. Case Study：CPU 跑飛了

症狀：

- UART log 突然停止。
- Debugger 顯示 PC = 0xFFFFFFFE。
- LR 看起來異常。
- Stack memory 被覆寫。

可能原因：

- Buffer overflow
- Stack overflow
- Function pointer corruption
- Return address corruption
- Wrong vector table
- Invalid exception return
- Use-after-free
- Incorrect cast

除錯順序：

```text
查看 PC
→ 查看 LR
→ 查看 SP
→ 檢查 Stack 範圍
→ 反組譯 PC 附近
→ 對照 Map file
→ 尋找最後一個有效 call frame
```

---

# 31. Security Perspective

CPU 也是 security boundary 的執行者。

它可能提供：

- Privilege mode
- Secure / Non-secure state
- Memory protection
- Execute-never
- Pointer authentication
- Branch target protection
- Debug authentication
- Enclave / trusted execution
- Cryptographic extension

Secure Boot 驗證完成後，最終還是由 CPU：

- 設定 security state。
- 鎖定 debug。
- 配置 memory permission。
- 跳入下一個 trusted image。

---

# 32. Speculative Execution 的安全風險

高階 CPU 為了效能，可能先猜測並執行。

即使錯誤路徑的架構狀態被回復，microarchitectural state 仍可能留下痕跡。

這是某些 side-channel attack 的基礎。

對 Tier-1 Embedded Engineer 而言，至少要知道：

- Architectural state
- Microarchitectural state
- Cache side channel
- Speculation barrier
- Sensitive code isolation

---

# 33. 常見誤解

## 誤解 1：CPU 直接執行 C

錯。

CPU 執行 machine instruction。

## 誤解 2：一行 C 等於一條 instruction

錯。

可能是：

- 0 條
- 1 條
- 多條
- 一整個 function call

## 誤解 3：Local variable 一定在 Stack

錯。

Compiler 可能放 Register 或完全消除。

## 誤解 4：`counter++` 一定是 atomic

錯。

通常是 read-modify-write。

## 誤解 5：`volatile` 可以解決 multi-core synchronization

錯。

`volatile` 只約束 Compiler 的某些最佳化行為。

## 誤解 6：PC 永遠指向目前執行指令

不同架構與 pipeline 實作下，debug 所見語意可能不同，不能過度簡化。

---

# 34. Embedded Best Practices

- 發生 crash 時先保存 Register context。
- 熟悉平台的 ABI 與 calling convention。
- 對 ISR 保持短小。
- 不要假設 C expression 是 atomic。
- MMIO 使用正確的 `volatile` 型別。
- DMA 與 Cache 系統要做 coherency 管理。
- 不要依賴 Undefined Behavior。
- 使用 Map file 與 Disassembly 對照。
- 針對 hard real-time code 測量 worst-case latency。
- Fault handler 不要只做 infinite loop，應保存可診斷資訊。

---

# 35. Interview Questions

## Q1：CPU 如何執行 C 程式？

C 程式先經過 Compiler、Assembler、Linker 轉成 machine instruction。CPU 依照 Program Counter 從 Memory 取指令、解碼並執行。

---

## Q2：ISA 與 Microarchitecture 差異？

ISA 是軟體可見的指令與架構規則；Microarchitecture 是 CPU 內部如何實作這些規則。

---

## Q3：Register 與 Memory 差異？

Register 位於 CPU core 內，速度快、數量少；Memory 容量大、延遲高，CPU 通常透過 Load / Store 存取。

---

## Q4：Program Counter 是什麼？

保存或表示下一個／目前相關 instruction address，branch、call、return、exception 都會改變它。

---

## Q5：Function call 發生什麼？

參數依 calling convention 放入 Register 或 Stack，保存 return address，跳到 function，必要時建立 stack frame，回傳值放到指定 Register，最後返回 caller。

---

## Q6：為什麼 `counter++` 可能不是 atomic？

因為可能展開為 Load、Add、Store 三個步驟，中間可能被其他執行單元插入。

---

## Q7：Interrupt 與 Polling 差異？

Polling 是 CPU 主動反覆檢查；Interrupt 是事件發生時由硬體通知 CPU 改變執行流程。

---

## Q8：為什麼 Release Build 比 Debug Build 難除錯？

Optimization 會改變 instruction、變數位置、function inlining、執行順序與 call stack。

---

## Q9：MCU 與 Application Processor 最大差異？

MCU 偏低功耗、可預測 timing、直接硬體控制；Application Processor 偏高效能、MMU、Cache、多核心與 OS。

---

## Q10：HardFault 如何查？

查看 stacked PC、LR、SP、fault status register、stack memory、disassembly 與 map file。

---

# 36. Exercises

## Easy

### E1

請說明以下元件角色：

- PC
- SP
- LR
- ALU
- Load / Store Unit

### E2

將以下 C 敘述描述成 CPU 操作：

```c
*p = x + 1;
```

### E3

為什麼 CPU 不需要知道「變數名稱」？

---

## Medium

### M1

分析：

```c
if (x > 10) {
    y = x - 10;
}
```

可能需要哪些基本 instruction 類型？

### M2

說明 `counter++` 在 ISR 與 main 同時使用時的 race condition。

### M3

為什麼 Compiler 可能完全刪除：

```c
int x = 3;
int y = x + 5;
```

---

## Hard

### H1

設計一個 Fault Handler，至少保存：

- PC
- LR
- SP
- Fault Status
- Reset reason

並說明這些資訊如何協助診斷。

### H2

某 DMA 將資料寫入 RAM，但 CPU 讀到舊資料。

請從 Cache 與 Memory Coherency 角度分析可能原因。

### H3

比較 In-order MCU core 與 Out-of-order Application Processor 在 real-time behavior 上的差異。

---

## Interview Challenge

### I1

面試官問：

> 「為什麼一個 local variable 有時看不到對應的 stack memory？」

請從 Compiler optimization 與 Register allocation 回答。

### I2

面試官問：

> 「`volatile` 為什麼不能當作 thread synchronization？」

請從 Compiler、CPU ordering、Cache coherence 三個層次回答。

---

# 37. Review Checklist

完成本章後，請確認你能回答：

- [ ] CPU 的核心工作是什麼？
- [ ] ISA 與 Microarchitecture 有何不同？
- [ ] Fetch、Decode、Execute 各在做什麼？
- [ ] Register、PC、SP、LR 分別做什麼？
- [ ] C 的 `if`、`while`、function call 如何映射到 CPU？
- [ ] 為什麼 local variable 不一定在 Stack？
- [ ] Interrupt 如何改變執行流程？
- [ ] `counter++` 為什麼不一定 atomic？
- [ ] MCU CPU 與 Application Processor 差在哪裡？
- [ ] Crash 時應該先看哪些 Register？

---

# 38. Summary

本章最重要的觀念是：

> **CPU 不理解 C。CPU 只理解 ISA 定義的 machine instruction。**

CPU 的基本執行模型：

```text
PC 指向 instruction
    ↓
Fetch
    ↓
Decode
    ↓
Read operands
    ↓
Execute
    ↓
Memory access
    ↓
Write-back
    ↓
更新 PC
```

C 語言中的：

- Variable
- Pointer
- Function
- Loop
- Condition
- Return

最後都必須轉換成：

- Register operation
- Load / Store
- ALU operation
- Branch
- Call / Return
- Exception control flow

真正成熟的 Embedded Engineer，應該能在以下層次之間來回切換：

```text
C / C++
↕
Compiler
↕
Assembly
↕
ISA
↕
CPU
↕
Bus / Memory / Peripheral
```

下一章將深入回答：

> **Memory 到底是什麼？地址、容量、速度與資料排列之間有什麼關係？**

---

# Further Reading

建議後續閱讀主題：

- ARM Cortex-M architecture overview
- RISC-V privilege architecture
- Calling convention and ABI
- Interrupt and exception handling
- Compiler optimization
- Assembly basics
- Cache and memory hierarchy
- Atomic operation and memory ordering
- Debug architecture
