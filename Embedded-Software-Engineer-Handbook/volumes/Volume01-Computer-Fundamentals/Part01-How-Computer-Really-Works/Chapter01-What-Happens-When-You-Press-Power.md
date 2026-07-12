---
title: "Chapter 01 — 按下電源鍵後，系統到底發生了什麼？"
book: "Embedded Software Engineer Handbook"
volume: "Volume 01 — Computer Fundamentals for Embedded Engineers"
part: "Part 01 — How Computer Really Works"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 01 — 按下電源鍵後，系統到底發生了什麼？

> Embedded 工程師不應只知道 `main()` 裡發生什麼。更重要的是：**CPU 為什麼能夠走到 `main()`？**

---

## Learning Objectives

完成本章後，你應該能夠：

- 說明系統從上電到執行 `main()` 的完整高階流程。
- 分辨 Power、Clock、Reset、Boot ROM、Bootloader、Startup Code 的角色。
- 理解 CPU reset 後為什麼不會直接執行 C 程式。
- 理解 `.data`、`.bss`、stack 在進入 `main()` 前如何被初始化。
- 說明 MCU、Application SoC、PC 開機流程的共同點與差異。
- 系統化除錯「程式根本沒有進到 `main()`」的問題。
- 理解 Secure Boot、Measured Boot 與開機流程的關係。

## Prerequisites

閱讀本章不需要先理解 Pointer、Linker Script 或 Assembly。你只需要知道：CPU 會執行指令、RAM 可以放資料、Flash/ROM 可以放程式，以及 C 程式通常從 `main()` 開始寫。

---

# 1. 為什麼第一章不是 Hello World？

一般 C 語言教材從這裡開始：

```c
#include <stdio.h>

int main(void)
{
    printf("Hello, World!\n");
    return 0;
}
```

對應用程式開發而言這沒有問題；但對 Embedded Engineer 來說，真正重要的是：

1. 誰呼叫 `main()`？
2. CPU 一上電，第一條指令在哪裡？
3. RAM 尚未初始化時，程式怎麼執行？
4. Global variable 為什麼會自動有初始值？
5. Stack 是誰建立的？
6. 如果程式沒有進 `main()`，該從哪裡查？

Embedded 工程師的思考順序應該從硬體開始：

```text
Power
  ↓
Clock
  ↓
Reset
  ↓
CPU reset state
  ↓
Boot ROM / Reset Handler
  ↓
Memory initialization
  ↓
C/C++ runtime initialization
  ↓
main()
```

這條鏈中任何一段失敗，`main()` 都不會被執行。

---

# 2. 一張圖看懂完整開機流程

```text
[使用者按下電源鍵]
          │
          ▼
[PMIC / 電源電路建立各組電壓]
          │
          ▼
[Power Good 訊號成立]
          │
          ▼
[時鐘源開始穩定]
          │
          ▼
[Reset 被解除]
          │
          ▼
[CPU 進入架構定義的 Reset State]
          │
          ▼
[CPU 取得第一個執行位址]
          │
          ▼
[Boot ROM / Reset Handler 開始執行]
          │
          ▼
[選擇 Boot Source]
          │
          ▼
[初始化 SRAM / DRAM / Flash 介面]
          │
          ▼
[驗證並載入 Bootloader 或 Firmware]
          │
          ▼
[初始化 .data / .bss / stack]
          │
          ▼
[執行 SystemInit / constructors]
          │
          ▼
[呼叫 main()]
```

請先記住一個核心觀念：

> **CPU 不知道 C 語言，也不知道什麼是 `main()`。**

CPU 只知道從某個位址取指令、解碼、執行、讀寫 Register 與 Memory，然後跳到下一個位址。`main()` 是由 Toolchain、Startup Code 和 Runtime Convention 建立出來的高階入口。

---

# 3. Power：電源不是「有電就好」

## 3.1 一個 SoC 通常有很多組電源

實際系統不只一組電壓。常見 power domain 包括：

- CPU core voltage
- SRAM voltage
- I/O voltage
- Analog / PLL voltage
- DDR voltage
- Always-On domain
- Security island
- Peripheral domain

簡化示意：

```text
5V input
   │
   ├── 3.3V I/O
   ├── 1.8V peripheral
   ├── 1.2V core
   └── 0.8V CPU core
```

這些電源通常不能任意順序打開。若 power sequence 錯誤，可能出現：

- CPU 無法離開 reset。
- SRAM 內容不可靠。
- PLL 無法 lock。
- I/O 過壓或狀態不確定。
- 系統偶發性開機失敗。

## 3.2 PMIC

PMIC 是 Power Management Integrated Circuit，可能負責：

- 產生多組電壓。
- 控制 power sequence。
- 監控電壓是否穩定。
- 產生 Power Good。
- 支援 sleep、suspend、deep power down。

Embedded Software Engineer 不一定設計 PMIC，但必須知道：

> 軟體能執行，建立在硬體已經被正確供電的前提上。

## 3.3 Power Good

Power Good 是硬體告訴系統「電壓已達可接受範圍」。在 Power Good 成立前，Reset Controller 通常會繼續把 CPU 壓在 reset 狀態。

當板子完全沒有 UART log、JTAG 也連不上時，不應第一時間懷疑 C 程式。應先檢查：

```text
Power rail → Power Good → Clock → Reset → CPU execution
```

---

# 4. Clock：CPU 沒有時鐘就不會前進

同步式數位電路會在 clock edge 更新狀態。可簡化為：

```text
Clock edge 1：Fetch
Clock edge 2：Decode
Clock edge 3：Execute
Clock edge 4：Write-back
```

現代 CPU 有 Pipeline、Cache、Branch Prediction 等複雜機制，但核心概念不變：沒有穩定 Clock，CPU 無法可靠推進狀態。

## 4.1 為什麼開機初期常使用低速時鐘？

許多 MCU / SoC 上電後先使用 Internal RC oscillator，再初始化外部 crystal 和 PLL：

```text
Internal RC oscillator
        ↓
執行最早期程式
        ↓
設定外部 crystal / PLL
        ↓
等待 PLL lock
        ↓
切換到高速 system clock
```

如果 PLL 或 Flash wait state 設定錯誤，可能造成：

- CPU clock 停止。
- UART baud rate 錯誤。
- Peripheral clock 異常。
- 系統剛切換時鐘就 crash。

因此，程式在 `SystemClock_Config()` 後消失，不一定是 Pointer bug，也可能是 Clock tree 問題。

---

# 5. Reset：Reset 不等於 Power Cycle

Reset 的目的，是把數位電路送回一個架構或晶片定義的已知狀態。不同 reset 類型影響範圍不同。

常見類型：

- Power-on Reset
- External Reset
- Watchdog Reset
- Software Reset
- Brown-out Reset
- Security / Tamper Reset

某些 reset 不會清掉：

- Retention RAM
- Backup register
- Always-On domain
- 某些 peripheral state

所以 reset 與完全斷電重上電不是同一件事。

## 5.1 Reset Reason

很多晶片會保留 reset reason：

```c
uint32_t reason = RESET_CTRL->STATUS;

if ((reason & RESET_CAUSE_WATCHDOG) != 0U) {
    log("watchdog reset");
}
```

系統突然重啟時，先判斷是 power loss、watchdog、software reset、brown-out、external pin，還是 security event。沒有 reset reason，工程師只能猜。

---

# 6. CPU 離開 Reset 後，第一條指令在哪裡？

這取決於 CPU 架構與晶片設計。一般來說，CPU reset 後會取得：

- 初始 Program Counter。
- 初始 Stack Pointer，部分架構會從 vector table 取得。
- 初始 privilege mode。
- 初始 interrupt state。
- 初始 memory mapping。

然後開始執行：

- Boot ROM
- Reset Handler
- Platform firmware
- First-stage bootloader
- Secure monitor

CPU 本身不會主動尋找 `main()`。

---

# 7. Boot ROM：晶片裡最早執行的程式

Boot ROM 通常位於晶片內部的唯讀區域，可能是 Mask ROM、Internal ROM 或其他不可任意更新的區域。

它常見的工作包括：

1. 讀取 strap pin、fuse、OTP。
2. 判斷 boot source。
3. 初始化最基本的 clock 和 SRAM。
4. 從 SPI Flash、eMMC、UART、USB 等來源載入映像。
5. 解析 image header。
6. 驗證數位簽章。
7. 檢查 rollback version。
8. 建立 measurement。
9. 將下一階段載入 SRAM。
10. 跳轉到下一階段。

常見 Boot Source：

- Internal Flash
- External SPI NOR Flash
- eMMC / NAND / SD
- UART download mode
- USB recovery mode
- Network boot

Boot ROM 一旦有 bug 通常很難修，所以通常要求程式極小、路徑清楚、測試強度高，並可能預留 ROM patch 機制。

---

# 8. Reset Vector 與 Reset Handler

Reset Vector 是 CPU reset 後取得第一個執行位址的機制。它可能是固定地址、Vector Table Entry 或由 boot configuration 決定的映射。

## 8.1 ARM Cortex-M 典型例子

Cortex-M vector table 的前兩個 entry 通常是：

```text
Entry 0：Initial Main Stack Pointer
Entry 1：Reset_Handler address
```

```text
Flash base
+-----------------------------+
| Initial MSP value           |  <- vector[0]
+-----------------------------+
| Reset_Handler address       |  <- vector[1]
+-----------------------------+
| NMI_Handler address         |
+-----------------------------+
| HardFault_Handler address   |
+-----------------------------+
| ...                         |
+-----------------------------+
```

CPU reset 後：

1. 將 vector[0] 載入 MSP。
2. 將 vector[1] 載入 PC。
3. 開始執行 `Reset_Handler`。

這就是為什麼 Cortex-M 可以在 C runtime 尚未初始化前，先建立最基本的 stack。

---

# 9. 為什麼不能一開始就跑 main？

`main()` 假設很多事情已經成立：

```c
int global_a = 5;
int global_b;
static int state;
```

在進入 `main()` 前，C 語言語意要求：

```text
global_a == 5
global_b == 0
state    == 0
```

但剛上電時 RAM 內容可能是任意 bit pattern。CPU 不知道哪一段是 `.data`、哪一段是 `.bss`、哪裡是 stack，也不知道 global variable 的初始值放在哪裡。

因此需要 Startup Code。

---

# 10. Startup Code 做了什麼？

典型 Startup Code 可能：

1. 設定 stack pointer。
2. 關閉或配置中斷。
3. 初始化 clock。
4. 將 `.data` 從 Flash 複製到 RAM。
5. 將 `.bss` 清零。
6. 初始化 C library。
7. 執行 C++ global constructors。
8. 初始化 heap。
9. 呼叫 `main()`。

---

# 11. `.text`、`.rodata`、`.data`、`.bss`

## 11.1 `.text`

通常存放 Machine Instructions，也就是編譯後的程式碼。

## 11.2 `.rodata`

通常存放唯讀資料，例如：

```c
const char msg[] = "Hello";
```

## 11.3 `.data`

存放有非零初始值的 global / static variable：

```c
int counter = 5;
static int mode = 2;
```

執行時它們位於 RAM，但初始值需保存在 Flash，所以 Startup Code 要 copy。

## 11.4 `.bss`

存放未明確初始化，或初始化為 0 的 global / static variable：

```c
int error_count;
static int initialized = 0;
```

Binary 不必儲存大量 0，只需記錄範圍，Startup Code 再清零。

---

# 12. 記憶體初始化圖

程式：

```c
int g_count = 3;
int g_error;
```

Flash 中可能是：

```text
Flash
+-----------------------------+
| Vector Table                |
+-----------------------------+
| Reset_Handler               |
+-----------------------------+
| main() machine code         |
+-----------------------------+
| g_count initial value = 3   |  <- .data load image
+-----------------------------+
```

RAM 執行時：

```text
RAM
+-----------------------------+
| Stack                       |
+-----------------------------+
| Heap                        |
+-----------------------------+
| g_error = 0                 |  <- .bss
+-----------------------------+
| g_count = 3                 |  <- .data
+-----------------------------+
```

---

# 13. 典型 Reset Handler 範例

以下為簡化示意，不對應特定 vendor：

```c
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

extern int main(void);

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    /* Copy .data from Flash to RAM. */
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* Zero initialize .bss. */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0U;
    }

    SystemInit();
    __libc_init_array();

    (void)main();

    /* Bare-metal main normally should not return. */
    while (1) {
    }
}
```

---

# 14. Linker Script 的角色

Compiler 把每個 `.c` 檔案轉成 object file；真正決定 section 放在哪個 address 的是 Linker Script。

```ld
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
    .text :
    {
        KEEP(*(.isr_vector))
        *(.text*)
        *(.rodata*)
    } > FLASH

    .data :
    {
        _sdata = .;
        *(.data*)
        _edata = .;
    } > RAM AT > FLASH

    .bss :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        _ebss = .;
    } > RAM
}
```

關鍵語意：

```text
.data 執行時在 RAM
.data 初始值儲存在 Flash
```

因此 Reset Handler 才需要 copy。

---

# 15. main 是誰呼叫的？

Bare-metal MCU：

```text
Reset_Handler
    ↓
C runtime initialization
    ↓
main()
```

Linux user space：

```text
Kernel loader
    ↓
dynamic loader
    ↓
C runtime entry
    ↓
main()
```

所以 `main()` 不是 CPU 直接呼叫的，而是 runtime / startup environment 的高階入口。

---

# 16. MCU、Application SoC、PC 的差異

## 16.1 MCU

```text
Power → Reset → Vector Table → Reset_Handler → RAM init → main()
```

通常流程短、沒有 MMU、可直接從 internal Flash 執行。

## 16.2 Application SoC

```text
Power
→ Boot ROM
→ First-stage bootloader
→ DRAM initialization
→ Secure monitor
→ Second-stage bootloader
→ Kernel
→ User space
```

常包含 DDR training、多核心、TrustZone、多階段 bootloader 與 Secure Boot。

## 16.3 PC

```text
Power
→ Platform firmware
→ Memory initialization
→ Device enumeration
→ Boot manager
→ OS loader
→ Kernel
→ User space
```

平台 firmware 需處理 PCIe、USB、Storage 等大量硬體。

---

# 17. Bootloader 的角色

Bootloader 可能負責：

- Clock / Pinmux
- DDR training
- Flash controller
- Image loading
- Image authentication
- Rollback protection
- Recovery mode
- Firmware update
- Device tree / boot parameter
- Kernel handoff

常見多階段架構：

```text
Boot ROM
   ↓
FSBL
   ↓
Trusted Firmware / Secure Monitor
   ↓
Second-stage Bootloader
   ↓
Kernel
```

---

# 18. Secure Boot 與 Measured Boot

沒有 Secure Boot：

```text
Load image → Jump to image
```

有 Secure Boot：

```text
Load image
→ Parse header
→ Hash image
→ Verify signature
→ Check rollback version
→ Record measurement
→ Jump to image
```

## Secure Boot

回答：「這個 image 是否被允許執行？」重點是驗證與阻擋。

## Measured Boot

回答：「實際執行了什麼？」重點是記錄 hash，可能 extend 到 TPM PCR 或其他 measurement register。

## Chain of Trust

```text
Boot ROM verifies FSBL
FSBL verifies BL2
BL2 verifies OS image
OS verifies application
```

信任起點可能來自 Boot ROM、eFuse public-key hash、OTP、Hardware Root Key、Secure Element 或 PUF-derived key。

---

# 19. C++ 在 main 前還要做什麼？

```cpp
class Driver {
public:
    Driver() {
        /* constructor */
    }
};

Driver g_driver;
```

`g_driver` 是 global object，它的 constructor 必須在 `main()` 前執行。因此 Startup Code 可能呼叫：

```c
__libc_init_array();
```

若漏掉，global constructor 不會執行，程式可能在進入 `main()` 後才出現難以理解的錯誤。

---

# 20. 為什麼 Bare-metal main 通常不回傳？

Bare-metal 系統通常沒有 OS 接手 return value：

```c
int main(void)
{
    init_system();

    while (1) {
        run_tasks();
    }
}
```

如果 `main()` 返回，Startup Code 通常會進 infinite loop、呼叫 `exit()`、reset 或進 fault handler。

---

# 21. 四個視角理解開機

## CPU Perspective

CPU 只看到：

```text
PC = reset address
Fetch
Decode
Execute
Update PC
```

`.data`、`.bss`、`main()` 都是 Toolchain 與 Runtime 建立的抽象。

## Compiler Perspective

Compiler 將 C/C++ 轉成 instruction，產生 section、symbol、relocation，並遵守 ABI；但它通常不知道最終 address，最終位置由 Linker 決定。

## Language Perspective

C 語言要求 static storage duration 物件在程式開始前完成初始化。Bare-metal 常屬於 freestanding environment，不一定有完整 libc 或 OS。

## Embedded Engineering Perspective

工程師真正要確認：

- Power sequence
- Reset release
- Clock stable
- Vector table
- Stack pointer
- Flash mapping
- `.data` / `.bss`
- Watchdog
- Secure Boot
- Boot source
- DDR initialization

---

# 22. Case Study：程式沒有進 main

假設下載 firmware 後，LED 不亮、UART 沒 log。

錯誤做法：一直檢查 `main()` 裡的 LED code。

正確做法是由底往上查：

## Step 1：Power

- 每組 power rail 是否正確？
- Power Good 是否成立？
- 是否有 brown-out？

## Step 2：Reset

- Reset pin 是否仍為 low？
- Watchdog 是否重複 reset？
- Reset reason 是什麼？

## Step 3：Clock

- Crystal 是否振盪？
- PLL 是否 lock？
- CPU clock source 是否正確？

## Step 4：CPU execution

- JTAG / SWD 能否 halt？
- PC 停在哪裡？
- 是否停在 Boot ROM、HardFault、default handler？

## Step 5：Vector Table

- Initial SP 是否落在有效 RAM？
- Reset Handler 是否落在有效 Flash？
- Vector table base 是否正確？

## Step 6：Startup Code

- `.data` copy 是否越界？
- `.bss` clear 是否越界？
- SystemInit 是否卡住？
- Stack 是否有效？

## Step 7：Security

- Signature verification 是否失敗？
- Anti-rollback 是否拒絕 image？
- Debug 是否被 security policy 禁用？

---

# 23. 常見「進不了 main」原因

## 23.1 Stack Pointer 無效

若 initial SP 指向不存在的 RAM，CPU 在函式呼叫、push 或 exception 時可能立即 fault。

## 23.2 Reset Handler 地址錯誤

可能原因：

- Linker Script 放錯位置。
- Vector table 沒放在 boot address。
- Image offset 錯誤。
- Architecture state bit 錯誤。

## 23.3 `.data` / `.bss` 邊界錯誤

錯誤的 linker symbol 可能覆寫 stack、heap、vector table 或其他區域。

## 23.4 Clock 設定錯誤

程式在切換 PLL 或提高頻率時消失。

## 23.5 Watchdog 太早啟動

```text
Reset → startup → watchdog timeout → reset → startup → ...
```

看起來像系統完全沒有執行。

## 23.6 Secure Boot 拒絕 Image

常見原因：

- Signature invalid
- Wrong key
- Wrong hash algorithm
- Image length mismatch
- Version rollback
- Header corruption
- Certificate chain invalid

---

# 24. Early Debug Marker

在 UART 尚未可用時，可以使用 GPIO、LED、scratch register、memory magic value、trace pin 或 JTAG breakpoint。

```c
#define DEBUG_REG (*(volatile uint32_t *)0x40000000U)

void Reset_Handler(void)
{
    DEBUG_REG = 0x11111111U;

    init_data_bss();
    DEBUG_REG = 0x22222222U;

    SystemInit();
    DEBUG_REG = 0x33333333U;

    main();
}
```

如果最後看到 `0x22222222`，代表程式很可能卡在 `SystemInit()`。

---

# 25. 今日考題延伸：Global variable 為什麼預設為 0？

```c
int var;
```

如果 `var` 位於 global scope，它具有 static storage duration。C 語言要求它在程式開始前 zero-initialized。實作上：

```text
Language rule
+ Linker 將它放入 .bss
+ Startup Code 清零 .bss
```

所以 global `var` 的初始值是 0。

但以下 local variable 不會自動初始化：

```c
int main(void)
{
    int var;
}
```

它具有 indeterminate value，直接讀取可能造成未定義行為。

---

# 26. Common Mistakes

## Mistake 1：把 Reset 等同於 Power Cycle

某些 reset 不會清除 retention RAM、backup register、always-on domain。

## Mistake 2：認為 Flash 可以完全取代 RAM

Flash 適合存放程式與唯讀資料；可修改的 `.data` 通常要放 RAM。

## Mistake 3：認為 global 變數自動為 0 是 Compiler 單獨完成

實際是 Language Rule、Linker Section、Startup Initialization 共同完成。

## Mistake 4：沒有 UART log 就代表 CPU 沒有執行

也可能只是 UART clock、pinmux、baud rate 或 peripheral reset 有問題。

## Mistake 5：Secure Boot 只是一個 `if`

它還包含 root key、hash、signature、image format、rollback、certificate、error policy、debug policy 和 recovery path。

---

# 27. Best Practices

- 在 startup 關鍵節點加入 debug marker。
- 保留並記錄 reset reason。
- Startup Code 保持小而可審查。
- 對 clock switch 加入 timeout。
- 對 `.data`、`.bss` 邊界建立測試。
- Watchdog 在 boot 階段要有明確 ownership。
- Secure Boot error path 不應靜默失敗。
- Bring-up 初期保留安全低速 clock path。
- 對 boot source、image version、驗證結果留下可追蹤紀錄。

---

# 28. Interview Questions

## Q1：CPU 上電後會直接執行 main 嗎？

不會。CPU 先進入 reset state，取得初始執行位址，執行 Boot ROM 或 Reset Handler，完成記憶體與 runtime 初始化後，才由 Startup Code 呼叫 `main()`。

## Q2：`.data` 和 `.bss` 的差異？

- `.data`：有非零初始值的 global/static variable，初始值在 Flash，執行時複製到 RAM。
- `.bss`：未初始化或初始化為 0 的 global/static variable，Startup 時清零。

## Q3：誰初始化 Stack？

依架構而定。Cortex-M 的初始 MSP 可由 vector table 第一個 entry 載入；其他系統可能由 Boot ROM、Assembly Startup 或 Bootloader 設定。

## Q4：Boot ROM 和 Bootloader 的差異？

Boot ROM 通常晶片內建、最早執行、難以更新；Bootloader 通常放在 Flash、可更新、負責更完整的硬體初始化與載入下一階段。

## Q5：為什麼 `.bss` 不需要在 Flash 存一堆 0？

Binary 只需記錄 `.bss` 範圍，Startup Code 啟動時清零即可，能節省 image size。

## Q6：程式沒有進 main，你怎麼查？

```text
Power → Clock → Reset → PC/SP → Vector Table → Startup Code
→ Memory Initialization → Security Verification → main()
```

---

# 29. Exercises

## Easy

### E1

排列以下事件：

```text
main()
Reset released
Power Good
Boot ROM
.data initialization
```

### E2

以下物件通常分別放在哪個 section？

```c
int a = 5;
int b;
const char msg[] = "boot";
```

### E3

為什麼 Bare-metal firmware 的 `main()` 通常包含 infinite loop？

## Medium

### M1

若 `.data` copy 完全沒有執行：

```c
int mode = 3;
```

進入 `main()` 後，`mode` 可能發生什麼？

### M2

Initial Stack Pointer 指向不存在的 RAM，程式可能在哪些時機 fault？

### M3

設計三個 early debug marker，分別放在 Reset Handler entry、`.bss` 清零後、`main()` 前，並說明如何定位問題。

## Hard

### H1

某系統流程：

```text
Boot ROM → FSBL → Secure Monitor → Bootloader → Kernel
```

請設計 Secure Boot chain，說明每一層驗證誰、root key 放哪裡、rollback protection 如何加入。

### H2

某 MCU 有 256 KB Flash 和 64 KB RAM。請說明 `.text`、`.rodata`、`.data`、`.bss`、stack、heap 應放在哪裡，以及理由。

## Interview Challenge

### I1

「程式沒有進 `main()`，你只有 JTAG、沒有 UART，你怎麼查？」請用條理化流程回答。

### I2

「Global variable 為什麼是 0？」請從 C 語言、Linker、Startup Code 三個角度回答。

---

# 30. Review Checklist

- [ ] CPU reset 後第一段程式從哪裡開始？
- [ ] Boot ROM 做什麼？
- [ ] Bootloader 做什麼？
- [ ] `.data` 為什麼要 copy？
- [ ] `.bss` 為什麼要清零？
- [ ] Stack 是何時建立的？
- [ ] `main()` 是誰呼叫的？
- [ ] Secure Boot 在流程中放在哪裡？
- [ ] 程式沒進 `main()` 時，如何系統化除錯？
- [ ] MCU、SoC、PC 的 boot flow 有何差異？

---

# 31. Summary

本章的核心只有一句：

> **Embedded 程式不是從 `main()` 開始，而是從 Power、Clock、Reset 與 CPU 的第一條指令開始。**

完整流程：

```text
Power
→ Clock
→ Reset
→ CPU reset state
→ Boot ROM / Reset Handler
→ Memory initialization
→ C/C++ runtime
→ main()
```

成熟的 Embedded Engineer 必須能從多個層次切入問題：

- Hardware
- CPU
- Compiler
- Linker
- Runtime
- Firmware
- Security

下一章將回答：

> **CPU 到底是什麼？它如何一條一條執行我們寫下的程式？**

---

# Further Reading

建議後續主題：

- CPU reset architecture
- ARM Cortex-M vector table
- Linker script basics
- C runtime startup
- ELF sections
- Bootloader architecture
- Secure Boot chain of trust
- Reset and clock control