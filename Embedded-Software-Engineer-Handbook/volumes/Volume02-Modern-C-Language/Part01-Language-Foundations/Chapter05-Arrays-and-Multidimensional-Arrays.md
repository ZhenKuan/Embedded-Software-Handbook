---
title: "Chapter 05 — 陣列與多維陣列：Extent、Layout 與邊界"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 05 — 陣列與多維陣列：Extent、Layout 與邊界

> 陣列不是「恰好指向連續記憶體的 Pointer」；它是具有元素型別與固定 Extent 的物件。安全性來自保留這些資訊，並在資訊跨越函式邊界前主動把它寫進契約。

---

## Learning Objectives

完成本章後，你應該能夠：

- 解釋 C17 Array object、Element type 與 Extent 之間的關係。
- 分辨 Complete array type、Incomplete array type 與 Variable Length Array。
- 正確使用完整初始化、部分初始化與 Designated initializer。
- 說明 Array-to-pointer conversion 發生的時機，以及 `sizeof` 與 unary `&` 例外。
- 解釋為何 `sizeof(array) / sizeof(array[0])` 只能在仍看得到真正陣列型別的位置使用。
- 寫出以 Pointer + Element count 表達邊界的函式契約。
- 說明 `a[i]`、one-past Pointer 與合法 Array boundary。
- 解釋多維陣列是「陣列的陣列」，以及 C 的 Row-major layout。
- 分辨 `T (*)[C]`、`T[][C]` 與 `T **` 所代表的不同資料模型。
- 在存取前檢查 Index、每一維 Extent 與乘法 Overflow。
- 評估固定大小陣列與 VLA 對 Embedded stack、資源預算與 Worst-case analysis 的影響。
- 區分 C17 保證、常見 Compiler / ABI 實作與平台特定效能行為。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Variable、Object、Type 與 Value](Chapter01-Variables-Objects-Types-and-Values.md)，特別是 Object、Type、Lifetime 與 Storage duration。
- [Volume 02 Chapter 02：Integer、Operator、Promotion 與 Conversion](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)，特別是 Signed / Unsigned conversion 與 Overflow check。
- [Volume 02 Chapter 03：控制流程、分支、迴圈與錯誤路徑](Chapter03-Control-Flow-Branches-Loops-and-Error-Paths.md)，特別是 Loop bound、Guard clause 與 VLA scope 的控制轉移限制。
- [Volume 02 Chapter 04：函式、參數、回傳值與 API 契約](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)，特別是 Array parameter adjustment、Pointer + Count 與 Caller-provided storage。
- [Volume 01 Chapter 03：Memory、Address Space 與 Data Layout](../../Volume01-Computer-Fundamentals/Part03-Process-Memory/Chapter03-Memory-Address-Space-and-Data-Layout.md)，了解位址、Object boundary 與 Alignment 的基本模型。

本章聚焦陣列的語言規則與安全使用。Pointer arithmetic、Effective type、動態配置與 Raw memory API 的深度分析留到 Volume 03；字元陣列與 Null termination 則在下一章處理。

---

# 1. Motivation / Why This Matters

Embedded 程式常以陣列表達固定資源：ADC samples、DMA descriptors、查找表、通訊 Frame、Task control block pool，以及影像或感測器矩陣。這些資料的共同特徵是「元素型別相同」與「可用元素數量有限」。問題通常不是如何宣告陣列，而是 Extent 資訊在哪一層消失。

考慮一個看似合理的介面：

```c
/* Conceptual fragment: contract is incomplete. */
void process_samples(const uint16_t samples[]);
```

在函式參數中，這個宣告會調整成 Pointer parameter；Callee 不會自動收到元素數量。它不知道：

- `samples` 指向 1 個、128 個或 0 個可存取元素。
- Buffer 是否允許為 Null Pointer。
- 元素數量的單位是 sample、byte 或 row。
- Buffer 的生命週期是否涵蓋整次操作。
- 是否有對齊、DMA region 或 Cache coherency 等平台契約。

若 Caller 與 Callee 對 Extent 的理解不同，結果可能是越界讀寫、敏感資料洩漏、周邊狀態破壞或難以重現的 Fault。陣列安全的第一原則因此不是「小心 Index」，而是：

> 在每個存取點都能回答：這是哪一個 Array object、它有多少個 Element、目前 Index 是否仍在該 Object 的邊界內？

陣列也會考驗對 C 型別的理解。`uint16_t samples[16]` 的型別包含 Extent 16；但運算式在多數 Context 會轉成指向首元素的 Pointer。這個 Conversion 很方便，也會讓大小資訊悄悄離開 Type system。安全設計必須知道資訊何時存在、何時消失，以及如何顯式傳遞。

---

# 2. Mental Model

把一維陣列想成一個有明確邊界的 Object，內含 `N` 個相同 Element type 的子物件：

```text
Conceptual array object: uint16_t samples[4]

lower address                                      higher address
      ───────────────────────────────────────────────────▶
      +------------+------------+------------+------------+
      | samples[0] | samples[1] | samples[2] | samples[3] |
      +------------+------------+------------+------------+
      ^                                                   ^
      first element                                       one-past
      may dereference                                     may form, must not dereference

Unit: element. Byte width and byte order are intentionally not assumed.
```

C17 保證 Array elements 依遞增 Index 連續排列，元素之間沒有額外間隔。若 Element type 本身是 Structure，它內部仍可能含 Padding，尾端也可能因 Alignment 含 Padding；這是 Element representation 的問題，不是陣列額外插入空洞。

Mental model 可分成三層：

1. **Array object**：具有 Element type、Extent、Storage duration 與 Lifetime。
2. **Array expression**：在多數運算式 Context 中轉成指向首元素的 Pointer。
3. **API contract**：Pointer 本身不攜帶 Extent，因此通常要另傳 Element count 或使用能保留大小的 Aggregate type。

多維陣列只是把 Element type 再換成一個陣列。例如 `uint16_t image[3][4]` 是「3 個 Row 的陣列」，每個 Row 又是「4 個 `uint16_t` 的陣列」：

```text
Conceptual object: uint16_t image[3][4]

image[0] -> [0][0] [0][1] [0][2] [0][3]
image[1] -> [1][0] [1][1] [1][2] [1][3]
image[2] -> [2][0] [2][1] [2][2] [2][3]

Storage order: complete row 0, then row 1, then row 2.
```

因此 `image` 轉換後不是 `uint16_t **`，而是指向一整個 Row 的 Pointer，型別為 `uint16_t (*)[4]`。Compiler 必須知道內層 Extent 4，才能讓 `image + 1` 跨過完整一列。

---

# 3. Fundamental Concepts

## 3.1 Element type、Extent 與完整型別

宣告：

```c
uint16_t samples[128];
```

建立一個包含 128 個 `uint16_t` Element 的 Array object。`128` 是 Extent，也是型別的一部分；`uint16_t[128]` 與 `uint16_t[64]` 是不同 Array type。

Extent 已知的 Array type 是 Complete type。某些宣告可使用未知 Extent 的 Incomplete array type：

```c
/* Conceptual fragment: storage is defined in another translation unit. */
extern const uint16_t calibration_table[];
```

此處能宣告物件名稱與 Element type，卻無法在這個位置用 `sizeof calibration_table` 求完整大小，因為 Type 尚不完整。定義端必須提供可決定大小的資訊。

Standard C17 不允許用 Extent 0 建立普通陣列。部分 Compiler 提供 zero-length array extension，但它不是可攜式 C。Flexible array member 是另一套受限制的 Structure member 規則，會在 Chapter 07 說明，不能把兩者混為一談。

## 3.2 初始化與未指定值的風險

Extent 可由 Initializer 推導：

```c
uint16_t thresholds[] = {100U, 200U, 300U};
```

這裡的 Extent 是 3。若明確 Extent 大於 Initializer 數量，其餘 Element 會依規則初始化為 0：

```c
uint16_t thresholds[5] = {100U, 200U}; /* remaining three are zero */
```

Designated initializer 可指定 Index；未明確指定的 Element 也會被初始化為 0：

```c
uint8_t error_priority[8] = {
    [2] = 10U,
    [6] = 20U
};
```

這些規則只適用於「有初始化」的物件。Block scope 中具有 Automatic storage duration 且未初始化的陣列，其 Element 初始為 Indeterminate value；不要在寫入前讀取。具有 Static storage duration 的物件若未顯式初始化，則會先被 Zero-initialized。把常見的 Startup 清除 `.bss` 動作當成實作機制即可，語言層契約是初始值，不是特定啟動碼序列。

## 3.3 陣列不可直接指定，但 Aggregate 可以

C17 不支援直接對陣列使用 Assignment：

```c
uint16_t source[4] = {1U, 2U, 3U, 4U};
uint16_t destination[4];

/* Wrong: destination = source; */
```

需要逐元素複製，或在滿足 Object representation、大小與重疊契約時使用適當 Library function。這部分在 Volume 03 的 Raw memory API 章深入處理。

不過，Structure 是可指定與可回傳的 Aggregate，即使它含有 Array member，Structure assignment 也會複製該成員的值：

```c
struct sample_block {
    uint16_t values[4];
    size_t used;
};

struct sample_block copy = original;
```

同理，函式不能直接回傳 Array type，卻可以回傳含固定大小陣列的 Structure。這常用於小型、固定 Extent 的 Value object；大型物件是否適合如此傳遞，應依 ABI、Stack budget 與量測決定。

## 3.4 `sizeof` 的單位與安全計數

對真正的陣列物件：

```c
const uint16_t values[] = {10U, 20U, 30U};
const size_t count = sizeof(values) / sizeof(values[0]);
```

`sizeof(values)` 是整個 Array object 的大小，`sizeof(values[0])` 是一個 Element 的大小，所以相除得到 Element count。`sizeof` 的單位是 C byte，且 `sizeof(char) == 1`；C17 不保證一個 byte 恰為 8 bits。若需要平台位元寬度，應查看 `<limits.h>` 的 `CHAR_BIT` 與目標文件。

這個 Idiom 的前提是運算元仍是 Array type。若它已是 Pointer，分子會變成 Pointer 本身的大小，所得數字沒有 Array extent 的意義。

---

# 4. Language Perspective

## 4.1 Array-to-pointer conversion 與例外

除少數 Context 外，Array type 的 Expression 會轉成指向首元素的 Pointer。以：

```c
uint16_t samples[4];
```

為例，`samples` 在一般運算式中轉成 `uint16_t *`，指向 `samples[0]`。兩個關鍵例外是：

- 作為 `sizeof` 的運算元時，仍保留 Array type，求得整個陣列大小。
- 作為 unary `&` 的運算元時，得到指向整個陣列的 Pointer，型別是 `uint16_t (*)[4]`。

因此 `samples` 與 `&samples` 通常具有相同的數值位址表示，但型別及 Pointer arithmetic 步距不同：

```text
samples + 1   -> points to samples[1]
&samples + 1  -> points one-past the complete uint16_t[4] object
```

不要因為 Debugger 顯示相同地址就視為相同型別。型別決定 Compiler 如何解讀 Dereference、Arithmetic 與 Compatibility。

以 Character array 接受 String literal 初始化還有專門規則，下一章會單獨處理；它不應被簡化成一般 Assignment。

## 4.2 Subscript、Object boundary 與 one-past

在合法 Pointer arithmetic 的前提下，`a[i]` 對應 `*(a + i)`。若 `a` 指向某 Array object 的首元素，合法讀寫的 Index 範圍是 `[0, N)`。可以形成指向最後一個 Element 之後的 one-past Pointer，常用作半開區間終點；但不得 Dereference 它。

```c
/* Conceptual fragment: end is comparable but not dereferenceable. */
uint16_t *current = samples;
uint16_t *const end = samples + sample_count;

while (current != end) {
    consume(*current);
    ++current;
}
```

Pointer arithmetic 必須留在同一 Array object 及其 one-past boundary 內。僅僅計算一個遠超出邊界的 Pointer，再聲稱「沒有 Dereference 所以安全」，並不成立。完整 Pointer 規則留到 Volume 03，但本章必須保留這條邊界。

## 4.3 Function parameter 會失去最外層 Extent

在 Function parameter declaration 中：

```c
void inspect(uint16_t values[16]);
```

會調整成 Pointer parameter；`16` 不會讓 Callee 收到一份 16-Element Array value，也不能讓 `sizeof(values)` 得到 16 個 Element 的大小。安全 API 應顯式傳入 Count：

```c
void inspect(const uint16_t *values, size_t element_count);
```

Chapter 04 已說明 `values[static 16]` 可在 Prototype 中表達每次呼叫都須提供至少 16 個可存取 Element 的前置條件。它不是執行期 Bounds check；違反契約不會自動得到可靠錯誤回傳。

若 Compiler 支援，專案可用 Macro 包住「只接受 Array」的 Count helper 並加入診斷，但那通常涉及 Extension 或複雜 Type trick。最基本且可攜式的做法仍是：在 Array type 尚未消失的位置計算 Count，再透過 API 傳遞。

## 4.4 Variable Length Array

Variable Length Array（VLA）的 Extent 在執行期決定：

```c
/* Conceptual fragment: only valid when count is greater than zero. */
void transform(size_t count)
{
    uint16_t scratch[count];
    use_scratch(scratch, count);
}
```

每次 Size expression 被求值時，值都必須大於 0。VLA 具有 Block scope；這類 Automatic object 的 Lifetime 會隨控制流程進入與離開其宣告所在 Block。`sizeof` VLA 可能在執行期求值。

在 C17 中，Implementation 可以不支援 VLA，並以 `__STDC_NO_VLA__` 表示相應能力限制；因此要求跨 Toolchain 可攜的 Firmware 不應默認 VLA 一定可用。即使支援，C 標準也不規定 VLA 一定配置在 Stack。常見 Implementation 確實如此實作，而未受信任或過大的 Extent 可能快速耗盡有限 Stack，且不利 Worst-case memory analysis。

Embedded 專案若需要執行期大小的 Scratch buffer，通常優先考慮：

- 有明確最大值的固定陣列，先拒絕超出上限的 Request。
- Caller-provided Buffer + Capacity。
- 專案定義的 Static pool 或 Region allocator。

控制流程不可任意跳入含 VLA 或 Variably modified identifier 的 Scope；相關 `goto` 限制已在 Chapter 03 說明。

## 4.5 多維陣列與 Pointer-to-array

對：

```c
uint16_t matrix[3][4];
```

`matrix` 的 Element type 是 `uint16_t[4]`。在多數 Expression 中，它轉成 `uint16_t (*)[4]`。函式可以寫成：

```c
void process_rows(size_t rows, const uint16_t matrix[rows][4]);
```

最外層 `rows` 在 Parameter declarator 中不會成為實際 Array parameter 的一部分；調整後的核心型別仍是「指向 4-Element Row 的 Pointer」。內層 Extent 4 必須存在，Compiler 才知道 `matrix[row]` 的步距。

若內層 Extent 也要由執行期決定，支援 VLA 的 C17 Implementation 可用 Variably modified parameter type；可攜性與契約須另外評估。本書的通用 Embedded 範例優先使用固定 Column extent。

`uint16_t **` 表示「指向 `uint16_t *` 的 Pointer」，通常用來走訪 Pointer table 或 Jagged rows；它不是連續 `uint16_t[R][C]` 的替代型別，也沒有相容轉換。錯誤轉型後存取會讓 Compiler 以 Pointer object 的 Layout 解讀 Element data，可能立即產生錯誤位址或未定義行為（Undefined Behavior, UB）。

---

# 5. Compiler Perspective

Compiler 從 Array type 取得 Element size 與已知 Extent，據此計算位址、診斷部分明顯越界，並進行 Loop optimization。概念上的二維索引：

```text
matrix[row][column]
    -> base of row
    -> advance by column elements
    -> access one element
```

對真正的 `T[R][C]`，Row-major 與連續 Element order 是語言規則，不是 Compiler 的偶然選擇。不過實際 Machine instruction、是否使用乘法、Shift、Addressing mode 或 Vector instruction，取決於 Target ISA、Optimization level、Alignment knowledge 與成本模型。

C17 不要求一般 Array access 自動執行 Bounds check。Compiler 可能對 Compile-time 明顯的越界發出 Warning，也可能完全沒有診斷；Warning 不能代替 API contract 與 Runtime validation。

更重要的是，Compiler 可以假設一個定義良好的程式不會發生越界存取。若某條路徑只有在 Index 越界時才成立，Optimizer 不必保留你預期的「硬體剛好讀到隔壁資料」行為。UB 不只是可能 Crash，也可能讓周邊的 Branch、Loop 或 Check 被重新推導。

固定且可證明的 Extent 可能幫助 Unrolling、Vectorization 與 Alias analysis；但不能只看 C 語法就宣稱產生更快程式。應檢查 Compiler diagnostics、生成碼與 Target measurement。Sanitizer、Static analysis 與 Unit test 的完整工作流會在 Chapter 14 說明。

---

# 6. CPU / Memory Perspective

CPU 最終看到的是位址與 Load / Store，而不是 C 的「陣列」標籤。Compiler 依 Element size 把 Index 轉成位址增量。對 `matrix[row][column]`，內層 Extent 也參與 Row base 的計算；但不要在安全檢查之前自行算 `row * columns + column`，因為乘法可能先 Overflow。

在有 Data cache 的常見處理器上，依 Row-major 順序走訪通常比跨 Row 固定 Column 更有 Spatial locality：

```c
/* Conceptual traversal matching C row-major order. */
for (size_t row = 0U; row < rows; ++row) {
    for (size_t column = 0U; column < columns; ++column) {
        consume(matrix[row][column]);
    }
}
```

這是常見效能模型，不是 C17 的速度保證。Cache line 大小、Prefetcher、TCM、Scratchpad、外部 SDRAM、DMA contention 與 MCU 是否根本沒有 Cache，都會改變結果。先選擇語意正確且邊界明確的 Layout，再針對實際 Target 量測。

Alignment 仍由 Element type 決定。C 保證 Array 的每個 Element 都能以其型別正確存取；若把任意 Byte buffer 強制轉型成較嚴格對齊的 Pointer，則已離開普通 Array declaration 提供的保證。這屬於 Volume 03 的 Alignment 與 Effective type 主題。

---

# 7. Embedded Engineering Perspective

## 7.1 固定 Extent 也是資源契約

對資源受限系統，`uint8_t rx_buffer[512]` 同時是型別宣告與 512 個 C byte 的儲存預算。設計審查應回答：

- 物件位於 Automatic、Static 或其他平台指定的 Storage region？
- 最大同時實例數是多少？
- ISR nesting、Task count 與 Call depth 會讓 Automatic arrays 疊加多少？
- Linker map 與 RTOS stack watermark 是否驗證了估算？
- Extent 是 Protocol upper bound、Hardware FIFO depth，還是隨意選的常數？

C17 不決定物件放在 SRAM、Flash、Stack、TCM 或特定 Linker section；那些是 Toolchain、Linker script 與平台契約。教材可以用常見 32-bit MCU Mental model 解釋成本，但不能把它寫成語言保證。

## 7.2 API 以元素數量為核心

Buffer API 應在名稱或文件中標明 Count 的單位：

```c
enum decode_status decode_samples(
    const uint8_t *source,
    size_t source_byte_count,
    uint16_t *destination,
    size_t destination_element_capacity,
    size_t *elements_written);
```

Byte count 與 Element count 不能混用。若從 Element count 換算 Byte count，先驗證乘法：

```c
/* Conceptual fragment: check before multiplication. */
if (element_count > (SIZE_MAX / sizeof(destination[0]))) {
    return DECODE_SIZE_OVERFLOW;
}

const size_t destination_byte_capacity =
    element_count * sizeof(destination[0]);
```

API 還應說明 `count == 0U` 時 Pointer 是否可為 Null、Input / Output 是否可重疊、失敗時已寫入多少資料，以及 Callee 是否保留 Pointer。DMA alignment、Cache maintenance 與 Memory region 限制是平台特定的附加契約，會在 Volume 04 深入處理。

## 7.3 查找表與硬體資料不是例外

查找表常是固定陣列，但 Index 仍可能來自 ADC、Protocol field 或硬體狀態。即使表被宣告為 `const`，越界讀取仍是 UB；`const` 只限制透過該 Lvalue 的修改能力，不提供 Range check。

Memory-mapped register block、DMA descriptor ring 與 Device packet 也不應只靠「實際記憶體後面還有東西」作為邊界。語言層要維持合法 Object access，硬體層再加入 Ownership、Coherency、Ordering 與 Bus transaction 規則。

---

# 8. Safety / Security Perspective

Array boundary 是典型 Security boundary。外部 Length、Index、Rows 或 Columns 在驗證前都應視為不受信任。

## 8.1 先驗證 Signed domain，再轉 `size_t`

若 Protocol decoder 先把長度放在 Signed type，不能直接轉成 `size_t`：

```c
/* Conceptual fragment. */
if (wire_length < 0) {
    return PARSE_INVALID_LENGTH;
}

const size_t length = (size_t)wire_length;
if (length > capacity) {
    return PARSE_TOO_LARGE;
}
```

負數轉為 Unsigned 後可能成為很大的值。先驗證來源 Domain，再做 Conversion；之後仍要和實際 Capacity 比較。

## 8.2 每一維與總量都要檢查

Flattened matrix 的總 Element count 常寫成 `rows * columns`。安全順序是：

```c
/* Conceptual fragment. */
if ((rows != 0U) && (columns > (SIZE_MAX / rows))) {
    return MATRIX_SIZE_OVERFLOW;
}

const size_t element_count = rows * columns;
if (element_count > element_capacity) {
    return MATRIX_TOO_LARGE;
}
```

即使乘積沒有 Overflow，`row < rows`、`column < columns` 與底層 Buffer capacity 仍是不同契約，必須分別成立。若還要轉換為 Byte count，需再檢查 `element_count * sizeof(element)`。

## 8.3 常見弱點模式

- Off-by-one：用 `index <= count` 存取半開區間，最後一次碰到 one-past。
- `sizeof(pointer)` trap：Callee 誤以為可推回 Caller 的 Array extent。
- Count unit mismatch：以 Byte count 當 Element count，或反之。
- Truncation：把 `size_t` Count 存入較窄的 Integer type。
- Unchecked multiplication：驗證各維上限，卻讓乘積先 Wrap。
- Invalid lifetime：Extent 正確，但 Pointer 指向的 Array object 已離開 Lifetime。
- Layout confusion：把 `T **` 當作 `T[R][C]`，或把 Jagged rows 當成連續 Buffer。

Bounds check 應靠近第一次 Access，且失敗路徑不應留下部分安全狀態不明的輸出。對高完整性系統，還要用 Boundary value test、Static analysis、Compiler warnings 與 Target fault injection 提供不同層次的證據。

---

# 9. Code Examples

除本節連結的完整檔案外，本章其他 Code fence 都是 Conceptual fragment，用來聚焦單一規則，不宣稱可獨立編譯。

## 9.1 真正陣列範圍內計算 Extent

[完整範例：array_extent.c](../../../code/Volume02/Chapter05/array_extent.c)

範例在 `main` 仍看得到 `samples` 的 Array type 時，以兩個 `sizeof` 求 Element count，再把 Pointer + Count 傳給 `sum_u16_array`。Callee 對 Null Pointer 與 Output parameter 有明確契約，累加前也檢查 `uint32_t` Overflow。

## 9.2 部分初始化與 Designated initializer

[完整範例：partial_initialization.c](../../../code/Volume02/Chapter05/partial_initialization.c)

範例驗證明確初始化的 Element，以及其餘 Element 的 Zero initialization。這不是「所有 Automatic array 預設為 0」；保證來自宣告中存在 Initializer。

## 9.3 存取前驗證 Index

[完整範例：checked_access.c](../../../code/Volume02/Chapter05/checked_access.c)

`array_get_u16` 先檢查 Pointer，再確認 `index < element_count`，成功時才寫 Output。測試也確認失敗時 Output 保持不變，讓 Failure postcondition 可被 Caller 使用。

## 9.4 保留內層 Extent 的二維參數

[完整範例：matrix_rows.c](../../../code/Volume02/Chapter05/matrix_rows.c)

`matrix[][MATRIX_COLUMNS]` 的最外層會調整成 Pointer parameter，但 Row 的 Column extent 保留在 Pointed-to type 中。函式另收 `row_count`，並在選取 Row 前驗證範圍。

## 9.5 以 Structure 複製與回傳固定陣列

[完整範例：array_in_struct.c](../../../code/Volume02/Chapter05/array_in_struct.c)

範例用含 Array member 的 Structure 示範合法的 Return 與 Assignment。修改 Copy 不會修改 Original，因為 Structure 的成員值已被複製；這不是讓兩者共享同一個 Array。

---

# 10. Common Mistakes

## 10.1 在函式裡用 `sizeof(parameter)` 求 Caller 陣列大小

```c
/* Wrong: values is adjusted to a pointer parameter. */
void clear_values(uint16_t values[16])
{
    const size_t count = sizeof(values) / sizeof(values[0]);
    /* count is not guaranteed to be 16. */
}
```

修正方式是由 Caller 在 Array type 仍存在時算 Count，或由 API 定義固定且可檢查的 Capacity contract。

## 10.2 把 `T **` 傳給需要 `T[R][C]` 的函式

Pointer table 內存的是 Pointer object；真正二維陣列內存的是連續的 `T` Element。即使強制 Cast 讓 Diagnostic 消失，Layout 仍沒有變相容。

## 10.3 先存取再檢查

```c
/* Wrong: out-of-range access happens before validation. */
const uint16_t value = samples[index];
if (index >= sample_count) {
    return ACCESS_OUT_OF_RANGE;
}
```

檢查必須支配（Dominate）第一次 Access：先確認 `index < sample_count`，再求值 `samples[index]`。

## 10.4 以 `<=` 走訪 Count

`for (i = 0; i <= count; ++i)` 若 Body 存取 Element，會在 `i == count` Dereference one-past。Count-based loop 通常使用半開區間 `[0, count)`。

## 10.5 認為部分初始化只初始化列出的項目

有 Initializer 時，未明確指定的剩餘 Element 會依規則初始化為 0。相反地，完全沒有 Initializer 的 Automatic array 不會因此自動清零。兩種情況不可混淆。

## 10.6 用外部輸入直接建立 VLA

即使 Toolchain 支援 VLA，未驗證的 Extent 仍可能是 0、過大或造成 Worst-case stack 無法界定。先建立 Domain upper bound，再選擇固定 Buffer、Caller storage 或受控 Pool。

## 10.7 只檢查 `row` 與 `column`，不檢查乘積

Flattened storage 還需要驗證 `rows * columns` 與 Byte count multiplication。單獨看起來合法的兩個 Dimension 仍可能讓總量超出 `size_t` 或實際 Capacity。

## 10.8 假設所有 Array element 都沒有任何 Padding

陣列不會在 Element 之間再插入額外間隔，但 Structure element 自身的 `sizeof` 可能包含內部或尾端 Padding。`array + 1` 的步距永遠是 `sizeof(element type)` 所代表的大小。

---

# 11. Undefined / Implementation-defined Behavior

| 類別 | 本章情境 | 工程含義 |
|---|---|---|
| Standard-defined | Array elements 依 Index 遞增連續排列；多維陣列是陣列的陣列並採 Row-major element order | 可依 Type 與 Extent 推導 Layout，不必猜 ABI |
| Standard-defined | 一般 Array expression 轉為首元素 Pointer，`sizeof` 與 unary `&` 是關鍵例外 | 必須知道 Extent 資訊在哪個 Context 仍存在 |
| Standard-defined | 可形成同一 Array object 的 one-past Pointer，但不得 Dereference | 適合表示半開區間終點，不是額外 Element |
| Undefined behavior | Dereference 越界或 one-past Pointer | 不能依賴讀到相鄰物件、Wrap-around 或固定 Fault |
| Undefined behavior | Pointer arithmetic 離開同一 Array object 及其 one-past boundary | 即使最後沒有 Dereference，也不能任意製造越界 Pointer |
| Undefined behavior | VLA 的非 Constant Size expression 在求值時不是正值；Constant zero extent 則無法形成合格的普通陣列宣告 | 外部大小必須先驗證；通用 Firmware 不宜默認 VLA |
| Implementation capability | C17 Implementation 是否支援 VLA，可透過相應能力 Macro 表示 | Build system 應檢查 Toolchain，而非只在某一台 Compiler 測試 |
| Implementation-defined | `CHAR_BIT` 與某些 Integer width / representation 選擇 | `sizeof` 以 C byte 為單位，不可默認每 byte 8 bits |
| Common implementation | VLA 常放在 Stack，Static array 常由 Linker 配置於固定 Section | 常見但非 C17 保證；應查 ABI、Map file 與 Linker script |
| Platform-specific | Cache line、DMA alignment、Memory region 與 Bus fault 行為 | 必須由 SoC、Compiler、BSP 與 Driver contract 補充 |

「越界一定 HardFault」不是可靠敘述。有 Memory protection 的平台也可能因區域配置而 Fault；沒有對應保護或越界仍落在可映射區域時，則可能靜默讀寫其他資料。語言層已是 UB，硬體結果不能反過來修正 C 程式。

---

# 12. Best Practices

- 在 Array type 仍可見的位置計算 Extent，之後顯式傳遞 Element count。
- API 名稱或文件標明 Count 單位，例如 `byte_count`、`element_count`、`row_count`。
- 使用半開區間 `[0, count)`，Access 前檢查 `index < count`。
- 允許 Empty buffer 時，明確定義 `count == 0U` 與 Null Pointer 的組合契約。
- 多維陣列保留內層 Extent，並避免用 `T **` 冒充連續矩陣。
- 每次 Size multiplication 都在乘法前檢查 Overflow，並與實際 Capacity 比較。
- Automatic array 的 Extent 要納入每個 Task、Call depth 與 ISR nesting 的 Stack budget。
- 對固定上限資源，優先用可審查的 Compile-time constant 與 `_Static_assert` 保護衍生假設。
- 未初始化的 Automatic array 先完整寫入，再允許任何讀取。
- 將 Compiler warning、Static analysis、Boundary test 與 Target measurement 視為互補證據。
- 把 VLA 視為需要 Toolchain capability 與 Worst-case memory 理由的設計選擇，而不是方便的預設。
- 查閱 Target ABI、Linker map 與 Hardware manual，並把平台事實和 C17 語意分開記錄。

---

# 13. Interview Questions

## Q1：陣列與 Pointer 是否相同？

不同。Array object 的型別含 Element type 與 Extent，代表實際的一組連續 Element；Pointer 是保存位址值的 Scalar object。Array expression 在多數 Context 會轉成首元素 Pointer，這個 Conversion 才造成兩者看似相同。`sizeof`、unary `&`、Assignment capability 與 Pointer arithmetic 步距都能顯示差異。

## Q2：為何函式中的 `sizeof(values) / sizeof(values[0])` 常是錯的？

若 `values` 是 Array parameter declaration，它已調整成 Pointer parameter。`sizeof(values)` 得到 Pointer 的大小，不是 Caller 陣列大小。應在 Caller 尚有真正 Array type 時求 Count，並顯式傳入。

## Q3：`a` 與 `&a` 的位址看起來相同，差別在哪裡？

若 `a` 是 `T[N]`，一般 Expression 中的 `a` 轉成 `T *`；`&a` 是 `T (*)[N]`。兩者可能指向相同起始位址，但 `a + 1` 跨一個 `T`，`&a + 1` 跨一個完整 `T[N]`。

## Q4：one-past Pointer 可以做什麼？

可以形成並作為同一 Array 的半開區間終點，且可在標準允許的條件下比較或做差；不能 Dereference。再往外做 Pointer arithmetic 也不合法。

## Q5：為什麼 `int **` 不能接收 `int matrix[3][4]`？

後者轉換後是 `int (*)[4]`，指向完整 Row；前者指向一個 `int *` Object，預期記憶體中先放 Pointer table。兩者 Pointed-to type、Layout 與步距都不同，Cast 不會改變底層資料。

## Q6：部分初始化的其餘 Element 是什麼值？

宣告中有 Initializer 時，未明確初始化的 Element 會依規則初始化為 0。這不代表無 Initializer 的 Automatic array 也會清零；後者的 Element 起初為 Indeterminate value。

## Q7：C17 的 VLA 有哪些可攜性與 Embedded 風險？

C17 Implementation 可以不提供 VLA 支援。支援時，Runtime extent 每次求值都必須大於 0；常見實作放在 Stack，但標準不保證。未受控大小會破壞 Worst-case memory budget，也可能造成 Stack exhaustion，因此需上限、能力檢查與替代配置策略。

## Q8：如何安全驗證 `rows * columns`？

在乘法前檢查：若 `rows != 0U`，則 `columns` 必須不大於 `SIZE_MAX / rows`。得到 Element count 後仍要與實際 Capacity 比較；若再乘 `sizeof(element)`，還要做第二次 Overflow check。最後，每次索引仍須滿足各維範圍。

---

# 14. Exercises

## Easy

### E1

對 `uint32_t samples[12]`，列出 `samples`、`&samples`、`samples + 1`、`&samples + 1` 的型別與概念步距。指出哪些 Expression 保留完整 Extent。

### E2

寫一個 `bool array_set_u8(uint8_t *values, size_t count, size_t index, uint8_t value)`，要求所有 Access 前完成驗證，並定義 `count == 0U` 時的 Pointer 契約。

## Medium

### M1

設計一個 `sum_matrix_column`，輸入固定 Column extent 的二維陣列、Row count、Column index 與 Output parameter。處理 Null Pointer、Column 越界與累加 Overflow。

### M2

檢視一個接受 `int32_t wire_length` 的 Packet parser。建立測試集合，涵蓋負數、0、Capacity、Capacity + 1、可轉換的最大值與 Conversion 後的乘法 Overflow。

## Hard

### H1

為最大 64 × 32 的感測器矩陣設計三種表示法：固定二維陣列、Flattened buffer + Dimensions、Pointer table。比較 Type safety、連續性、Stack / Static budget、DMA 適用性與 API 複雜度。

### H2

建立一份 Stack budget，包含三個 RTOS Task 各自的 Local arrays、最大 Call depth 與 Interrupt nesting。說明證據來自 Static estimate、Linker / Compiler 輸出或 Target watermark，而哪些仍是假設。

## Interview Challenge

### I1

面試官提出：

```c
void process(size_t rows, size_t columns, uint16_t **matrix);
```

需求其實是接收連續 Row-major Buffer。請提出至少兩個較正確的 API，解釋 Pointer type、Dimensions、Capacity、Overflow check、Empty input 與 Lifetime contract，並說明為何只 Cast 呼叫端不是修正。

---

# 15. Review Checklist

- [ ] 我能說明 Array object、Element type 與 Extent。
- [ ] 我知道 Standard C17 普通陣列不能使用 Zero extent。
- [ ] 我能分辨 Complete、Incomplete 與 Variable Length Array type。
- [ ] 我知道部分初始化與完全沒有 Initializer 的差異。
- [ ] 我知道 Array 不可直接 Assignment，但含 Array member 的 Structure 可以。
- [ ] 我能列出 Array-to-pointer conversion 的 `sizeof` 與 unary `&` 例外。
- [ ] 我不會在 Pointer parameter 上用 `sizeof` 推導 Caller extent。
- [ ] 我能使用 Pointer + Element count 表達 Buffer contract。
- [ ] 我知道合法 Index 是 `[0, count)`。
- [ ] 我知道 one-past Pointer 可以形成但不能 Dereference。
- [ ] 我知道 Pointer arithmetic 不能任意離開同一 Array boundary。
- [ ] 我能解釋多維陣列的 Row-major layout。
- [ ] 我能分辨 `T (*)[C]` 與 `T **`。
- [ ] 我會在乘法前驗證 Dimension 與 Byte count Overflow。
- [ ] 我會先拒絕負的外部長度，再轉成 `size_t`。
- [ ] 我知道 VLA 在 C17 可能不受 Implementation 支援。
- [ ] 我不把 VLA 的常見 Stack 實作寫成 C17 保證。
- [ ] 我會把固定陣列納入 Static / Stack / ISR nesting 資源預算。
- [ ] 我知道 Array of structures 的 Element size 可能包含 Structure padding。
- [ ] 我不把 Compiler warning 或硬體 Fault 當成普遍 Bounds protection。

---

# 16. Summary

本章最重要的 Mental Model 是：

> **陣列的安全資訊由 Element type、Extent 與 Object boundary 組成；Array-to-pointer conversion 只保留首元素位址，不會替 API 保存 Extent。**

一維陣列的推理鏈是：

```text
array object T[N]
    -> N contiguous T elements
    -> expression often converts to T *
    -> API must carry element count
    -> validate index before access
```

多維陣列的推理鏈是：

```text
T[R][C]
    -> R elements of type T[C]
    -> row-major contiguous order
    -> expression converts to T (*)[C]
    -> not compatible with T **
```

必須保留的結論：

- Extent 是 Array type 的一部分；Pointer 本身通常不知道可存取 Element 數量。
- `sizeof(array) / sizeof(array[0])` 只在運算元仍是真正 Array type 時成立。
- `a[i]` 必須落在 `[0, N)`；one-past 只能當 Boundary，不能 Dereference。
- Array 不可直接指定或回傳，但含固定陣列的 Structure 可以指定與回傳。
- C 多維陣列是陣列的陣列；內層 Extent 決定 Row 步距。
- C17 不保證 Implementation 支援 VLA，也不保證 VLA 配置在 Stack。
- Size、Dimension 與 Byte count multiplication 都要在運算前檢查 Overflow。
- Embedded Array design 同時是 Type contract、Memory budget 與安全邊界。

下一章將把這些規則套用到 Character data 與 C String，說明 Null terminator、String literal、Length / Capacity 與常見 String API 為何特別容易產生越界。

---

# Further Reading

- ISO/IEC 9899:2018：Array declarator、Array subscripting、Initialization、`sizeof` 與 Function parameter adjustment 規則。
- CERT C：Array bounds、Integer overflow、Object size 與不受信任 Length 相關規則。
- MISRA C：Array indexing、Essential type、Loop bound 與 Runtime failure prevention 相關指引；採用時以專案購買的版本與 Compliance plan 為準。
- 目標 Compiler 文件：VLA capability、Array bounds diagnostics、Optimization report 與 Stack usage output。
- 目標 Linker / RTOS 文件：Section placement、Map file、Task stack sizing 與 Runtime watermark。
- [Volume 02 Chapter 02 — Integer conversion 與 Overflow](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)。
- [Volume 02 Chapter 04 — Array parameter 與 API contract](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- Volume 03 Chapter 01 — Address 與 Pointer fundamentals（Roadmap 章節，完成後由 `SUMMARY.md` 納入導航）。
