---
title: "Chapter 03 — Memory 到底是什麼？位址、資料與存取如何運作？"
book: "Embedded Software Engineer Handbook"
volume: "Volume 01 — Computer Fundamentals for Embedded Engineers"
part: "Part 01 — How Computer Really Works"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 03 — Memory 到底是什麼？位址、資料與存取如何運作？

> CPU 不會「直接知道變數」。  
> CPU 只會對某個位址發出讀取或寫入，並依照指令規則處理收到的 bit。

---

## Learning Objectives

完成本章後，你應該能夠：

- 解釋 Memory、Address、Byte、Word、Bus Width 的基本關係。
- 說明 CPU 如何透過位址空間（Address Space）存取 RAM、Flash 與 Peripheral。
- 分辨 SRAM、DRAM、Flash、ROM、EEPROM、Register 的用途與特性。
- 理解位元組定址（Byte-addressable）與資料寬度。
- 理解 Little Endian、Big Endian 與 Multi-byte Data Layout。
- 理解 Alignment、Padding、Misaligned Access。
- 說明 `.text`、`.rodata`、`.data`、`.bss` 與實體記憶體的關係。
- 解釋 Stack、Heap、Global、Static 物件大致位於哪裡。
- 理解 Memory-Mapped I/O 的基本原理。
- 理解 Cache、DMA、Memory Coherency 的核心問題。
- 理解 ECC、Parity、Retention、Wear、Endurance 等 Embedded Memory 特性。
- 系統化分析常見的 Memory Corruption 與 Address Fault。
- 回答常見 Embedded / Firmware 面試題。

---

## Prerequisites

建議先閱讀：

- Chapter 01：Power、Reset、Boot ROM、Startup Code。
- Chapter 02：CPU、Register、Load / Store、Instruction。

本章不要求你熟悉 Pointer，但本章會建立後續 Pointer 章節所需的位址模型。

---

# 1. 為什麼 Memory 是 Embedded 的核心？

對應用程式工程師來說，Memory 可能只是：

- 宣告變數。
- 配置物件。
- 呼叫 `malloc()`。
- 遇到 out-of-memory。

但對 Embedded Engineer 來說，Memory 直接決定：

- Firmware 放在哪裡。
- CPU 從哪裡取指令。
- Stack 能有多大。
- DMA 是否能看見資料。
- Peripheral register 如何存取。
- Bootloader 如何搬移 image。
- Cache 是否造成舊資料。
- Reset 後哪些資料保留。
- Security boundary 如何劃分。
- 效能、功耗、成本與可靠性。

因此，Memory 不是單純的「存東西的地方」。

它是整個 Embedded 系統的結構骨架。

---

# 2. 先建立最基本的 Mental Model

最簡化的模型：

```text
CPU
 │
 │ Address + Read/Write + Data
 ▼
Memory System
 │
 ├── Flash / ROM
 ├── SRAM
 ├── DRAM
 ├── Peripheral Registers
 └── External Devices
```

CPU 發出：

```text
我要讀取位址 0x20000000
```

或：

```text
我要把 0x12345678 寫到位址 0x40001000
```

Memory system 根據 Address 判斷：

- 這是 SRAM？
- Flash？
- GPIO register？
- UART register？
- 不存在的位址？

這個判斷通常由 Address Decoder、Bus Fabric、Memory Controller 共同完成。

---

# 3. Memory 儲存的是什麼？

Memory 儲存的是 bit。

```text
0 或 1
```

八個 bit 組成一個 Byte：

```text
1 Byte = 8 bits
```

例如：

```text
0100 0001
```

可以被解讀為：

- 十進位 65
- 十六進位 0x41
- ASCII 字元 `'A'`
- 某個 instruction 的一部分
- 某個 pointer 的一部分
- 某個 status register 的 bit pattern

Memory 本身通常不知道這些 bit「代表什麼」。

> **資料的意義由使用它的軟體與指令決定。**

同一組 bit：

```text
0x3F800000
```

可能被解讀為：

- 整數 1065353216
- 在 `float` 採用 32-bit IEEE-754 binary32 的平台上，解讀為 float 1.0
- 一個 address
- 在 `CHAR_BIT == 8` 的平台上，四個 raw bytes

---

# 4. Address 是什麼？

Address 是 Memory location 的識別值。

可以把 Memory 想成一排有編號的格子：

```text
Address        Content
0x20000000     0x11
0x20000001     0x22
0x20000002     0x33
0x20000003     0x44
```

如果系統是 byte-addressable，則每個 address 對應一個 Byte。

這是現代 CPU 最常見的模式。

---

## 4.1 Address 不是資料本身

假設：

```text
0x20000000 這個位址裡存放 0x2A
```

則：

- `0x20000000` 是位址。
- `0x2A` 是位址中的資料。

這個差異是 Pointer 的核心。

---

## 4.2 32-bit 與 64-bit Address Space

如果 address 是 32 bits，理論上可表示：

```text
2^32 bytes = 4 GiB
```

如果 address 是 64 bits，理論上可表示非常大的空間。

但注意：

> Address width 不等於實際安裝的 RAM 容量。

一顆 32-bit MCU 可能只有：

- 256 KB Flash
- 64 KB SRAM

其餘 address range 可能保留給：

- Peripheral
- External memory
- Reserved region
- Debug system
- System control

---

# 5. Address Space 是什麼？

Address Space 是 CPU 可使用的位址範圍，以及每段位址對應的資源。

例如某 MCU：

```text
0x00000000 ───────────────────────────
             Boot alias / Vector table

0x08000000 ───────────────────────────
             Internal Flash

0x20000000 ───────────────────────────
             Internal SRAM

0x40000000 ───────────────────────────
             Peripheral registers

0x60000000 ───────────────────────────
             External memory

0xE0000000 ───────────────────────────
             System control / Debug
```

這種圖稱為 Memory Map。

---

## 5.1 Memory Map 的重要性

Memory Map 告訴工程師：

- Firmware image 放哪裡。
- Vector table 放哪裡。
- SRAM 起點與大小。
- Peripheral register 位址。
- External Flash / DDR 映射。
- Secure / Non-secure 區域。
- Reserved region。

沒有 Memory Map，就無法正確寫：

- Linker Script
- Startup Code
- Driver
- Bootloader
- MPU / MMU configuration

---

# 6. CPU 如何讀取 Memory？

假設 C 程式：

```c
uint32_t x = *(uint32_t *)0x20000000U;
```

概念上 CPU 會執行：

```text
Address = 0x20000000
Operation = Read
Size = 32 bits
```

Load / Store Unit 產生 bus transaction：

```text
CPU
  ↓
Bus / Interconnect
  ↓
Address Decoder
  ↓
SRAM Controller
  ↓
Data returned to CPU Register
```

---

## 6.1 一次讀幾個 Byte？

這取決於 instruction。

例如：

- Byte load：1 byte
- Halfword load：2 bytes
- Word load：4 bytes
- Doubleword load：8 bytes

常見概念指令：

```asm
LDRB   ; load byte
LDRH   ; load halfword
LDR    ; load word
```

不同 ISA 命名不同，但概念一致。

---

# 7. Word 是什麼？

Word 並不是固定等於 4 bytes。

它通常表示 CPU 自然處理的資料寬度。

例如：

- 16-bit CPU：word 可能是 16 bits
- 32-bit CPU：word 常是 32 bits
- 64-bit CPU：word 定義可能依 ABI 而不同

所以技術文件中看到 `word`，應確認上下文。

更安全的 C 型別是：

```c
uint8_t
uint16_t
uint32_t
uint64_t
```

它們明確表示寬度。

---

# 8. 常見 Memory 類型

---

## 8.1 CPU Register

特性：

- 位於 CPU core。
- 最快。
- 數量少。
- 不屬於一般 RAM。
- CPU instruction 直接操作。

用途：

- 暫存運算值。
- 函式參數。
- 位址。
- 狀態。

---

## 8.2 SRAM

SRAM 是 Static Random-Access Memory。

特性：

- 不需要 refresh。
- 延遲低。
- 成本與面積較高。
- 容量通常比 DRAM 小。
- 斷電後資料消失。

常見用途：

- MCU internal RAM
- Cache
- Tightly Coupled Memory
- Small buffer
- Stack

---

## 8.3 DRAM

DRAM 是 Dynamic Random-Access Memory。

特性：

- 需要 refresh。
- 容量大。
- 單位成本較低。
- 延遲較 SRAM 高。
- 需要 memory controller。
- 常需要 training / calibration。
- 斷電後資料消失。

常見用途：

- Application processor main memory
- Linux / Android system memory
- Frame buffer
- Large data buffer

---

## 8.4 Flash

Flash 是 non-volatile memory。

特性：

- 斷電後保留資料。
- 讀取快於寫入。
- 寫入前常需 erase。
- Erase granularity 通常大於 write granularity。
- 有寫入／抹除壽命限制。

常見用途：

- Firmware
- Bootloader
- Configuration
- Calibration data
- Filesystem

---

## 8.5 ROM

ROM 通常不可由一般軟體修改。

常見用途：

- Boot ROM
- Immutable key hash
- Factory code
- Recovery stub

---

## 8.6 EEPROM

特性：

- 可 byte-level 或小粒度更新。
- Non-volatile。
- 容量通常小。
- 寫入速度慢。
- 有 endurance 限制。

常見用途：

- Device configuration
- Calibration data
- Serial number

---

## 8.7 OTP / eFuse

OTP：One-Time Programmable。

eFuse 常用來保存：

- Device identity
- Root key hash
- Security lifecycle
- Debug disable bit
- Anti-rollback counter
- Product configuration

特性：

- 寫入後不可回復。
- 容量小。
- 需要極度謹慎。

---

## 8.8 RRAM / MRAM / FRAM

這些是新型或特殊 non-volatile memory。

可能具有：

- 較快寫入。
- 較高 endurance。
- 較低功耗。
- Byte-addressability。

但實際特性依製程與產品而異。

---

# 9. Volatile Memory 與 Non-volatile Memory

## Volatile Memory

斷電後資料消失：

- Register
- SRAM
- DRAM

## Non-volatile Memory

斷電後保留：

- Flash
- ROM
- EEPROM
- OTP
- eFuse
- RRAM
- MRAM

---

# 10. Random Access 是什麼？

Random Access 表示可以用位址直接存取任意位置。

不是一定代表：

- 每個位置速度完全一樣。
- 不需要 Cache。
- 沒有 bank conflict。
- 沒有 page boundary。

例如 DRAM 雖然是 Random Access，但實際延遲受到：

- Row hit / miss
- Bank
- Refresh
- Controller scheduling

影響。

---

# 11. Byte Order：Little Endian 與 Big Endian

以下 byte 排列假設 `CHAR_BIT == 8`，且平台提供 `uint32_t`；因此 `sizeof(uint32_t) == 4`。這是常見 MCU / SoC 實作，不是所有 C implementation 的保證。

假設：

```c
uint32_t x = 0x12345678U;
```

它包含四個 Byte：

```text
0x12 0x34 0x56 0x78
```

---

## 11.1 Little Endian

最低有效 Byte 放在最低位址：

```text
Address        Content
0x1000         0x78
0x1001         0x56
0x1002         0x34
0x1003         0x12
```

---

## 11.2 Big Endian

最高有效 Byte 放在最低位址：

```text
Address        Content
0x1000         0x12
0x1001         0x34
0x1002         0x56
0x1003         0x78
```

---

## 11.3 Endian 不會改變數值本身

CPU Register 中邏輯值仍是：

```text
0x12345678
```

Endian 主要描述 Multi-byte Data 在 Memory 中的 byte order。

---

## 11.4 常見面試題

```c
uint32_t x = 0x12345678U;
unsigned char *p = (unsigned char *)&x;
printf("%02x\n", (unsigned int)*p);
```

C 保證可透過 character type 觀察 object representation；`uint8_t` 雖然在常見平台通常是 `unsigned char` 的 typedef，但 C 標準不要求所有 implementation 都如此。

Little Endian 可能印：

```text
78
```

Big Endian 可能印：

```text
12
```

---

# 12. Network Byte Order

網路協定通常使用 Big Endian，稱為 Network Byte Order。

常見轉換：

```c
htons()
htonl()
ntohs()
ntohl()
```

含義：

- host to network short
- host to network long
- network to host short
- network to host long

在 Embedded Networking、SPDM、MCTP、TLS、TCP/IP 中都很重要。

---

# 13. Alignment 是什麼？

假設 CPU 要讀取一個 32-bit 整數。

自然對齊常要求 address 為 4 的倍數：

```text
0x1000  aligned
0x1004  aligned
0x1008  aligned
```

以下可能 misaligned：

```text
0x1001
0x1002
0x1003
```

---

## 13.1 為什麼 Alignment 重要？

因為一次 memory access 常以 bus width 或 word boundary 進行。

Misaligned 可能需要：

- 兩次 bus access。
- 拼接資料。
- 額外 cycle。
- 觸發 exception。
- 由硬體自動處理。
- 由軟體 handler 模擬。

不同 CPU 行為不同。

---

## 13.2 Alignment 與型別

典型情況：

```text
char      alignment 1
uint16_t  alignment 2
uint32_t  alignment 4
uint64_t  alignment 8
```

但實際由 ABI 與 Compiler 決定。

---

# 14. Struct Padding

假設：

```c
struct A {
    char a;
    int b;
};
```

直覺大小：

```text
1 + 4 = 5 bytes
```

實際常是：

```text
8 bytes
```

可能排列：

```text
Offset 0: a
Offset 1: padding
Offset 2: padding
Offset 3: padding
Offset 4: b byte 0
Offset 5: b byte 1
Offset 6: b byte 2
Offset 7: b byte 3
```

---

## 14.1 為什麼 Compiler 加 Padding？

為了讓 `b` 對齊到適合的 address。

---

## 14.2 Struct Array 的尾端 Padding

假設：

```c
struct A arr[2];
```

每個元素必須確保下一個元素中的 member 仍正確 alignment。

因此 struct 尾端也可能有 padding。

---

## 14.3 Packed Struct 的風險

```c
struct __attribute__((packed)) Packet {
    uint8_t type;
    uint32_t length;
};
```

Packed 可移除 padding，但可能造成：

- Misaligned access
- Performance penalty
- Fault
- Compiler 生成多次 byte access

因此 Packed 適合描述 wire format 或 disk format，但存取時需謹慎。

---

# 15. Data Layout 與 C Type

假設：

```c
uint16_t a = 0x1234;
uint32_t b = 0xABCDEF01;
```

C 型別決定：

- Object size
- Alignment
- Arithmetic rule
- Conversion rule

Memory 則只保存 bytes。

Compiler 根據型別生成適當 instruction。

---

# 16. Signed 與 Unsigned 的 Memory 表示

對同樣 bit pattern：

```text
1111 1111
```

如果是：

```c
uint8_t
```

值為：

```text
255
```

如果是：

```c
int8_t
```

在 two's complement 系統通常解讀為：

```text
-1
```

Memory 沒有變，解讀方式變了。

---

# 17. 指令與資料是否在同一個 Memory？

取決於架構。

## Von Neumann 模型

Instruction 與 Data 共享 address space / bus。

## Harvard 模型

Instruction 與 Data 使用分離空間或 bus。

很多 MCU 是 modified Harvard：

- Flash 放 instruction。
- SRAM 放 data。
- CPU 有分離 instruction/data path。
- 但軟體可能仍看到統一 address space。

---

# 18. Memory Hierarchy

速度與容量通常呈現：

```text
最快、最小、最貴
Register
   ↓
L1 Cache
   ↓
L2 Cache
   ↓
L3 Cache
   ↓
SRAM / TCM
   ↓
DRAM
   ↓
Flash / Storage
最慢、最大、較便宜
```

---

## 18.1 為什麼不能全部用 Register？

因為：

- 面積大。
- 功耗高。
- 數量有限。
- 指令編碼無法表示無限 Register。

---

## 18.2 為什麼不能全部用 SRAM？

SRAM 面積與成本高。

大容量系統通常使用 DRAM。

---

## 18.3 為什麼不能直接從 Flash 執行所有東西？

有些 MCU 可以 Execute In Place（XIP），但可能受到：

- Flash latency
- wait state
- bandwidth
- erase/write blocking
- security policy

限制。

高效能 code 可能被搬到 SRAM / TCM 執行。

---

# 19. TCM 是什麼？

TCM 是 Tightly Coupled Memory。

特性：

- 接近 CPU。
- 通常不經 Cache。
- 延遲可預測。
- 容量小。

常用於：

- Hard real-time ISR
- Critical loop
- DSP data
- Safety code

---

# 20. Cache 基本原理

Cache 保存最近使用的 Memory block。

CPU 要讀位址：

```text
0x80001000
```

先查 Cache。

### Cache Hit

資料已在 Cache，快速返回。

### Cache Miss

需到下一層 Memory 取資料。

---

## 20.1 Cache Line

Cache 通常不是一次只取一個 byte，而是取一整個 Cache Line。

例如 32 bytes 或 64 bytes。

這利用 Spatial Locality：

> 使用某個位址時，很可能很快也會使用附近位址。

---

## 20.2 Temporal Locality

剛使用的資料，很可能再次使用。

例如 loop counter、stack variable。

---

# 21. Cache 帶來的 Embedded 問題

---

## 21.1 DMA 與 Cache Coherency

假設：

```text
CPU Cache 中有 buffer 舊值
DMA 把新資料寫入 RAM
CPU 再讀 buffer
```

CPU 可能仍讀到 Cache 中舊資料。

解法可能需要：

- Cache invalidate
- Cache clean
- Coherent DMA region
- Non-cacheable memory
- Hardware coherence

---

## 21.2 CPU 寫入但 DMA 看不到

CPU 只更新 Cache，尚未 write back RAM。

DMA 從 RAM 讀到舊資料。

可能需要：

```text
Clean cache
→ Memory barrier
→ Start DMA
```

---

## 21.3 False Sharing

多核心 CPU 中，不同 core 修改同一 cache line 上不同變數，也可能互相造成 cache invalidation。

---

# 22. Memory-Mapped I/O

Peripheral register 也可以映射進 address space。

例如：

```c
#define UART_STATUS \
    (*(volatile uint32_t *)0x40001000U)
```

執行：

```c
uint32_t status = UART_STATUS;
```

CPU 發出普通 Load。

但 address decoder 發現：

```text
0x40001000 屬於 UART
```

因此存取的是 UART register，不是 RAM。

---

## 22.1 Register 可能有副作用

讀取 peripheral register 可能：

- 清除 interrupt flag。
- Pop FIFO。
- Ack event。
- 觸發 state change。

寫入可能：

- Start DMA。
- Clear status。
- Reset peripheral。
- Lock configuration。

所以不能把 MMIO 當一般 RAM。

---

# 23. `volatile` 與 Memory

對 MMIO：

```c
volatile uint32_t *reg;
```

`volatile` 主要防止 Compiler：

- 刪除讀寫。
- 合併讀寫。
- 把讀取移出 loop。

但它不保證：

- CPU 不重排。
- Cache 自動同步。
- Multi-core 安全。
- Atomicity。
- Memory barrier。

---

# 24. Memory Barrier

Memory Barrier 用來約束 Memory operation 的可觀察順序。

常見類型概念：

- Data Memory Barrier
- Data Synchronization Barrier
- Instruction Synchronization Barrier

使用場景：

- MMIO programming sequence
- DMA
- Interrupt controller
- Page table update
- Multi-core synchronization
- Secure state transition

具體指令依 ISA 而異。

---

# 25. Stack、Heap、Global、Static 的位置

概念上的 Process / Firmware Memory Layout：

```text
High Address
+------------------+
| Stack            |
|        ↓         |
|                  |
|        ↑         |
| Heap             |
+------------------+
| .bss             |
+------------------+
| .data            |
+------------------+
| .rodata          |
+------------------+
| .text            |
+------------------+
Low Address
```

Bare-metal 系統實際排列由 Linker Script 決定，不一定符合上圖。

---

## 25.1 Stack

通常存放：

- Return address
- Saved register
- Local variable
- Function argument
- Temporary value

特性：

- 自動成長與回收。
- 容量固定或有限。
- Stack overflow 可能破壞其他區域。

---

## 25.2 Heap

動態配置區域。

例如：

```c
malloc()
free()
new
delete
```

Embedded 常見風險：

- Fragmentation
- Allocation failure
- Non-deterministic latency
- Memory leak
- Double free

某些 safety-critical 系統禁止 runtime dynamic allocation。

---

## 25.3 Global / Static

通常放：

- `.data`
- `.bss`
- `.rodata`

Lifetime 通常是整個程式執行期間。

---

# 26. Object Lifetime 與 Storage Duration

Memory 位置與語言生命週期相關。

例如：

```c
int global_x;

void foo(void)
{
    int local_y;
    static int local_z;
}
```

### `global_x`

Static storage duration。

### `local_y`

Automatic storage duration。

### `local_z`

Static storage duration，雖然 scope 在 function 內。

---

# 27. Memory Corruption 是什麼？

Memory Corruption 指程式寫入不應修改的位置。

常見原因：

- Array out-of-bounds
- Buffer overflow
- Wrong pointer
- Use-after-free
- Stack overflow
- Integer overflow 導致 size 計算錯誤
- Wrong DMA length
- Incorrect memcpy length
- Race condition

---

## 27.1 Array Out-of-Bounds

```c
int a[5];
a[5] = 10;
```

合法 index：

```text
0, 1, 2, 3, 4
```

`a[5]` 越界，屬於 Undefined Behavior。

---

## 27.2 Buffer Overflow

```c
char dst[8];
strcpy(dst, "0123456789");
```

寫入超過 8 bytes。

可能破壞：

- Return address
- Adjacent variable
- Function pointer
- Security metadata

---

## 27.3 Wrong `memcpy` Size

```c
uint32_t src[4];
uint32_t dst[4];

memcpy(dst, src, sizeof(dst));
```

這會複製整個 `dst` array，不依賴 `CHAR_BIT` 或 `sizeof(uint32_t)` 的常見實作值。

但：

```c
memcpy(dst, src, 4);
```

只 copy 4 bytes，不是 4 個 element。

`memcpy()` 的 size 單位是 Byte。

---

# 28. Use-after-free

```c
int *p = malloc(sizeof(int));
free(p);
*p = 10;
```

`free()` 後，該 memory 不再屬於程式。

再次使用是 Undefined Behavior。

---

# 29. Dangling Pointer

Pointer 指向已失效物件：

```c
int *foo(void)
{
    int x = 10;
    return &x;
}
```

`x` 在 function 返回後 lifetime 結束。

回傳的 address 成為 dangling pointer。

---

# 30. Stack Overflow

原因可能：

- Infinite recursion
- Large local array
- Deep call chain
- ISR nesting
- Small RTOS task stack

例如：

```c
void recurse(void)
{
    uint8_t buf[1024];
    recurse();
}
```

Embedded 中 Stack Overflow 可能直接覆寫：

- Task control block
- Heap
- Global variable
- Adjacent task stack
- Return address

---

# 31. Memory Protection

---

## 31.1 MPU

Memory Protection Unit。

常見於 MCU。

可以設定：

- Region address
- Read / Write permission
- Execute permission
- Privilege access
- Cache attributes

用途：

- 防止 task 互相破壞。
- 防止執行 data region。
- 保護 secure data。
- 偵測 stack overflow。

---

## 31.2 MMU

Memory Management Unit。

常見於 Application Processor。

功能：

- Virtual address translation
- Page permission
- Process isolation
- Demand paging
- Cache attribute
- Memory mapping

---

# 32. Virtual Memory

Virtual Address 不一定等於 Physical Address。

```text
Process Virtual Address
        ↓
Page Table / MMU
        ↓
Physical Address
```

優點：

- Process isolation
- Flexible mapping
- Shared library
- Memory protection
- Larger logical address space

Bare-metal MCU 通常沒有 Virtual Memory。

---

# 33. Secure / Non-secure Memory

支援 TrustZone 或類似安全架構的系統，Memory 可標示為：

- Secure
- Non-secure
- Non-secure callable
- Privileged
- Execute-never
- Read-only

Secure firmware 需正確配置：

- SAU / IDAU
- MPU / MMU
- Firewall
- Bus attribution
- DMA access control

---

# 34. Execute Never

Memory page / region 可標示為不可執行：

- NX
- XN
- PXN
- UXN

目的：

> 即使攻擊者把資料寫進 RAM，也不允許 CPU 把它當 instruction 執行。

這是防止 code injection 的重要機制。

---

# 35. Read-only 與 Write Protection

常見保護：

- Flash write protection
- Readout protection
- MPU read-only region
- Page table read-only
- eFuse lock
- Bootloader region lock

對 Secure Boot、Key Storage、Calibration Data 非常重要。

---

# 36. Memory Reliability

Memory 也會出錯。

可能原因：

- Alpha particle
- Electrical noise
- Voltage instability
- Aging
- Row hammer
- Radiation
- Timing violation
- Retention failure

---

## 36.1 Parity

加入 parity bit，用來偵測某些 bit error。

通常只能偵測，不能修正。

---

## 36.2 ECC

Error-Correcting Code。

常見能力：

- Single-bit correction
- Double-bit detection

稱為 SECDED。

應用：

- Server DRAM
- Automotive MCU SRAM
- Safety-critical system
- Flash

---

## 36.3 ECC Error Handling

工程上要決定：

- Correctable error 是否計數？
- 超過 threshold 是否換區？
- Uncorrectable error 是否 reset？
- 是否寫入 event log？
- 是否影響 safety state？

---

# 37. Flash Endurance 與 Wear

Flash 每個 erase block 有有限 P/E cycle。

例如某些產品可能是：

```text
10,000 cycles
100,000 cycles
```

實際值依產品而異。

如果 firmware 每秒寫一次同一區：

```text
每天 86400 次
```

很快就可能耗盡壽命。

---

## 37.1 Wear Leveling

把寫入分散到多個 block。

常見於：

- Filesystem
- SSD
- EEPROM emulation

---

## 37.2 Power-loss Safety

更新 Flash 時突然斷電，可能造成：

- 半寫入資料
- Header 與 payload 不一致
- Metadata corruption

常見設計：

- A/B copy
- Journal
- Version
- CRC
- Commit marker
- Atomic state transition

---

# 38. Retention Memory

某些 Memory 在特定 reset / sleep 下保留內容。

用途：

- Reset reason
- Crash log
- Fast resume
- Boot counter
- Watchdog context
- Security state

但要注意：

- Power-on reset 可能清除。
- Software reset 可能保留。
- Brown-out 行為可能不可靠。
- 必須搭配 magic、version、CRC。

---

# 39. Memory Test

Boot 時可能執行：

- March test
- Walking ones
- Walking zeros
- Address bus test
- Data bus test
- ECC test

目的：

- 檢查 stuck-at fault
- 檢查 coupling fault
- 檢查 address decode
- 檢查 data line

Safety system 常有更嚴格要求。

---

# 40. Case Study：Union 與 Endian

以下延續第 11 節的假設：`CHAR_BIT == 8`、平台提供 `uint32_t`，且採 Little Endian。

```c
union U {
    uint32_t value;
    uint8_t bytes[4];
};

union U u;
u.value = 0x12345678;
```

在 Little Endian：

```text
u.bytes[0] = 0x78
u.bytes[1] = 0x56
u.bytes[2] = 0x34
u.bytes[3] = 0x12
```

這種方法常用來教 Endian。

但實務中跨平台 serialization 應明確指定 byte order，而不是依賴 host representation。

---

# 41. Case Study：`strlen()` 為什麼可能越界？

```c
char buf[5] = {'H', 'e', 'l', 'l', 'o'};
strlen(buf);
```

`buf` 沒有 `'\0'`。

`strlen()` 會繼續向後讀，直到遇到 0。

可能讀出陣列邊界，形成 Undefined Behavior。

Memory 本身不知道哪裡是字串結尾。

C String 的結尾是由 `'\0'` 約定。

---

# 42. Case Study：`strncpy()` 不一定補 `'\0'`

```c
char dst[5];
strncpy(dst, "HelloWorld", sizeof(dst));
```

會 copy：

```text
H e l l o
```

因為來源長度大於等於 `n`，不會自動補 `'\0'`。

若接著：

```c
strlen(dst);
```

可能越界讀。

---

# 43. Case Study：Memory-Mapped GPIO

```c
#define GPIO_DIR  (*(volatile uint32_t *)0x50000000U)
#define GPIO_OUT  (*(volatile uint32_t *)0x50000004U)

void led_on(void)
{
    GPIO_DIR |= (1U << 3);
    GPIO_OUT |= (1U << 3);
}
```

這段程式做的不是修改普通變數。

兩個 `|=` 都是 volatile Read-Modify-Write：先讀取 register、在 CPU 中 OR mask，再把結果寫回。因此典型實作會對 bus 發出 read transaction 與 write transaction，而不是只有一次 Store。這只有在 register 可安全讀取並採一般 RW 語意時才成立；若存在 W1C、read side effect、write-only bit、硬體同步更新或專用 SET/CLEAR register，必須依 datasheet 使用安全的 access pattern。

---

# 44. Debug Memory 問題的工具

常見工具：

- Memory window
- Watchpoint
- MPU fault
- AddressSanitizer
- Valgrind
- Stack watermark
- Heap poisoning
- Guard region
- Core dump
- Map file
- Linker map
- Logic analyzer
- Bus trace
- ECC log

---

# 45. Map File

Linker Map 可以告訴你：

- 每個 symbol 地址。
- 每個 section 大小。
- 哪個 object file 佔多少。
- Stack / heap configuration。
- Memory region 是否 overflow。

例如：

```text
.text   0x08000000  0x12000
.data   0x20000000  0x01000
.bss    0x20001000  0x08000
```

---

# 46. Embedded Memory Budget

小型 MCU 常只有：

```text
Flash: 256 KB
SRAM : 64 KB
```

你需要計算：

- Code size
- Constant table
- Global buffer
- Stack
- Heap
- RTOS task stack
- DMA buffer
- Crypto workspace

例如 ECC / RSA / PQC 可能需要大量 temporary buffer。

---

# 47. Crypto 與 Memory

Security firmware 常有額外要求：

- Secret zeroization
- Constant-time access
- DMA isolation
- Cache leakage
- Stack spill
- Secure SRAM
- Key retention
- MPU protection

例如：

```c
memset(key, 0, sizeof(key));
```

Compiler 可能認為後續不再使用而刪除。

因此需要安全 zeroization API。

---

# 48. Memory 與 Side Channel

Memory access pattern 可能洩漏資訊。

例如：

- Secret-dependent table lookup
- Cache timing
- Branch-dependent access
- Page fault pattern

高安全實作會使用：

- Constant-time algorithm
- Cache-safe implementation
- Masking
- Dedicated crypto hardware

---

# 49. 常見誤解

## 誤解 1：Address 就是 RAM

錯。

Address 可能對應：

- Flash
- SRAM
- Peripheral
- Debug
- Reserved region

## 誤解 2：32-bit CPU 一定有 4 GB RAM

錯。

只是理論 address space。

## 誤解 3：Endian 會改變單一 Byte

錯。

Endian 只影響 multi-byte object 的 byte order。

## 誤解 4：Packed Struct 一定比較好

錯。

可能引發 misaligned access 與效能問題。

## 誤解 5：`volatile` 會關閉 Cache

錯。

它主要約束 Compiler，不等於 cache policy。

## 誤解 6：`memcpy(..., 4)` 是 copy 四個 element

錯。

是四個 Byte。

---

# 50. Embedded Best Practices

- 使用固定寬度型別，例如 `uint32_t`。
- 對 memory map 使用明確常數與文件。
- 不要手動假設 struct layout。
- 跨介面資料使用明確 serialization。
- DMA buffer 要考慮 alignment 與 Cache。
- 對 Flash 寫入設計 power-loss recovery。
- 保存 reset reason 與 crash context。
- 對 Stack 使用 watermark 或 guard。
- 對 Heap 設定 failure path。
- 對 secret data 做可靠 zeroization。
- Linker Map 納入 build artifact。
- 對 memory region 使用 MPU / MMU permission。
- 對 MMIO 使用正確的 `volatile` 與 barrier。
- 不要讓 pointer arithmetic 超出合法 object。

---

# 51. Interview Questions

## Q1：Memory 與 Address 的差異？

Memory 儲存資料；Address 是 CPU 用來定位該資料位置的識別值。

---

## Q2：32-bit CPU 是否一定有 4 GB RAM？

不一定。32-bit address 可表示 4 GiB address space，但實際 RAM 可能很小，其他區域可映射到 Flash、Peripheral 或保留。

---

## Q3：Little Endian 是什麼？

Multi-byte object 的 least significant byte 放在最低 address。

---

## Q4：為什麼 Struct 可能有 Padding？

為了讓 member 滿足 alignment 要求，改善效能或避免 misaligned access。

---

## Q5：SRAM 與 DRAM 差異？

SRAM 不需 refresh、速度快、容量小、成本高；DRAM 需 refresh、容量大、延遲較高、需 controller。

---

## Q6：為什麼 `.data` 在 RAM，但初始值在 Flash？

`.data` 變數執行時需要可修改，所以放 RAM；斷電後仍要保存初始值，因此 initial image 放 Flash，startup 時 copy。

---

## Q7：Cache 與 DMA 會有什麼問題？

DMA 直接存取 RAM，而 CPU 可能使用 Cache，若沒有 clean / invalidate 或 hardware coherence，雙方可能看到不同資料。

---

## Q8：Memory-Mapped I/O 是什麼？

Peripheral register 被映射到 CPU address space，CPU 用一般 Load / Store 指令存取硬體。

---

## Q9：`volatile` 是否能保證多核心同步？

不能。它不提供 atomicity、cache coherence 或完整 memory ordering。

---

## Q10：Flash 為什麼不能一直寫同一個位置？

Flash 有有限 erase / program endurance，且通常需先 erase，頻繁寫同區會造成 wear。

---

# 52. Exercises

## Easy

### E1

請畫出 `0x12345678` 在 Little Endian 的四個 byte 排列。

### E2

說明以下 address range 可能各代表什麼：

```text
0x08000000
0x20000000
0x40000000
```

### E3

請說明：

```c
uint32_t *p;
```

中 `p` 與 `*p` 分別代表什麼概念。

---

## Medium

### M1

分析：

```c
struct S {
    char a;
    uint32_t b;
    uint16_t c;
};
```

在一般 32-bit ABI 下可能的 layout 與 padding。

### M2

某 DMA 將 1024 bytes 寫入 buffer，但 CPU 讀到舊內容。請列出至少三個可能原因。

### M3

某 firmware 每 10 ms 將 counter 寫入 Flash。分析 lifetime 問題，並提出改進設計。

---

## Hard

### H1

設計一個 A/B configuration storage：

- 支援 power loss
- 支援 version
- 支援 CRC
- 支援 rollback

請描述 metadata 與更新流程。

### H2

某安全 MCU 有：

- 512 KB Flash
- 128 KB SRAM
- 32 KB Secure SRAM
- DMA
- MPU

請設計：

- Bootloader
- Application
- Key buffer
- DMA buffer
- Stack

的 memory region 與 permission。

### H3

分析以下安全風險：

```c
uint8_t table[256];
output = table[secret];
```

從 Cache side channel 角度解釋。

---

## Interview Challenge

### I1

面試官問：

> 「為什麼 `sizeof(struct)` 常常大於 member size 總和？」

請從 Alignment、Padding、Struct Array 三個層次回答。

### I2

面試官問：

> 「CPU 寫了 buffer，DMA 卻讀到舊值，你會怎麼查？」

請從 Cache、Barrier、Address Translation、DMA Ownership 回答。

---

# 53. Review Checklist

完成本章後，請確認你能回答：

- [ ] Memory 與 Address 是什麼？
- [ ] Byte-addressable 是什麼？
- [ ] Address Space 與 Memory Map 差在哪裡？
- [ ] SRAM、DRAM、Flash、ROM 各有何特性？
- [ ] Little Endian 與 Big Endian 如何排列？
- [ ] Alignment 與 Padding 為什麼存在？
- [ ] `.text`、`.data`、`.bss` 位於哪裡？
- [ ] Stack、Heap、Global、Static 有何不同？
- [ ] MMIO 如何運作？
- [ ] Cache 與 DMA 為什麼會不一致？
- [ ] MPU 與 MMU 分別做什麼？
- [ ] Flash endurance 與 power-loss safety 如何處理？
- [ ] Memory corruption 常見原因有哪些？
- [ ] Secret data 如何避免殘留與 side channel？

---

# 54. Summary

本章最重要的觀念是：

> **Memory 只保存 bit；Address 用來找到這些 bit；型別與程式決定這些 bit 的意義。**

整體模型：

```text
CPU Load / Store
      ↓
Address
      ↓
Bus / Address Decoder
      ↓
Flash / SRAM / DRAM / Peripheral
      ↓
Data
```

Embedded Engineer 必須同時理解：

```text
語言層：型別、物件、陣列、Struct
編譯器層：Section、Alignment、Optimization
CPU 層：Load / Store、Endian、Fault
系統層：Cache、DMA、MMU、MPU
硬體層：SRAM、DRAM、Flash、Bus
安全層：Permission、ECC、Zeroization、Side Channel
```

下一章將深入回答：

> **Register 到底是什麼？CPU 為什麼不能直接對所有資料都在 Memory 中運算？**

---

# Further Reading

建議後續閱讀主題：

- MCU memory map
- ELF section layout
- Linker script
- ARM memory system
- Cache architecture
- DMA coherency
- MPU and MMU
- Flash endurance
- ECC memory
- Secure memory architecture
