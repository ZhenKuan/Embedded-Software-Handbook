---
title: "Chapter 04 — Register 到底是什麼？CPU 如何保存與操作資料？"
book: "Embedded Software Engineer Handbook"
volume: "Volume 01 — Computer Fundamentals for Embedded Engineers"
part: "Part 01 — How Computer Really Works"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 04 — Register 到底是什麼？CPU 如何保存與操作資料？

> Register 是 CPU 手邊的工作空間。  
> Memory 像倉庫，Register 像工作桌；CPU 大多數運算，都必須先把資料搬到工作桌上。

---

## Learning Objectives

完成本章後，你應該能夠：

- 解釋 Register 與 Memory 的差異。
- 分辨 General-purpose Register 與 Special-purpose Register。
- 理解 PC、SP、LR、Status Register 的角色。
- 解釋 CPU 為什麼通常不能直接對所有 Memory 資料做運算。
- 理解 Register Width、Data Width 與 CPU bitness 的關係。
- 理解 Function Argument、Return Value 與 Register 的關係。
- 說明 Caller-saved 與 Callee-saved Register。
- 理解 Register Allocation、Spilling 與 Compiler Optimization。
- 解釋 Status Flag 如何支援 `if`、比較與條件跳轉。
- 理解 Banked Register、Control Register、System Register 的用途。
- 使用 Debugger 觀察 Register 來定位 Firmware 問題。
- 回答常見 Embedded / Firmware 面試題。

---

## Prerequisites

建議先閱讀：

- Chapter 02：CPU、Load / Store、Fetch–Decode–Execute。
- Chapter 03：Memory、Address、Alignment、Memory Map。

---

# 1. 為什麼 CPU 需要 Register？

假設你要計算：

```c
int c = a + b;
```

CPU 通常不會直接在 DRAM 或 SRAM 裡完成加法。

典型流程是：

```text
Memory[a] → Load → Register
Memory[b] → Load → Register
Register + Register → ALU
Result Register → Store → Memory[c]
```

也就是：

```text
Load
→ Compute
→ Store
```

Register 的價值在於：

- 距離 ALU 很近。
- 存取延遲低。
- 指令可直接指定。
- 適合暫存運算資料與位址。
- 可保存 CPU 執行狀態。

---

# 2. Register 與 Memory 的差異

| 特性 | Register | Memory |
|---|---|---|
| 位置 | CPU Core 內部 | CPU 外部或 SoC Memory System |
| 數量 | 很少 | 很多 |
| 速度 | 非常快 | 較慢 |
| 容量 | 通常數十到數百個值 | KB、MB、GB |
| 存取方式 | 指令直接指定 | 透過 Load / Store |
| 用途 | 運算、位址、狀態 | 程式、資料、Buffer |

可以把它想成：

```text
Register = 工作桌
Cache    = 手邊抽屜
RAM      = 房間內倉庫
Flash    = 長期儲藏室
```

---

# 3. CPU 能否沒有 Register？

理論上可以設計不同模型，但現代 CPU 幾乎都大量使用 Register。

原因包括：

- ALU 需要快速 operand。
- Memory latency 太高。
- 指令編碼需要明確指定來源與目的。
- Function Call、Exception、Branch 都需要保存狀態。
- Pipeline 需要追蹤中間結果。

---

# 4. General-purpose Register

General-purpose Register，簡稱 GPR。

常用來保存：

- 整數
- Pointer
- Function Argument
- Return Value
- Loop Counter
- Temporary Result
- Address Offset

概念範例：

```asm
MOV r0, #5
MOV r1, #7
ADD r2, r0, r1
```

表示：

```text
r0 = 5
r1 = 7
r2 = r0 + r1 = 12
```

---

# 5. Register Width

## 5.1 32-bit Register

可直接保存 32-bit 值，例如：

```text
0x12345678
```

## 5.2 64-bit Register

可直接保存 64-bit 值，例如：

```text
0x1122334455667788
```

---

## 5.3 CPU 是 32-bit，代表什麼？

通常表示：

- General-purpose Register 寬度常為 32 bits。
- Native arithmetic 常以 32 bits 為主。
- Address width 常接近 32 bits。
- ABI 與 Pointer size 多半為 32 bits。

但不是所有細節都一定相同。

例如：

- 32-bit CPU 仍可能支援 64-bit arithmetic。
- 可能使用兩個 Register 組成 64-bit value。
- Address bus 寬度可能與 Register width 不同。

---

# 6. Special-purpose Register

除了 GPR，CPU 還有特殊用途 Register。

常見類型：

- Program Counter
- Stack Pointer
- Link Register
- Status Register
- Control Register
- Interrupt Mask Register
- Fault Status Register
- Vector Table Base Register
- Page Table Base Register

---

# 7. Program Counter

Program Counter，簡稱 PC。

它表示 CPU 取下一條指令所需的位址，或與目前執行位置相關的位址。

正常情況：

```text
PC → 下一條 instruction
```

遇到以下事件時，PC 會改變：

- Branch
- Function Call
- Function Return
- Interrupt
- Exception
- Fault
- Reset

---

## 7.1 為什麼 Crash 時先看 PC？

因為 PC 告訴你：

> CPU 出問題時，正在執行哪個位置？

如果 PC 是：

```text
0x08001234
```

可用 Map File / ELF / Disassembly 對照是哪個函式。

如果 PC 是：

```text
0xFFFFFFFF
0xDEADBEEF
0x00000000
```

常暗示：

- Return Address 被破壞。
- Function Pointer 無效。
- Stack Corruption。
- Null Function Pointer。
- Wild Jump。

---

# 8. Stack Pointer

Stack Pointer，簡稱 SP。

它指向目前 Stack 的相關位置。

Stack 常用來保存：

- Return Address
- Saved Register
- Local Variable
- Function Argument
- Exception Context

---

## 8.1 Stack Pointer 為什麼重要？

如果 SP 指向錯誤位置，任何：

- Function Call
- Interrupt
- Local Variable
- Context Save

都可能造成 Memory Corruption 或 Fault。

---

## 8.2 Stack 成長方向

不同架構可能不同。

常見情況：

```text
High Address
     ↓ Stack grows downward
Low Address
```

但不要把「Stack 一定向下成長」當成語言規則。

它是 ABI / Architecture / Implementation 細節。

---

# 9. Link Register

某些架構使用 Link Register 保存 Return Address。

例如概念上的：

```asm
BL function
```

會做：

```text
LR = return_address
PC = function_address
```

函式結束：

```asm
BX lr
```

回到 caller。

---

## 9.1 LR 為什麼會被壓入 Stack？

如果 function 內又呼叫另一個 function，LR 會被覆蓋。

所以 function 可能先保存 LR：

```asm
PUSH {lr}
...
POP {pc}
```

---

# 10. Status Register 與 Condition Flags

CPU 常有 Status Register，內含：

- Zero flag
- Negative flag
- Carry flag
- Overflow flag
- Interrupt mask
- Privilege state

常見旗標：

```text
Z = Zero
N = Negative
C = Carry
V = Overflow
```

---

# 11. Zero Flag

比較：

```c
if (x == 0)
```

可能生成：

```asm
CMP r0, #0
BEQ is_zero
```

`CMP` 更新 Zero Flag。

如果：

```text
x - 0 == 0
```

則：

```text
Z = 1
```

`BEQ` 根據 Z flag 決定跳轉。

---

# 12. Carry 與 Overflow 不一樣

這是常見面試題。

## Carry

主要描述 Unsigned Arithmetic。

例如 8-bit：

```text
255 + 1 = 0，並產生 Carry
```

## Overflow

主要描述 Signed Arithmetic 超出範圍。

例如 8-bit signed：

```text
127 + 1 = -128
```

硬體 bit pattern 會 wrap，但在 C 中 signed overflow 屬於 Undefined Behavior。

---

# 13. Negative Flag

通常反映結果最高 bit。

例如 32-bit：

```text
0xFFFFFFFF
```

最高 bit 為 1，N flag 可能被設置。

但「最高 bit 為 1」的意義取決於 signed 解讀。

---

# 14. Function Argument 如何放入 Register？

Calling Convention 會規定。

概念上：

```c
int add(int a, int b);
```

可能：

```text
a → r0
b → r1
return value → r0
```

Assembly：

```asm
ADD r0, r0, r1
BX  lr
```

---

## 14.1 參數太多怎麼辦？

如果 Register 不夠，剩餘參數可能放 Stack。

例如：

```c
foo(a, b, c, d, e, f);
```

可能：

```text
a-d → Register
e-f → Stack
```

具體由 ABI 決定。

---

# 15. Return Value 放在哪裡？

常見規則：

- 小型整數 → 指定 Return Register。
- Pointer → Return Register。
- 64-bit value → 一個或多個 Register。
- Large Struct → Caller 提供隱藏 Pointer。

例如：

```c
int foo(void)
{
    return 5;
}
```

可能：

```asm
MOV r0, #5
BX  lr
```

---

# 16. Caller-saved 與 Callee-saved

## 16.1 Caller-saved

Caller 如果要保留值，呼叫前自己保存。

適合暫存用途。

## 16.2 Callee-saved

Callee 若要使用，必須：

```text
Entry 時保存
Exit 前恢復
```

---

## 16.3 為什麼需要這個規則？

因為 Function Call 會跨越不同程式碼模組。

沒有規則，Caller 不知道：

- 哪些 Register 會被改掉。
- 哪些值能保留。
- 哪些需要放 Stack。

ABI 提供一致約定。

---

# 17. Prologue 與 Epilogue

Function Prologue 可能做：

- 保存 Register。
- 保存 LR。
- 調整 SP。
- 建立 Stack Frame。

Function Epilogue 則：

- 恢復 Register。
- 恢復 SP。
- 返回 Caller。

概念範例：

```asm
PUSH {r4, r5, lr}
SUB  sp, sp, #16
...
ADD  sp, sp, #16
POP  {r4, r5, pc}
```

---

# 18. Register Allocation

Compiler 會決定：

- 哪個變數放哪個 Register。
- 哪些值同時存在。
- 哪些值可重用同一 Register。
- 哪些值需放 Stack。

這個過程叫 Register Allocation。

---

## 18.1 為什麼同一個變數可能換 Register？

Compiler 不需讓一個 C Variable 永遠固定在同一 Register。

它只需保持程式可觀察行為正確。

---

## 18.2 Debugger 為什麼顯示 `<optimized out>`？

因為變數可能：

- 被完全刪除。
- 被常數取代。
- 被拆成多段 live range。
- 被放到不同 Register。
- 已不再存在。

---

# 19. Register Spilling

當同時需要保存的值太多，Register 不夠時，Compiler 會把某些值暫時放 Stack。

這叫 Spilling。

流程：

```text
Register value
→ Store to Stack
→ 使用 Register 做其他事
→ 再 Load 回來
```

Spilling 會增加：

- Load / Store
- Stack usage
- Execution time

---

# 20. Register Pressure

當程式同時需要很多 live value，稱為 Register Pressure 高。

常見原因：

- 大量 local variable
- 複雜 expression
- Loop unrolling
- Inlining
- Vector operation
- 64-bit arithmetic on 32-bit CPU

Compiler 可能因此增加 spill。

---

# 21. `register` Keyword

舊式 C 可寫：

```c
register int i;
```

它只是給 Compiler 的提示。

現代 Compiler 通常自行決定 Register Allocation。

不能依賴：

```c
register
```

保證變數一定在 Register。

---

# 22. Register 與 `volatile`

```c
volatile uint32_t status;
```

`volatile` 不代表變數不能暫時進 Register。

它的核心語意是：

> 對該 volatile object 的存取必須被視為可觀察行為。

Compiler 仍可在符合語意的前提下使用 Register。

---

# 23. Register 與 Pointer

假設：

```c
int x = 10;
int *p = &x;
```

可能：

```text
x 放 Stack
p 的值，也就是 x 的 address，放 Register
```

Dereference：

```c
int y = *p;
```

CPU：

```text
使用 Register 中的 address
→ Load Memory
→ 結果放另一個 Register
```

---

# 24. Pointer Arithmetic 在 Register 中怎麼發生？

```c
p++;
```

如果：

```c
int *p;
```

且 `sizeof(int) == 4`，概念上：

```text
p = p + 4
```

Assembly：

```asm
ADD r0, r0, #4
```

不是加 1 Byte，而是加一個 element size。

---

# 25. Register 與 Array Index

```c
x = a[i];
```

概念：

```text
base = address of a
offset = i * sizeof(element)
address = base + offset
load value
```

Assembly 可能利用 scaled addressing。

---

# 26. 32-bit CPU 如何處理 64-bit 值？

可能使用兩個 32-bit Register：

```text
High 32 bits
Low  32 bits
```

例如 64-bit addition：

```text
Low part add
→ Carry
→ High part add with carry
```

因此 64-bit operation 在 32-bit MCU 上通常成本較高。

---

# 27. Floating-point Register

有 FPU 的 CPU 可能有獨立 Floating-point Register。

例如保存：

- float
- double
- SIMD vector

若沒有 FPU，浮點運算可能：

- 使用 software library。
- 轉成整數序列。
- 大幅增加執行時間與 code size。

---

# 28. Vector / SIMD Register

SIMD：Single Instruction, Multiple Data。

一個 Register 可同時包含多個小資料：

```text
[8-bit][8-bit][8-bit][8-bit]...
```

常用於：

- Audio
- Image
- DSP
- Crypto
- ML inference

---

# 29. Control Register

Control Register 控制 CPU 或系統行為。

例如：

- Interrupt enable
- Privilege mode
- MPU / MMU
- Cache enable
- Vector table base
- Stack selection
- Floating-point access
- Security state

---

# 30. Cortex-M 常見特殊 Register

概念上常見：

- MSP
- PSP
- PRIMASK
- BASEPRI
- FAULTMASK
- CONTROL
- xPSR
- VTOR

---

## 30.1 MSP 與 PSP

MSP：Main Stack Pointer。

PSP：Process Stack Pointer。

RTOS 常使用：

- Handler mode 使用 MSP。
- Task 使用 PSP。

---

## 30.2 PRIMASK

可用於遮蔽多數可屏蔽中斷。

但濫用會：

- 增加 interrupt latency。
- 破壞 real-time response。
- 造成 system stall。

---

## 30.3 BASEPRI

可依 priority threshold 遮蔽部分中斷。

通常比完全關閉中斷更細緻。

---

# 31. Banked Register

某些架構在不同 CPU mode 使用不同 Register Bank。

目的：

- Exception entry 更快。
- 避免立即保存全部 Register。
- 隔離不同 mode 狀態。

例如：

```text
Normal mode SP
IRQ mode SP
FIQ mode SP
```

---

# 32. Shadow Register

有些 MCU / CPU 提供 Shadow Register，用於：

- 快速中斷。
- 安全狀態切換。
- Context switch。
- Fault recovery。

---

# 33. Register Reset Value

Peripheral register 與 CPU system register 通常有 Reset Value。

例如資料手冊：

```text
RESET_STATUS
Address: 0x40000010
Reset value: 0x00000001
```

但注意：

- 不同 Reset 類型可能不同。
- 某些 bit 為 sticky。
- 某些 register 在 warm reset 不清除。

---

# 34. Read-only、Write-only、Read/Write Register

Peripheral register 可能是：

- RO
- WO
- RW
- W1C
- W0C
- RC
- RS

---

## 34.1 W1C

Write One to Clear。

如果 status：

```text
bit 3 = 1
```

寫入：

```text
bit 3 = 1
```

反而清除此 flag。

錯誤使用 read-modify-write 可能誤清其他 bit。

---

# 35. Read-Modify-Write 問題

```c
REG |= MASK;
```

概念：

```text
Read REG
OR MASK
Write REG
```

如果某些 bit：

- W1C
- Hardware simultaneously updates
- Read has side effect

就可能出錯。

有些硬體提供：

- SET register
- CLEAR register
- TOGGLE register

避免 RMW race。

---

# 36. CPU Register 與 Peripheral Register 不同

這是常見混淆。

## CPU Register

- 位於 CPU core。
- 例如 r0、PC、SP。

## Peripheral Register

- 位於外設。
- 通常透過 MMIO Address 存取。
- 例如 UART_STATUS、GPIO_OUT。

兩者都叫 Register，但位置與用途不同。

---

# 37. Interrupt Entry 時 Register 發生什麼？

Exception entry 常需要保存 CPU Context。

可能保存：

- PC
- LR
- Status
- General-purpose Register
- Stack Pointer

部分由硬體自動保存，部分由 ISR / RTOS 保存。

---

# 38. Context Switch

RTOS 切換 Task 時，必須保存舊 Task Register Context，再恢復新 Task。

概念：

```text
Save:
r4-r11
SP
control state

Restore:
new task r4-r11
new task SP
return to task
```

Task 的本質之一，就是：

> 一組可恢復的 CPU Register State + Stack + Scheduling Metadata。

---

# 39. Register Corruption

Register Corruption 可能來自：

- ABI 違反。
- Inline Assembly clobber list 錯誤。
- ISR 沒保存必要 Register。
- Stack Corruption。
- Wrong context switch。
- Fault handler 恢復錯誤。

症狀可能：

- Function Return 後值莫名改變。
- PC 跑飛。
- Local variable 異常。
- 只有高最佳化才出現。

---

# 40. Inline Assembly 的風險

```c
__asm__("mov r0, #0");
```

若沒正確告知 Compiler：

- 哪些 Register 被修改。
- 是否修改 Memory。
- 是否修改 Condition Flags。

Compiler 可能做錯誤假設。

應使用正確的：

- Input constraint
- Output constraint
- Clobber list
- `volatile` assembly

---

# 41. Debugger 中的 Register Window

常見內容：

```text
r0-r12
sp
lr
pc
xPSR
CONTROL
PRIMASK
```

使用方式：

- 看參數是否正確。
- 看 return value。
- 看 SP 是否在合法範圍。
- 看 LR 是否指向 caller。
- 看 PC 是否在有效 code region。
- 看 flag 與 privilege state。

---

# 42. Crash Diagnosis Example

假設：

```text
PC = 0x00000000
LR = 0x08001235
SP = 0x20001FA0
```

初步推論：

- CPU 跳到 Null Address。
- LR 可能還是有效 caller return。
- 可能是 Null Function Pointer Call。

下一步：

1. 對照 LR 所在函式。
2. 看 LR 前的 call instruction。
3. 查看 function pointer來源。
4. 檢查 Stack。
5. 檢查 object lifetime。

---

# 43. Register 與 Security

敏感資料可能暫時存在 Register：

- AES key
- Hash state
- Private key scalar
- Password
- Authentication token

即使 Memory 被清零，Register 仍可能殘留。

高安全系統可能需要：

- Explicit register clearing。
- Context switch sanitization。
- Secure world register isolation。
- Debug access control。

---

# 44. Register 與 Side Channel

Register operation 本身也可能影響：

- Power consumption
- Electromagnetic emission
- Timing
- Hamming weight

因此 Crypto 實作需要考慮：

- Constant-time
- Masking
- Balanced implementation
- Hardware countermeasure

---

# 45. Register Renaming

Out-of-order CPU 可能有：

- Architectural Register
- Physical Register

軟體看到的是 Architectural Register。

CPU 內部用 Physical Register 解除假依賴。

這屬於 Microarchitecture。

---

# 46. Architectural State

Architectural State 是軟體可見的 CPU 狀態，例如：

- GPR
- PC
- Status Register
- System Register

Context Switch 與 Exception Return 必須正確恢復 Architectural State。

---

# 47. Microarchitectural State

可能包含：

- Cache
- Branch Predictor
- TLB
- Pipeline buffer
- Physical register file

通常不直接由一般程式讀取，但可能影響：

- Performance
- Timing
- Side Channel
- Speculative Execution

---

# 48. 常見誤解

## 誤解 1：Register 是一小塊 RAM

不精確。

Register 是 CPU Architecture 定義的操作狀態，不應簡單等同一般 SRAM。

## 誤解 2：所有變數都存在 Memory

錯。

可能只存在 Register，甚至被 Compiler 消除。

## 誤解 3：Function 參數一定在 Stack

錯。

很多 ABI 優先用 Register。

## 誤解 4：一個 C Variable 固定對應一個 Register

錯。

Compiler 可重用、拆分、消除。

## 誤解 5：`register` Keyword 能強制使用 Register

錯。

它不保證實體配置。

## 誤解 6：Peripheral Register 與 CPU Register 是同一種東西

錯。

前者通常是 MMIO Device State，後者在 CPU Core。

---

# 49. Embedded Best Practices

- 熟悉目標平台 ABI。
- Crash 時保存 PC、LR、SP、Status。
- Inline Assembly 必須正確宣告 clobber。
- ISR 與 Context Switch 要完整保存必要 Register。
- 不要假設 Function Argument 一定在 Stack。
- 不要依賴 Debug Build 中的變數位置。
- 對 MMIO 的 W1C / WO / RC bit 仔細閱讀手冊。
- 避免對副作用 Register 做不安全 RMW。
- 對安全資料考慮 Register residual。
- 量測高 Register Pressure code 的 stack spill。
- 使用 Compiler Explorer / objdump 學習 C 到 Assembly 映射。
- 把 Map File 與 Disassembly 納入除錯流程。

---

# 50. Interview Questions

## Q1：Register 與 RAM 差異？

Register 位於 CPU Core、數量少、速度快，供指令直接使用；RAM 容量大、延遲較高，通常透過 Load / Store 存取。

## Q2：PC、SP、LR 分別是什麼？

- PC：程式執行位址。
- SP：Stack 位置。
- LR：某些架構保存 Return Address。

## Q3：Local Variable 一定在 Stack 嗎？

不一定。Compiler 可放 Register、常數折疊或完全消除。

## Q4：Caller-saved 與 Callee-saved 差異？

Caller-saved 由呼叫者保存；Callee-saved 由被呼叫函式保存與恢復。

## Q5：Register Spilling 是什麼？

Register 不足時，Compiler 把暫存值存入 Stack，之後再載回。

## Q6：Carry 與 Overflow 差異？

Carry 主要反映 unsigned arithmetic；Overflow 主要反映 signed arithmetic 超出表示範圍。

## Q7：為什麼 `counter++` 不一定是 atomic？

可能是 Load、Add、Store 多條 instruction。

## Q8：Peripheral Register 的 W1C 是什麼？

Write One to Clear，寫 1 清除對應 status bit。

## Q9：Crash 時為什麼先看 PC、LR、SP？

它們能快速回答：

- 崩潰位置。
- 可能的 Caller。
- Stack 是否有效。

## Q10：Register Allocation 是誰決定的？

Compiler Backend 根據 ISA、ABI、最佳化與 live range 決定。

---

# 51. Exercises

## Easy

### E1

說明以下 Register 功能：

```text
PC
SP
LR
Status Register
```

### E2

將：

```c
c = a + b;
```

描述成 Load、Register Operation、Store。

### E3

為什麼 Function Return Value 常放 Register？

---

## Medium

### M1

分析：

```c
int foo(int a, int b, int c, int d, int e);
```

在只有四個 Argument Register 的 ABI 中，`e` 可能放哪裡？

### M2

為什麼 Function 內呼叫另一個 Function 時，LR 可能要先保存？

### M3

設計一個避免 W1C 誤操作的 Register Access API。

---

## Hard

### H1

說明 RTOS Context Switch 至少需要保存哪些 CPU 狀態，並解釋原因。

### H2

分析 Inline Assembly clobber list 寫錯可能造成的最佳化 Bug。

### H3

某 32-bit MCU 執行大量 64-bit arithmetic，說明可能產生的 Register Pressure 與 Stack Spill。

---

## Interview Challenge

### I1

面試官問：

> 「為什麼 Debugger 看不到某個 Local Variable？」

請從 Optimization、Register Allocation、Variable Lifetime、Inlining 回答。

### I2

面試官問：

> 「PC 跑到 0x00000000，可能有哪些原因？」

至少列出：

- Null Function Pointer
- Corrupted Return Address
- Invalid Vector
- Stack Corruption
- Bad Exception Return

---

# 52. Review Checklist

完成本章後，請確認你能回答：

- [ ] Register 為什麼存在？
- [ ] Register 與 Memory 差在哪裡？
- [ ] GPR 與 Special-purpose Register 有何不同？
- [ ] PC、SP、LR、Status Register 做什麼？
- [ ] Carry 與 Overflow 有何不同？
- [ ] Function Argument 與 Return Value 如何使用 Register？
- [ ] Caller-saved 與 Callee-saved 是什麼？
- [ ] Register Allocation 與 Spilling 是什麼？
- [ ] Peripheral Register 與 CPU Register 差在哪裡？
- [ ] W1C 為什麼可能讓 RMW 出錯？
- [ ] Interrupt 與 Context Switch 如何保存 Register？
- [ ] Crash 時如何利用 Register Dump 定位問題？
- [ ] Register 是否可能殘留敏感資料？

---

# 53. Summary

本章最重要的觀念是：

> **Register 是 CPU 直接操作資料與狀態的核心位置。**

CPU 執行程式時，常見流程：

```text
Memory
  ↓ Load
Register
  ↓ ALU / Compare / Shift
Register
  ↓ Store
Memory
```

Register 也保存 CPU 的執行生命線：

```text
PC → 執行到哪裡
SP → Stack 在哪裡
LR → 要回哪裡
Status → 運算與控制狀態
```

對 Embedded Engineer 而言，Register 不只是 Assembly 語法，而是：

- Function Call 的基礎。
- Interrupt 與 Context Switch 的基礎。
- Crash Diagnosis 的基礎。
- MMIO 與 Driver 的基礎。
- Compiler Optimization 的基礎。
- Security State 與敏感資料處理的基礎。

下一章將深入回答：

> **Instruction 到底是什麼？CPU 如何把一串 bit 解讀成 Load、Add、Branch 與 Function Call？**

---

# Further Reading

建議後續閱讀主題：

- ARM AAPCS
- RISC-V calling convention
- Cortex-M special registers
- Register allocation
- Compiler backend
- Function prologue and epilogue
- Exception entry and return
- RTOS context switch
- Peripheral register semantics
- Inline assembly constraints