---
title: "Chapter 01 — Variable、Object、Type 與 Value：C 語言如何描述記憶體中的資料？"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 01 — Variable、Object、Type 與 Value：C 語言如何描述記憶體中的資料？

> C 語言中的變數，不只是「有名字的盒子」。  
> 更精確地說，它是一個由型別、儲存位置、生命週期與存取規則共同定義的 object。

---

## Learning Objectives

完成本章後，你應該能夠：

- 分辨 variable、object、identifier、value、type 的差異。
- 理解 declaration 與 definition 的差異。
- 理解 automatic、static、allocated、thread storage duration 的基本概念。
- 理解 scope、linkage、lifetime 與 storage duration 不是同一件事。
- 正確選擇 `char`、整數型別、固定寬度型別、`size_t` 與 `bool`。
- 理解 signed、unsigned、integer promotion 與 usual arithmetic conversions 的基本風險。
- 理解 object representation、value representation、padding bit 與 trap representation 的概念。
- 理解 initialization、assignment 與 uninitialized object 的差異。
- 解釋 global variable 為何預設為 0，而 local automatic variable 不會。
- 理解 `const` object 與 compile-time constant 並非完全相同。
- 從 Compiler、CPU、Memory 與 Embedded 實務四個層次分析一個 C 變數。
- 避免 Embedded C 常見的型別與整數轉換錯誤。
- 回答常見的 C 語言筆試與面試題。

---

## Prerequisites

建議先閱讀 Volume 01：

- CPU 如何執行 Load、Store 與 ALU operation。
- Memory、Address、Alignment 與 Endianness。
- Register、Stack、`.data` 與 `.bss`。

本章開始正式進入 C 語言層。

---

# 1. 為什麼不能只把 Variable 理解成「盒子」？

初學教材常說：

> Variable 是一個有名字、可以存放資料的盒子。

這個說法適合入門，但不足以處理 Embedded C。

考慮以下程式：

```c
volatile const uint32_t * const status =
    (volatile const uint32_t *)0x40001000U;
```

這一行至少同時包含：

- 一個 identifier：`status`
- 一個 pointer object
- pointer 自身不可被重新指定
- pointer 指向的 object 不可透過此 pointer 寫入
- 指向位置具有 volatile access semantics
- address 對應 peripheral register，而不是一般 RAM
- object 的型別會影響 Compiler 生成的 Load 寬度
- `0x40001000U` 的意義來自平台 memory map

所以成熟的理解應該是：

> **C object 是程式執行期間的一塊儲存區域；type 決定如何解讀與操作其中的 bit；identifier 只是程式碼用來引用該 entity 的名字。**

---

# 2. 五個最容易混淆的詞

## 2.1 Object

在 C 語言中，object 可以概念性理解為：

> 一塊用來表示 value 的資料儲存區域。

例如：

```c
int counter;
```

`counter` 對應一個 `int` object。

其他 object 例子：

```c
char buffer[128];
struct Device device;
static uint32_t state;
```

Array、Struct、Union 也都是 object。

Function 不是 object。

## 2.2 Variable

Variable 通常指可透過 identifier 存取的 object。

例如：

```c
int count = 3;
```

- `count` 是 variable name。
- 它命名一個 `int` object。
- 該 object 目前的 value 是 3。

但並非所有 object 都一定有程式碼可見的名稱。

例如動態配置：

```c
int *p = malloc(sizeof(*p));
```

`malloc()` 配置的 `int` object 本身沒有 C identifier。

我們透過 `p` 中的 address 存取它。

## 2.3 Identifier

Identifier 是程式碼中的名稱。

例如：

```c
int error_count;
```

`error_count` 是 identifier。

Identifier 可以命名：

- Object
- Function
- Type alias
- Label
- Macro
- Struct tag
- Enum constant

所以 identifier 不等於 variable。

## 2.4 Type

Type 定義程式如何解讀 object，以及哪些操作合法。

例如同一組 bits：

```text
1111 1111
```

可能被解讀為：

```c
uint8_t  → 255
int8_t   → 通常為 -1
char     → implementation-defined signedness
```

Type 影響：

- Object size
- Alignment
- Value range
- Arithmetic semantics
- Conversion
- Pointer arithmetic
- Function calling convention
- Compiler optimization assumptions

## 2.5 Value

Value 是 object 在某個時刻所代表的抽象值。

例如：

```c
uint32_t status = 5U;
```

- object：`status`
- type：`uint32_t`
- value：5
- object representation：該平台記憶體中的 bit pattern
- identifier：`status`

---

# 3. Declaration 與 Definition

## 3.1 Declaration

Declaration 告訴 Compiler：

> 某個 entity 的名稱與型別是什麼。

例如：

```c
extern int system_state;
```

這是一個 declaration。

它告訴目前 translation unit：

```text
存在一個名為 system_state 的 int object
```

但通常不在此配置儲存空間。

## 3.2 Definition

Definition 建立 entity，對 object 而言通常也配置儲存空間。

例如：

```c
int system_state;
```

在 file scope、沒有 initializer，且沒有 `extern` storage-class specifier 時，這是 tentative definition。若同一 translation unit 到結尾都沒有另一個 external definition，C 會把它視為一個以 0 初始化的 definition。

## 3.3 Function Declaration 與 Definition

Declaration：

```c
int add(int a, int b);
```

Definition：

```c
int add(int a, int b)
{
    return a + b;
}
```

## 3.4 為什麼 Header 不應隨意放 Global Definition？

錯誤範例：

```c
/* device.h */
int g_status;
```

多個 `.c` include 後，可能產生 multiple definition 問題。

建議：

```c
/* device.h */
extern int g_status;
```

```c
/* device.c */
int g_status;
```

原則：

> Header 宣告介面；某一個 source file 提供唯一 definition。

---

# 4. Initialization 與 Assignment 不一樣

## 4.1 Initialization

Object 被建立時給初始值：

```c
int count = 5;
```

## 4.2 Assignment

Object 已存在後修改 value：

```c
count = 7;
```

## 4.3 為什麼差異重要？

某些 type 可以 initialization，但不能再 assignment：

```c
const int limit = 10;
```

之後不能寫：

```c
limit = 20;
```

## 4.4 Struct Initialization 與 Assignment

```c
struct Point {
    int x;
    int y;
};

struct Point p = {1, 2};

p = (struct Point){3, 4};
```

C 支援同型別 Struct assignment。

---

# 5. Uninitialized 不等於 0

```c
int global_value;

int main(void)
{
    int local_value;
}
```

## 5.1 Global Object

`global_value` 具有 static storage duration。

若未明確初始化，會進行 zero-initialization：

```text
global_value == 0
```

實作上常放在 `.bss`，由 startup code 清零。

## 5.2 Local Automatic Object

`local_value` 未初始化，其 value 是 indeterminate。

錯誤：

```c
int local_value;
printf("%d\n", local_value);
```

不要把 Stack 中剛好是 0 當成語言保證。

## 5.3 正確習慣

```c
int local_value = 0;
```

或在所有控制路徑中確保 assignment 先於 read。

---

# 6. Storage Duration

Storage Duration 回答：

> Object 的儲存空間存在多久？

## 6.1 Automatic Storage Duration

```c
void foo(void)
{
    int x = 0;
}
```

`x` 的 storage 通常在進入 block 時建立，離開時結束。

實作上可能：

- 放 Stack
- 放 Register
- 被 Compiler 消除

「Automatic」是語言生命週期概念，不等於一定在 Stack。

## 6.2 Static Storage Duration

```c
int global_state;

void foo(void)
{
    static int call_count;
}
```

兩者在整個程式執行期間都存在。

差異主要在 scope 與 linkage。

## 6.3 Allocated Storage Duration

```c
int *p = malloc(sizeof(*p));
```

直到：

```c
free(p);
```

為止。

Embedded 風險：

- Memory leak
- Fragmentation
- Use-after-free
- Allocation failure
- Non-deterministic timing

## 6.4 Thread Storage Duration

C11 提供 thread-local storage 概念。

每個 thread 有各自 instance。

在 Bare-metal 或特定 RTOS toolchain 中，支援程度需確認。

---

# 7. Scope

Scope 回答：

> Identifier 在程式碼哪個範圍可見？

## 7.1 Block Scope

```c
void foo(void)
{
    int x = 0;

    if (x == 0) {
        int y = 1;
    }

    /* y 在這裡不可見 */
}
```

## 7.2 File Scope

```c
static int state;
```

在 function 外宣告，具有 file scope。

## 7.3 Function Scope

主要用於 label：

```c
void foo(void)
{
    goto error;

error:
    return;
}
```

## 7.4 Function Prototype Scope

```c
int add(int a, int b);
```

參數名稱只在 prototype 中有意義。

---

# 8. Lifetime

Lifetime 回答：

> Object 在哪一段執行期間存在？

初學階段可先使用：

```text
Automatic object：進入 block 後存在，離開後失效
Static object：整個程式期間存在
Allocated object：malloc 後存在，free 後失效
```

---

# 9. Linkage

Linkage 回答：

> 不同 scope 或 translation unit 中相同名稱，是否指向同一個 entity？

## 9.1 External Linkage

```c
int system_state;
```

在 file scope 的一般 object definition 通常具有 external linkage。

## 9.2 Internal Linkage

```c
static int system_state;
```

File-scope `static` 讓名稱只在目前 translation unit 可連結。

## 9.3 No Linkage

```c
void foo(void)
{
    int x;
}
```

`x` 無 linkage。

---

# 10. Scope、Lifetime、Storage Duration、Linkage 對照

```c
static int file_state;

void foo(void)
{
    static int call_count;
    int temp;
}
```

| Object | Scope | Storage Duration | Linkage |
|---|---|---|---|
| `file_state` | File scope | Static | Internal |
| `call_count` | Block scope | Static | No linkage |
| `temp` | Block scope | Automatic | No linkage |

不要把 `static` 只背成「值會保留」。

- File scope：Internal linkage。
- Block scope：Static storage duration。

---

# 11. Fundamental Types 概覽

C 的基本型別包含：

- Character types
- Signed / unsigned integer types
- Floating types
- `_Bool`
- `void`

---

# 12. `char` 是特殊型別

C 定義：

```text
sizeof(char) == 1
```

實務 Embedded 幾乎常見：

```text
CHAR_BIT == 8
```

可由 `<limits.h>` 查看 `CHAR_BIT`。

## 12.1 `char`、`signed char`、`unsigned char`

它們是三個不同型別。

Plain `char` 的 signedness 由 implementation 決定。

不要寫：

```c
char byte = 0xFF;
if (byte == 255) {
    ...
}
```

若需要 raw byte，使用：

```c
uint8_t
```

或 `unsigned char`。

---

# 13. Integer Types

標準整數型別：

```text
signed char
short
int
long
long long
```

以及對應 unsigned 版本。

標準不保證：

```text
int 一定 32 bits
long 一定 64 bits
```

## 13.1 常見 Data Model

### ILP32

```text
int     32
long    32
pointer 32
```

### LP64

```text
int     32
long    64
pointer 64
```

### LLP64

```text
int       32
long      32
long long 64
pointer   64
```

---

# 14. Fixed-width Integer Types

```c
#include <stdint.h>
```

常用：

```c
int8_t
uint8_t
int16_t
uint16_t
int32_t
uint32_t
int64_t
uint64_t
```

## 14.1 Exact-width Type 並非所有平台必須提供

例如 `uint32_t` 只有在平台存在恰好 32-bit 且無 padding 的 unsigned integer type 時才提供。

主流 Embedded 平台通常存在。

## 14.2 Least 與 Fast Types

```c
uint_least16_t
uint_fast16_t
```

- `least`：至少能表示 16 bits，並盡量小。
- `fast`：至少能表示 16 bits，並選擇較快型別。

---

# 15. `size_t`

`size_t` 用來表示 object size。

例如：

```c
sizeof(object)
strlen(string)
malloc(size)
```

正確格式：

```c
printf("%zu\n", sizeof(object));
```

不要假設：

```c
size_t == unsigned int
```

---

# 16. `ptrdiff_t`

兩個 pointer 相減的結果型別：

```c
ptrdiff_t distance = end - begin;
```

它是 signed integer type。

這個 subtraction 只有在 `begin` 與 `end` 都指向同一個 array object 的 element，或指向該 array 的 one-past position 時才有定義；結果也必須能由 `ptrdiff_t` 表示。否則行為未定義。

---

# 17. `_Bool` 與 `bool`

搭配：

```c
#include <stdbool.h>
```

可使用：

```c
bool
true
false
```

C 的條件判斷：

```text
0     → false
非 0  → true
```

所以：

```c
if (-1)
```

條件為真。

不要自行定義：

```c
#define false -1
```

---

# 18. Signed 與 Unsigned

## 18.1 Unsigned Arithmetic

Unsigned integer arithmetic 依模數運算。

8-bit 概念：

```text
255 + 1 → 0
```

## 18.2 Signed Overflow

```c
int x = INT_MAX;
x++;
```

Signed overflow 是 Undefined Behavior。

不要假設一定 wrap 成負數。

---

# 19. Signed / Unsigned 混用風險

```c
int length = -1;
size_t capacity = 16U;

if (length < capacity) {
    ...
}
```

比較前，`length` 可能被轉成 unsigned。

`-1` 可能變成極大值。

較好的處理方式：

```c
if (length < 0) {
    handle_error();
} else if ((size_t)length < capacity) {
    ...
}
```

---

# 20. Integer Promotion

```c
uint8_t a = 200U;
uint8_t b = 100U;

uint8_t c = a + b;
```

若 implementation 提供 `uint8_t`，它的值域是 0 到 255，而標準要求 `int` 至少能表示這個範圍。因此 `a`、`b` 會先 promotion 成 `int`。

```text
200 + 100 = 300
```

再轉回 8-bit：

```text
300 mod 256 = 44
```

---

# 21. Usual Arithmetic Conversions

```c
int32_t  a = -1;
uint32_t b = 1U;

if (a < b) {
    ...
}
```

依 usual arithmetic conversions，`a` 會轉成所選定的 unsigned common type；在一般讓 `int32_t` / `uint32_t` 對應同一 rank 的實作中，該型別就是 `uint32_t`。負的 `a` 因此成為該 unsigned type 的最大值。

所以此條件為 false。

---

# 22. Integer Literal 的型別

```c
10
10U
10L
10UL
10LL
10ULL
```

Suffix 會影響型別。

## 22.1 Bit Mask 為何常加 `U`？

```c
1U << n
```

避免 signed `int` 的 sign bit 與 overflow 語意風險。

但仍需保證 shift count 小於型別寬度。

---

# 23. Enumeration

```c
enum State {
    STATE_IDLE,
    STATE_BUSY,
    STATE_ERROR
};
```

Enum 提供命名整數常數。

優點：

- 可讀性
- Debugger 顯示名稱
- 狀態機清楚

不要假設 Enum Size。

若 Protocol 要求固定寬度，應明確序列化。

---

# 24. `typedef`

```c
typedef uint32_t device_id_t;
```

`typedef` 建立型別別名，不是新型別。

好的用途是表達 domain meaning：

```c
typedef uint16_t command_code_t;
```

但不要過度隱藏 pointer，否則 `const` 與 ownership 會更難讀。

---

# 25. Qualified Types 初步

## 25.1 `const`

```c
const uint32_t limit = 10U;
```

表示不能透過此 lvalue 修改 object。

但在 C 中 `const` 不一定等於 compile-time constant expression。

## 25.2 `volatile`

```c
volatile uint32_t status;
```

告訴 Compiler，對此 object 的存取具有外部可觀察性。

但不提供：

- Atomicity
- Thread synchronization
- Cache coherence
- Memory barrier

## 25.3 `restrict`

```c
void copy(size_t n,
          int * restrict dst,
          const int * restrict src);
```

`restrict` 是 aliasing promise。

若承諾被破壞，可能 Undefined Behavior。

---

# 26. Object Representation

```c
uint32_t x = 0x12345678U;
```

Little Endian memory 可能是：

```text
78 56 34 12
```

這是 object representation。

## 26.1 Value Representation

真正參與表示 value 的 bits。

## 26.2 Padding Bits

某些型別可能有 padding bits。

## 26.3 Trap Representation

某些 bit pattern 可能不是合法 value representation。

---

# 27. Effective Type 與 Aliasing 初步

錯誤的 type punning：

```c
float f = 1.0f;
uint32_t bits = *(uint32_t *)&f;
```

可能違反 strict aliasing。

更安全：

```c
uint32_t bits;
_Static_assert(sizeof(bits) == sizeof(f),
               "float and uint32_t must have equal size");
memcpy(&bits, &f, sizeof(bits));
```

`memcpy()` 可安全複製 object representation，但只有在兩個 object 大小相同時，`bits` 才包含 `f` 的完整 representation；若要把結果解讀成 IEEE-754 binary32 bit pattern，還必須另行確認平台的 `float` representation。

`unsigned char *` 可用來觀察 object representation。

---

# 28. Lvalue 與 Modifiable Lvalue 初步

```c
int x = 5;
```

`x` 是 modifiable lvalue，可寫：

```c
x = 6;
```

```c
const int y = 5;
```

`y` 是 lvalue，但不是 modifiable lvalue。

---

# 29. `sizeof`

`sizeof` 回傳 `size_t`。

```c
sizeof(char) == 1
```

## 29.1 `sizeof` 通常不求值 Operand

```c
int x = 5;
size_t n = sizeof(x++);
```

一般情況下 `x++` 不會執行。

VLA 相關情境可能例外。

## 29.2 Array 與 Pointer

```c
char str[20];
char *p = str;
```

```c
sizeof(str)  /* 20 */
sizeof(p)    /* pointer size */
```

---

# 30. `_Alignof` / `alignof`

C11 提供 `_Alignof`。

```c
_Alignof(uint32_t)
```

可查型別 alignment requirement。

---

# 31. Compound Literal

```c
struct Point {
    int x;
    int y;
};

struct Point p;
p = (struct Point){ .x = 1, .y = 2 };
```

`(struct Point){...}` 是 compound literal。

---

# 32. Designated Initializer

```c
struct Config {
    uint32_t baudrate;
    bool parity;
    uint8_t stop_bits;
};

struct Config config = {
    .baudrate = 115200U,
    .parity = false,
    .stop_bits = 1U
};
```

優點：

- 可讀性
- 不依賴 member 順序
- 新增欄位時較安全

---

# 33. Aggregate Zero Initialization

```c
struct Config config = {0};
```

未指定 member 會依規則零初始化。

這與 `memset()` 的語言意義不完全相同。

---

# 34. `memset()` 不等於所有型別的初始化

```c
memset(&object, 0, sizeof(object));
```

它只把所有 bytes 設為 0。

對一般整數與常見平台常符合直覺，但不應無條件視為所有型別的語意零值。

對 C++ non-trivial object 更不能隨意使用。

---

# 35. Variable 到 CPU 的完整映射

```c
uint32_t counter = 5U;

void increment(void)
{
    counter++;
}
```

## Language Layer

- `counter` 是 `uint32_t` object。
- 具有 static storage duration。
- 初始值為 5。

## Linker Layer

- 通常放 `.data`。
- 初始值 image 存在 Flash。
- Startup 時 copy 到 RAM。

## Compiler Layer

概念 instruction：

```asm
LDR r0, [counter_address]
ADD r0, r0, #1
STR r0, [counter_address]
```

## CPU Layer

```text
Load
→ ALU Add
→ Store
```

## Concurrency Layer

如果 ISR 也修改 `counter`，可能 race。

`volatile` 不會自動提供 atomicity。

---

# 36. MMIO Variable 的完整映射

```c
#define STATUS_REG \
    (*(volatile const uint32_t *)0x40001000U)
```

## Language Layer

- `volatile`：讀取不可被任意刪除。
- `const`：不可透過此 lvalue 寫入。
- `uint32_t`：若 implementation 提供此型別，它具有恰好 32 個 value bits，可表達 register 的邏輯寬度；這本身不保證單一 CPU instruction 或單一 bus transaction。

## Compiler Layer

在目標 ABI、compiler 與 MMIO contract 支援相符 access width 時，通常生成對應的 volatile load。C 標準本身不保證該 access 不被拆成多個 instruction 或 transaction，必須用 toolchain 文件與 disassembly 確認。

## CPU Layer

在本例假設的平台實作下，CPU 依 compiler 生成的指令對位址 `0x40001000` 發出 bus read。

## Hardware Layer

Address decoder 選中 peripheral status register。

---

# 37. 常見錯誤：型別太小

```c
uint8_t length = 300U;
```

若 `uint8_t` 為 8 bits：

```text
length = 44
```

---

# 38. 常見錯誤：Signed / Unsigned 比較

```c
int result = -1;
size_t expected = 4U;

if (result < expected) {
    ...
}
```

`result` 可能轉成 unsigned，條件結果不如直覺。

---

# 39. 常見錯誤：使用 `int` 表示 Size

```c
int length = strlen(text);
```

較正確：

```c
size_t length = strlen(text);
```

---

# 40. 常見錯誤：把 `char` 當固定 Signed 8-bit

```c
char value = 0xFF;

if (value < 0) {
    ...
}
```

結果依 implementation。

需要 signed 8-bit：

```c
int8_t value;
```

需要 raw byte：

```c
uint8_t value;
```

---

# 41. 常見錯誤：Enum 當 Wire Format

```c
enum Command {
    CMD_READ = 1,
    CMD_WRITE = 2
};

memcpy(packet, &command, sizeof(command));
```

`sizeof(enum Command)` 不保證固定。

Protocol 應明確序列化成固定寬度欄位。

---

# 42. 常見錯誤：依賴 Signed Overflow

```c
int timeout = INT_MAX;
timeout++;
```

不是安全 wraparound counter。

若需要 modulo 行為，選擇 unsigned type，並正確設計 wrap comparison。

---

# 43. Embedded Type Selection Guide

| 使用情境 | 建議型別 |
|---|---|
| Register bit field | `uint32_t` 等固定寬度 unsigned |
| Buffer length | `size_t` |
| Pointer difference | `ptrdiff_t` |
| Error code | 明確 signed type 或 domain type |
| Byte buffer | `uint8_t` 或 `unsigned char` |
| Boolean state | `bool` |
| Protocol field | 固定寬度整數 + 明確 endian |
| Timestamp counter | `uint32_t` / `uint64_t` |
| Hardware / MMIO address | 僅在平台明確定義轉換規則時使用 `uintptr_t`，否則使用平台 address type |
| Signed sensor value | `int16_t` / `int32_t` |

---

# 44. `uintptr_t` 與 `intptr_t`

若平台提供，可用來保存能轉回 pointer 的 integer representation。

```c
uintptr_t address = (uintptr_t)ptr;
```

C 保證的核心用途是讓有效 object pointer 經由 `void *` 轉成 `uintptr_t`，再轉回 `void *` 時能與原值比較相等；之後可再轉回原 object pointer type。這不代表該整數必然是 physical address、bus address 或 DMA address；這些意義必須由 memory map、IOMMU / DMA API 與平台 ABI 額外定義。

常用於：

- Alignment calculation（需符合平台 pointer representation）
- MMIO address（需有平台明確 contract）
- Debug printing
- DMA descriptor 中的 address 欄位（僅限平台明確定義 CPU pointer 與 DMA address 的轉換時）

---

# 45. Error Code 設計

```c
typedef enum {
    STATUS_OK = 0,
    STATUS_INVALID_ARG = -1,
    STATUS_TIMEOUT = -2,
    STATUS_IO_ERROR = -3
} status_t;
```

需考慮：

- Enum representation
- ABI / Protocol 邊界
- 是否需要固定寬度
- Return convention

---

# 46. API 中的 Type 是 Contract

```c
void read_data(uint8_t *buffer, size_t length);
```

這個 API 表達：

- `buffer` 指向 byte storage。
- `length` 是 byte count。
- length 不應為負。
- 最大範圍可由 `size_t` 表示。

比：

```c
void read_data(char *buffer, int length);
```

更清楚。

---

# 47. MISRA / Safety Perspective

Safety-oriented C coding 通常強調：

- 避免 implicit narrowing。
- 避免 signed / unsigned 混用。
- 避免依賴 implementation-defined behavior。
- 明確初始化。
- 限制 scope。
- 避免 hidden conversion。
- 使用固定寬度型別。
- 檢查 range。
- 禁止讀取未初始化 object。

---

# 48. Security Perspective

Type bug 可能轉成 Security bug。

```c
int length = receive_length();

if (length <= BUFFER_SIZE) {
    memcpy(buffer, input, length);
}
```

若 `length` 為負，轉成 `size_t` 後可能成為巨大值。

更安全：

```c
if (length < 0) {
    return ERROR_INVALID_LENGTH;
}

if ((size_t)length > sizeof(buffer)) {
    return ERROR_TOO_LARGE;
}

memcpy(buffer, input, (size_t)length);
```

---

# 49. Compiler Warning 是第一道防線

建議視專案開啟：

```text
-Wall
-Wextra
-Wconversion
-Wsign-conversion
-Wshadow
-Wundef
-Werror
```

不要把 Warning 當噪音。

---

# 50. Case Study：Assignment Chaining

```c
int i;
double d;
```

## Case A

```c
d = i = 3.5;
```

解析：

```c
d = (i = 3.5);
```

結果：

```text
i = 3
d = 3.0
```

## Case B

```c
i = d = 3.5;
```

解析：

```c
i = (d = 3.5);
```

結果：

```text
i = 3
d = 3.5
```

---

# 51. Case Study：Global 與 Local

```c
int g;

int main(void)
{
    int l;

    printf("%d\n", g);
    printf("%d\n", l);
}
```

- `g`：zero-initialized，值為 0。
- `l`：indeterminate，讀取不可依賴。

---

# 52. Case Study：`sizeof`

```c
char str[20] = "acder";
char *p = str;
```

```text
strlen(str)  = 5
sizeof(str)  = 20
sizeof(p)    = pointer size
sizeof(*p)   = 1
```

---

# 53. Case Study：Boolean

錯誤：

```c
#define FALSE_VALUE (-1)

if (FALSE_VALUE) {
    puts("true branch");
}
```

會進入 true branch。

正確：

```c
#include <stdbool.h>

bool ready = false;
```

---

# 54. Common Misconceptions

## 誤解 1：Variable 就是 Identifier

Identifier 是名稱，object 是儲存實體。

## 誤解 2：所有 Local Variable 都在 Stack

不一定。Compiler 可放 Register 或消除。

## 誤解 3：`int` 永遠是 32 bits

標準不保證。

## 誤解 4：Unsigned 永遠比 Signed 安全

錯。Unsigned wrap 雖定義良好，混用與 underflow 仍可造成 bug。

## 誤解 5：`const` 就是 compile-time constant

在 C 中不一定。

## 誤解 6：`volatile` 讓存取 atomic

錯。

## 誤解 7：`typedef` 建立新型別

通常只是 alias。

## 誤解 8：`{0}` 與 `memset(..., 0, ...)` 完全等價

在語言抽象層不應無條件視為相同。

---

# 55. Embedded Best Practices

- Automatic variable 在首次 read 前明確初始化。
- Protocol、Register、File Format 使用固定寬度型別。
- Size 與 Length 使用 `size_t`。
- 外部 signed return 先檢查負值，再轉 `size_t`。
- 避免 signed / unsigned 隱式混用。
- Bit operation 使用 unsigned operand。
- Shift 前檢查位數。
- File-scope private object 使用 `static`。
- Header 使用 `extern` declaration。
- Raw bytes 使用 `uint8_t` 或 `unsigned char`。
- 不依賴 plain `char` signedness。
- 不依賴 signed overflow。
- 不把 enum representation 當 Protocol encoding。
- 開啟嚴格 Compiler warnings。
- 對 `volatile`、`const`、`restrict` 的承諾保持精確。

---

# 56. Interview Questions

## Q1：Declaration 與 Definition 差異？

Declaration 告知 entity 的名稱與型別；Definition 建立 entity，對 object 通常也配置 storage。

## Q2：Global 未初始化變數為何是 0？

它具有 static storage duration，C 語言要求 zero initialization；實作上通常放 `.bss`，startup code 清零。

## Q3：Local 未初始化變數可否直接讀？

不可依賴。其 value indeterminate，讀取可能是 Undefined Behavior。

## Q4：Scope 與 Lifetime 差異？

Scope 是名稱在程式碼中的可見範圍；Lifetime 是 object 在執行期間存在的時間。

## Q5：File-scope `static` 與 Function-scope `static` 差異？

- File scope：主要提供 internal linkage。
- Function scope：提供 static storage duration，值跨呼叫保留。

## Q6：`int` 一定是 32-bit 嗎？

不一定。

## Q7：為什麼 `char` 不適合無條件表示 signed 8-bit？

Plain `char` 的 signedness 由 implementation 決定。

## Q8：`size_t` 為何是 unsigned？

因為 object size 不會是負數，且需表示平台最大 object size。

## Q9：Signed Overflow 與 Unsigned Overflow 差異？

Unsigned 依模數 wrap；signed overflow 是 Undefined Behavior。

## Q10：`const` 與 compile-time constant 是否相同？

不完全相同。C 的 `const` 主要是不可透過該 lvalue 修改的型別限定。

## Q11：`typedef` 是否建立新型別？

通常只是型別別名。

## Q12：為何 `uint8_t + uint8_t` 會以 `int` 計算？

因為 `int` 能表示 `uint8_t` 的完整值域，所以 integer promotion 會把兩個 operand 轉為 `int`。

---

# 57. Exercises

## Easy

### E1

對以下宣告，指出 identifier、type、initial value：

```c
static uint32_t error_count = 3U;
```

### E2

說明下列 object 的 scope 與 storage duration：

```c
static int file_state;

void foo(void)
{
    static int count;
    int temp;
}
```

### E3

請寫出適合以下用途的型別：

- Buffer byte count
- 32-bit hardware register
- Boolean flag
- Pointer arithmetic difference
- 16-bit signed sensor data

## Medium

### M1

分析：

```c
int a = -1;
unsigned int b = 1U;

if (a < b) {
    ...
}
```

### M2

分析：

```c
uint8_t a = 200U;
uint8_t b = 100U;
uint8_t c = a + b;
```

### M3

重構：

```c
int read_packet(char *buf, int len);
```

讓 API 更適合 Embedded binary packet。

## Hard

### H1

某 Protocol header：

```c
struct Header {
    enum Type type;
    unsigned long length;
};
```

指出跨平台問題，並設計固定 wire format。

### H2

分析：

```c
int length = get_length();

if (length <= sizeof(buffer)) {
    memcpy(buffer, input, length);
}
```

列出安全問題並修正。

### H3

設計 Firmware Team 型別規則：

- Register
- Address
- Size
- Error Code
- Timestamp
- Protocol Field
- Boolean

## Interview Challenge

### I1

> `static` 有哪些不同用途？

從 File scope、Block scope、Function declaration 三個角度回答。

### I2

> 為什麼 `const int n = 10;` 在 C 中不一定等於 C++ compile-time constant？

### I3

> 為什麼 signed / unsigned 比較常造成漏洞？

用 negative length 轉為 `size_t` 的案例回答。

---

# 58. Review Checklist

- [ ] Variable、Object、Identifier、Value、Type 有何不同？
- [ ] Declaration 與 Definition 有何不同？
- [ ] Initialization 與 Assignment 有何不同？
- [ ] Scope、Lifetime、Storage Duration、Linkage 有何不同？
- [ ] Automatic 與 Static Storage Duration 有何差異？
- [ ] `char`、`signed char`、`unsigned char` 是否相同？
- [ ] `int` 是否固定 32 bits？
- [ ] `size_t`、`ptrdiff_t`、`uintptr_t` 各用於什麼？
- [ ] Signed Overflow 與 Unsigned Wraparound 有何不同？
- [ ] Integer Promotion 是什麼？
- [ ] Signed / Unsigned 混用為何危險？
- [ ] `const`、`volatile`、`restrict` 各代表什麼？
- [ ] Object Representation 是什麼？
- [ ] Global 為何預設為 0，Local 為何不一定？
- [ ] Type 如何影響 Compiler、CPU 與 Hardware access？

---

# 59. Summary

本章最重要的觀念是：

> **C 用 type、storage duration、scope、linkage 與 access rule，建立一套可供 Compiler 推理的 object model。**

一個簡單宣告：

```c
uint32_t counter = 5U;
```

背後包含：

```text
Identifier：counter
Object：一塊保存 uint32_t value 的 storage
Type：uint32_t
Value：5
Storage Duration：取決於宣告位置
Scope：取決於宣告位置
Linkage：取決於宣告方式
Representation：平台上的 bytes
Compiler Mapping：Register / Memory / Optimization
CPU Mapping：Load / Store / ALU
```

對 Embedded Engineer 而言，型別不是裝飾。

它會直接影響：

- Register access width
- Memory layout
- Protocol compatibility
- Integer overflow
- MMIO semantics
- ABI
- Safety
- Security

下一章將深入：

> **整數、運算子、Promotion 與 Conversion：為什麼看似簡單的 `a + b` 可能產生完全不同的結果？**

---

# Further Reading

- C object model
- Storage duration
- Scope and linkage
- Integer conversion rank
- Usual arithmetic conversions
- Fixed-width integer types
- Effective type and strict aliasing
- Qualified types
- MISRA C essential type model
- Compiler warning options
