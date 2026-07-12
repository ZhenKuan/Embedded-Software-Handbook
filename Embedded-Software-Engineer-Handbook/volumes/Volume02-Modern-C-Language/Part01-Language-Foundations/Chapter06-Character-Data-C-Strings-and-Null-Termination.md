---
title: "Chapter 06 — 字元資料、C String 與 Null termination"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 06 — 字元資料、C String 與 Null termination

> C String 沒有獨立的 String type；它是一份由可存取的 `char` Element 組成、並在邊界內出現 Null character 的資料契約。Pointer 只指出起點，Terminator 才決定邏輯終點，Capacity 則決定可安全存取的實體終點。

---

## Learning Objectives

完成本章後，你應該能夠：

- 分辨 `char`、`signed char` 與 `unsigned char`，且不假設 plain `char` 的 Signedness。
- 說明 C byte、`CHAR_BIT` 與固定 8-bit Octet 之間的差異。
- 精確定義有效 C String，以及 Null character、Null Pointer 與字元 `'0'` 的不同。
- 分辨 Character array、String literal、Pointer-to-char 與 Binary buffer。
- 說明 String literal 的型別、Storage duration 與禁止修改規則。
- 分辨 `sizeof`、String length、Storage used 與 Buffer capacity。
- 在呼叫 `strlen`、Copy、Concatenation 或 Formatting API 前驗證契約。
- 解釋 `strncpy` 為何不等於「保證安全且保證終止的 `strcpy`」。
- 設計 Length-delimited input 到 Null-terminated output 的安全介面。
- 正確檢查 `snprintf` 的負回傳值與 Truncation。
- 說明 UTF-8 / Multibyte text 中 Byte count、Code point 與使用者可見字元不是同一概念。
- 在 Embedded / Freestanding 環境評估 Library availability、Code size、Worst-case scan 與 ISR 限制。
- 辨識 Missing terminator、Off-by-one、Format string 與未受信任 Length 所造成的安全風險。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Variable、Object、Type 與 Value](Chapter01-Variables-Objects-Types-and-Values.md)，特別是 Object representation、Lifetime 與 Integer type。
- [Volume 02 Chapter 02：Integer、Operator、Promotion 與 Conversion](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)，特別是 Integer promotion、Signed / Unsigned conversion 與 `size_t`。
- [Volume 02 Chapter 04：函式、參數、回傳值與 API 契約](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)，特別是 Pointer + Count、Status + Output 與前置條件。
- [Volume 02 Chapter 05：陣列與多維陣列](Chapter05-Arrays-and-Multidimensional-Arrays.md)，特別是 Array-to-pointer conversion、Extent、Capacity 與 one-past boundary。
- [Volume 01 Chapter 03：Memory、Address Space 與 Data Layout](../../Volume01-Computer-Fundamentals/Part03-Process-Memory/Chapter03-Memory-Address-Space-and-Data-Layout.md)，了解 Address、Object boundary 與 C byte。

本章聚焦 C17 的 Character data 與 Null-terminated string 契約。`memcpy`、`memmove`、完整 String library、Encoding conversion 與防禦式 Parser 會在後續專章深入；本章只先建立能避免越界的基礎模型。

---

# 1. Motivation / Why This Matters

Firmware 中的「文字」可能來自 UART command、Device name、Log message、AT command、JSON field、檔名或 Diagnostic shell。它們看起來只是 Byte sequence，但 C Library 常要求另一個更強的條件：必須在可存取的 Object boundary 內找到 Null character `\0`。

考慮：

```c
/* Conceptual fragment: receive_buffer contains exactly received bytes. */
char receive_buffer[32];
size_t received = uart_receive(receive_buffer, sizeof(receive_buffer));

log_message(receive_buffer);
```

即使 `uart_receive` 成功且 `received <= 32`，`receive_buffer` 仍不必然是 C String。若接收 32 個非零 Character，沒有空間放 Terminator；若只接收 5 個 Character，其餘 Automatic array Element 也不一定已初始化。後續若用 `strlen` 或 `%s` 一直掃描到陣列之外，便發生未定義行為（Undefined Behavior, UB）。

另一個常見錯誤是把 Binary protocol 當 String。Payload `{0x41, 0x00, 0x42}` 有 3 個 Octet；若當 C String 解讀，邏輯 Length 在第一個 Zero 就結束，後面的資料既可能被忽略，也可能在 Copy / Authentication / Logging 路徑產生語意不一致。

因此本章的核心問題是：

> 目前拿到的是 Character value、固定長度文字欄位、有效 C String，還是任意 Binary data？它的可存取 Capacity、有效 Length 與 Encoding 各由誰保證？

只有把這些問題分開，才能設計不靠偶然 Terminator、未初始化記憶體或特定 Library 實作才工作的 API。

---

# 2. Mental Model

有效 C String 需要三個邊界：

```text
Character array with capacity 8

lower address                                            higher address
      ─────────────────────────────────────────────────────────▶
      +-----+-----+-----+------+-----+-----+-----+-----+
      | 'o' | 'k' | '!' | '\0' |  ?  |  ?  |  ?  |  ?  |
      +-----+-----+-----+------+-----+-----+-----+-----+
      ^                 ^                              ^
      start             logical end                    object end
                        first null character

String length: 3 char elements
Storage required by this string: 4 char elements
Buffer capacity: 8 char elements
```

- **Capacity**：從起點開始可合法存取多少個 `char` Element。
- **String length**：第一個 Null character 前有多少個 Character；不含 Terminator。
- **Storage required / used**：一般為 `length + 1`，包含 Terminator；計算前仍要考慮加法 Overflow。

Pointer 不包含這三個數字。`const char *text` 只保存一個位址值；「這個位址開始存在有效 C String」是 Caller 與 Callee 的契約，而非 Pointer type 自動驗證的事實。

再把資料模型分成四類：

```text
Character value       'A'
Character array       {'A', 'B', 'C'}          may not be a string
C string              {'A', 'B', 'C', '\0'}   terminated in bounds
Binary payload        {0x41, 0x00, 0x42}       zero is ordinary data
```

同一塊 Storage 可以在不同模組被錯誤地套用不同模型。安全 API 要讓模型在 Type、名稱與 Count unit 中可見，例如 `source_byte_count`、`text_capacity`、`string_length`，而不是全部都叫 `size`。

---

# 3. Fundamental Concepts

## 3.1 三種 Character type

C17 的 `char`、`signed char` 與 `unsigned char` 是三個不同型別。它們占用相同 Storage size，且 `sizeof` 都是 1，但這個 1 是一個 C byte，不保證等於 8 bits。`<limits.h>` 的 `CHAR_BIT` 描述一個 byte 的 bit 數，標準只給最低需求，不保證所有 Target 都是常見的 `CHAR_BIT == 8`。

Plain `char` 的 Signedness 由 Implementation 決定。若 Character code 超出 nonnegative signed-char range，以下行為可能因 Toolchain 選項或 Target 不同而改變：

```c
/* Conceptual fragment: do not use plain char as a portable 0..255 integer. */
char value = (char)0xFF;
if (value < 0) {
    handle_negative();
}
```

實務選擇通常是：

- 文字與 C String 使用 `char` / `const char *`。
- 要逐 C byte 檢視 Object representation 時，優先用 `unsigned char`。
- Protocol 明確要求 8-bit Octet 時，可在 Implementation 提供 `uint8_t` 且平台前提成立時使用它。

`uint8_t` 是 Exact-width type；若 Implementation 沒有恰好 8-bit 的無號整數型別，它可以不存在。不要用名稱推導所有 C 平台的 byte 都是 8 bits。

Character constant 如 `'A'` 在 C 中具有 `int` 型別，而不是 `char`。它的數值由 Execution character set 決定；ASCII 數值在常見平台很普遍，但不是所有 C17 Implementation 的普遍保證。

## 3.2 Null character 不是 Null Pointer

Null character 是值為 0 的 Character，常寫為：

```c
char terminator = '\0';
```

它標記 C String 的邏輯終點。以下概念不可混淆：

- `\0`：Null character 的 Escape notation。
- `'0'`：數字字元 0，其值由 Character set 決定，通常不是 0。
- `NULL`：Null Pointer macro，用於 Pointer context。
- `""`：Empty string literal，仍含一個 Null character，String length 為 0。

Null character 不會「結束整個陣列」；它只讓遵守 C String 契約的操作把此處當成終點。陣列後方仍可有其他 Element，只是不屬於該 C String 的內容。

## 3.3 何謂有效 C String

從某個 `char` Pointer 起算，若在可存取的 Character array 範圍內存在第一個 Null character，則該 Sequence 可作為 C String。這個定義同時依賴：

- Pointer 指向仍在 Lifetime 內的 Object。
- 從 Pointer 到 Terminator 的每個 Character 都可讀取。
- Terminator 出現在 Object boundary 之前。

只有 `char *` 不足以證明任一條件。以下 Buffer 不是 C String：

```c
char field[4] = {'T', 'E', 'S', 'T'};
```

它是合法 Character array，但沒有 Terminator。對它呼叫 `strlen(field)` 會讓函式繼續讀出陣列外；C17 不規定結果必須是 4、必須 Crash 或必須在隔壁物件找到 0。

## 3.4 String literal 與 Character array

String literal `"mode"` 表示含有 `m`、`o`、`d`、`e` 與尾端 Null character 的 Array。普通 String literal 在 C17 中是 `char` Array，不是 `const char` Array；然而嘗試修改其 Element 是 UB。因此介面上應使用 `const char *` 表達只讀意圖：

```c
const char *const mode_name = "mode";
```

Literal 具有 Static storage duration，Pointer 在整個程式執行期間不會因離開 Block 而 Dangling。但 Implementation 可合併相同 Literal，且是否為不同 Object 不應成為程式邏輯。

以下宣告不同：

```c
char modifiable[] = "mode";       /* creates a modifiable array copy */
const char *view = "mode";        /* points at an unmodifiable literal */
```

`modifiable` 的 Extent 是 5，包含 Terminator，可以安全修改現有 Element；是否仍保持有效 String，則取決於修改後 Boundary 內是否保留 Terminator。

---

# 4. Language Perspective

## 4.1 `sizeof` 與 `strlen` 回答不同問題

```c
char label[] = "ADC";
```

在這個 Scope：

- `sizeof(label)` 是 Array object 的 Capacity：4 個 `char` Element。
- `strlen(label)` 是第一個 Null character 前的 Length：3。
- `sizeof("ADC")` 也是 4，因為 Operand 仍是 Literal Array。

但在函式參數中：

```c
void inspect(const char label[])
{
    /* label has been adjusted to const char *. */
}
```

`sizeof(label)` 是 Pointer size；它不是字串 Length 或 Caller Capacity。Array parameter adjustment 已在 Chapters 04–05 說明，String API 仍必須另帶 Capacity / Length，或要求 Caller 提供一個已驗證的 C String。

`strlen` 不知道 Capacity，也沒有「最多掃描 N 個」的參數。它只能在前置條件成立時使用。POSIX 的 `strnlen` 常見但不是 C17 Standard Library function；若專案需要可攜的 Bounded scan，應提供有明確命名、Status 與測試的本地實作。

## 4.2 Exact-size 初始化可能沒有 Terminator

C 允許下列初始化：

```c
char field[3] = "ABC";
```

因為已知 Extent 只容納三個非零 Character，尾端 Terminator 不會放入 `field`。這是合法 Character array，但不是 C String。部分 Compiler 會警告，不能依賴每個設定都診斷。

較清楚的寫法是依資料模型選擇：

```c
char text[] = "ABC";                 /* capacity 4, valid C string */
char fixed_field[3] = {'A', 'B', 'C'}; /* fixed-width non-string field */
```

這也說明「由 Literal 初始化」不等於結果必然可當 String；仍要看 Destination extent。

## 4.3 Embedded Null 與 Literal concatenation

Literal 可以內含 Null character：

```c
const char data[] = "A\0B";
```

`sizeof(data)` 是 4：`A`、Null、`B`、隱含的尾端 Null；`strlen(data)` 是 1。若 Protocol 需要後面的 `B`，就不能用 C String length 表達整份資料。

相鄰 String literal 會在 Translation phase 串接：

```c
const char message[] = "sensor=" "ready";
```

這適合拆行或組合 Compile-time message。Hexadecimal escape 會盡可能吞入後續 Hex digit，因此 `"\x41B"` 不等於可讀性上直覺的 `"A" "B"`。需要隔開時使用相鄰 Literal 邊界，例如 `"\x41" "B"`，並確認 Character set 與目標值前提。

## 4.4 Copy contract：Source length、Destination capacity、Terminator

安全 Copy 至少要回答：

- Source 是已終止 String，還是 Length-delimited Character sequence？
- Destination capacity 是多少 `char` Element？
- 是否允許 Truncation？
- Input / Output 是否可重疊？
- Failure 時 Destination 保持不變、清空，或含部分結果？

對已知 `source_length` 的情況，可避免先做 `source_length + 1`：

```c
/* Conceptual fragment: destination needs room for the terminator. */
if (source_length >= destination_capacity) {
    return COPY_INSUFFICIENT_CAPACITY;
}

copy_characters(destination, source, source_length);
destination[source_length] = '\0';
```

條件 `source_length < destination_capacity` 同時保證 Terminator Index 合法，也避免 `source_length + 1` 先 Overflow。底層 Copy 還必須符合重疊契約；若允許重疊，使用具相應語意的 Operation，而非偷偷依賴 Forward loop。

## 4.5 Standard String API 的關鍵前置條件

`strlen(source)` 要求 `source` 指向有效 C String。

`strcpy(destination, source)` 要求 Source 有 Terminator、Destination 足以容納含 Terminator 的結果，且兩者不可不合法重疊。Signature 沒有 Capacity，因此 API 無法自行驗證 Destination。

`strcat(destination, source)` 還要求 Destination 原本已是有效 C String，並有足夠空間容納原 Length、Source 與新 Terminator。反覆 Concatenation 也可能反覆掃描 Destination。

`strncpy(destination, source, n)` 常被誤解。它的實際重點是：

- 若 Source 前 `n` 個 Character 內沒有 Null，Destination 不會自動得到 Terminator。
- 若 Source 提早結束，函式會用 Null character Padding，直到總共寫入 `n` 個 Element。
- `n` 是最大讀寫語意的一部分，不是 Destination capacity 的自動發現機制。

因此 `strncpy` 適合某些固定寬度欄位語意，但不是普遍的「安全字串複製」。若專案採用其他非標準 API，例如 `strlcpy`，必須明確記錄 Availability、Return semantics 與 Truncation policy。

## 4.6 `snprintf` 的回傳值

在提供完整相應功能的 C Library 上，`snprintf` 可把 Capacity 傳入 Formatting operation。非負回傳值表示「若空間足夠，本來會寫出的 Character 數量」，不含尾端 Terminator。因此正確判定順序是：

```c
/* Conceptual fragment. */
const int result = snprintf(destination, capacity, "%s", source);

if (result < 0) {
    return FORMAT_ENCODING_ERROR;
}

if ((size_t)result >= capacity) {
    return FORMAT_TRUNCATED;
}
```

必須先檢查負值，再 Cast 成 `size_t`。若先轉 Unsigned，負錯誤碼會變成很大的數。即便使用 `%s`，`source` 仍須是有效 C String；Capacity 只保護 Destination，不會替 Source 建立 Terminator。

在 Freestanding implementation 或精簡 Embedded C Library，`snprintf` 的 Availability、Floating-point formatting、Code size 與執行時間都要查 Toolchain 文件，不可只因它屬於 Hosted C 的常見介面就假設 Firmware 一定可用。

## 4.7 Encoding、Multibyte sequence 與人類字元

C String 是以 Null character 結束的 `char` Sequence，不自動等於 ASCII、UTF-8 或任何特定自然語言文字。Source / Execution character set、Locale 與 Multibyte encoding 由 Implementation 和執行環境共同決定。

在採用 UTF-8 且一個 C byte 為 8 bits 的平台上，`strlen` 計算 Null 前的 Code unit / byte 數，不是 Unicode Code point 數，也不是使用者看到的 Grapheme cluster 數。按 `strlen` 結果任意截斷，可能切在 Multibyte sequence 中間。Protocol 與 UI 應分開定義：

- Storage capacity 的單位。
- Wire encoding。
- 是否要求輸入 Well-formed。
- Length 是 Byte、Code point 還是顯示欄位。

本章不實作完整 Unicode 處理；重要的是不要把「Null-terminated」誤當成「Encoding valid」。

---

# 5. Compiler Perspective

Compiler 可把某些 Standard String function 視為 Builtin，依其前置條件進行 Constant folding、Loop transformation、Vectorization 或呼叫替換。例如 Compile-time 已知 Literal 的 Length 可能直接成為常數；小型 Copy 可能 Inline 成數次 Load / Store。

這些最佳化不會降低契約要求。相反地，Compiler 可以假設傳給 `strlen` 的 Pointer 最終會在合法範圍遇到 Terminator；若實際沒有，程式已進入 UB，不能用 Debug build 的偶然掃描結果預測最佳化版本。

相同內容的 String literal 是否合併，由 Implementation 決定。以下 Pointer 比較不應用來判斷字串內容：

```c
/* Wrong mental model: pointer identity is not string equality. */
if (left == right) {
    /* This only compares addresses. */
}
```

內容比較需使用具有明確終止或 Length contract 的方法。Pointer 相等只能說位址值相等，不代表不同地址的內容不同。

Compiler warning 可抓出部分 Literal overflow、Format mismatch 或明顯 Missing terminator，但跨 Function / Translation Unit 的 Capacity 通常仍需要契約、Static analysis 與測試。Formatting warning 也依 Format literal 是否可見、Toolchain 設定與 Attribute 支援而異。

---

# 6. CPU / Memory Perspective

典型 `strlen` 從起點向高位址依序讀取，直到遇到值為 0 的 `char`。實作可能一次處理一個 Element，也可能使用 Word-wide、Vector instruction 或專用 Library routine；C17 不規定確切 Instruction sequence。

因此 Null-terminated model 有兩個成本特徵：

- Length query 是 Scan，若沒有另存 Length，通常與 String length 成正比。
- Worst-case 讀取範圍由 Terminator 位置決定；若契約破壞，Scan 可能跨越 Object boundary。

高效 Library 可能進行較寬 Load，但合格實作仍須對所有符合前置條件的輸入呈現正確 C 語意。Firmware 作者不應自行以未對齊 Word Pointer 讀取或越過 Object boundary，只為模仿最佳化版本；這會引入 Alignment、Effective type、Page / MPU boundary 與額外讀取問題。

在有 Cache 的系統，Sequential scan 通常有良好 Spatial locality，但仍受 External memory、Cache line、Bus contention 與 DMA 影響。在沒有 Cache 的 MCU，Flash wait state 或外部記憶體也可能主導成本。任何 Cycle、Energy 或 ISR latency 結論都應在目標平台量測。

---

# 7. Embedded Engineering Perspective

## 7.1 Receive buffer 要主動建立終止條件

Length-delimited I/O 不應假裝成 String API。若容量為 `capacity`，一種策略是最多接收 `capacity - 1` 個 Character，再由程式寫入 Terminator：

```c
/* Conceptual fragment: capacity has already been checked as nonzero. */
const size_t received = uart_receive(buffer, capacity - 1U);
if (received > (capacity - 1U)) {
    return UART_CONTRACT_BROKEN;
}

buffer[received] = '\0';
```

先確認 `capacity != 0U` 才能計算 `capacity - 1U`。若 Protocol 允許完整填滿 Buffer，則不要硬塞 Terminator；應保留 Length-delimited representation，或使用另一個多一格的 Staging buffer。

## 7.2 固定寬度欄位不一定是 String

Flash metadata、EEPROM record 或 Network header 常有 `char name[16]` 欄位。規格可能定義：

- Null-terminated，剩餘空間不指定。
- Null-padded 固定欄位。
- Space-padded 固定欄位。
- 恰好 16 個 Encoding unit，另有 Length field。

只有第一種可直接在已驗證 Terminator 後當 C String。其他格式應先以 Field width 解析，再轉成容量足夠的本地 C String；不能對映射結構中的欄位直接 `strlen`。

## 7.3 Logging 與 Formatting 也是資源問題

`snprintf` 可改善 Destination bounds，但不自動解決：

- Source 缺少 Terminator。
- Format string 來自不受信任輸入。
- Truncation 破壞 Audit message 的唯一性。
- 在 ISR 中執行時間過長或 Library 使用 Lock。
- 啟用 Floating-point format 造成顯著 Code size。
- 多 Task 共用 Static formatting buffer 造成 Race 或覆寫。

Embedded logging API 應定義 Context、最大長度、Truncation marker、Concurrency、Backpressure 與敏感資料政策。這些是系統契約，不是 C String 本身能表達的能力。

## 7.4 Text 與 Binary API 分流

Protocol packet、Compressed data、Cryptographic key 與 Firmware image 都可能包含 Zero octet，應使用 `uint8_t *` / `unsigned char *` 加明確 Byte count，而非 `char *` 加 `strlen`。若 Protocol 明確以 8-bit Octet 定義，平台需驗證 Exact-width type 與 `CHAR_BIT` 前提。

相反地，真正 Text API 應記錄 Encoding 與 Terminator policy。Type 不能完整表達 Encoding，但名稱、文件、Validation function 與 Module boundary 可以防止模型混用。

---

# 8. Safety / Security Perspective

## 8.1 Missing terminator 會把讀取變成無界搜尋

未受信任 Buffer 在驗證前不是 C String。先呼叫 `strlen` 再比較 Length 已經太晚：

```c
/* Wrong: strlen may already read outside packet. */
if (strlen(packet_field) > field_capacity) {
    return INVALID_FIELD;
}
```

正確方向是在已知 Capacity 內找 Terminator；找不到就回報 `UNTERMINATED`。Bounded search 的回傳應區分「找到、Length 為多少」與「在 Capacity 內找不到」，不要讓兩者共用模糊 Sentinel。

## 8.2 Off-by-one 與 Truncation policy

若有效內容最多 `N` 個 Character，Destination 通常至少需要 `N + 1` 個 `char` Element 才能成為 C String。與其先算可能 Overflow 的 `length + 1`，可用 `length < capacity` 建立 Terminator 空間。

Truncation 不是天然安全。Device identifier、路徑、Command、Access-control label 或 Hash text 被截短後，可能與另一個值碰撞。API 應明確選擇：

- 拒絕並保持 Output 不變。
- 截斷、保證終止，並回傳可辨識的 Status。
- 先回報所需大小，由 Caller 重試。

不可靜默截斷再回報成功。

## 8.3 Format string injection

```c
/* Wrong: untrusted text is interpreted as a format string. */
printf(received_text);
```

若輸入含 `%` conversion，Library 會依 Format string 嘗試取額外 Argument，可能造成資訊洩漏或記憶體破壞。至少應使用固定 Format，例如 `printf("%s", received_text)`；但這仍要求 `received_text` 已是有效 C String，且沒有解決 Log injection、敏感資料與執行 Context 問題。

## 8.4 Character classification 的負值陷阱

`<ctype.h>` 的 Classification function 接受的值必須是 `EOF`，或可表示為 `unsigned char` 的值再轉成 `int`。若 plain `char` 為 Signed，直接傳入負值可能是 UB：

```c
/* Conceptual fragment: cast through unsigned char before promotion. */
if (isalpha((unsigned char)text[index]) != 0) {
    accept_letter();
}
```

這個 Cast 不是 Encoding validation；它只是滿足 Classification API 的值域契約。

## 8.5 Compare 與驗證要使用同一資料模型

若一條路徑用 Explicit length 比較完整 Binary field，另一條路徑用 C String comparison 在第一個 Zero 停止，攻擊者可能利用 Embedded Null 讓 Validation 與使用階段看到不同內容。Parser、Authorization、Storage 與 Logging 必須對 Length 與 Encoding 採用一致模型。

敏感文字的清除也不能只假設普通 `memset` 一定保留；Optimizer、平台提供的 Explicit-zero API 與 Secret lifetime 屬於後續 Security / Raw memory 章節。本章先要求不要建立多份不必要 Copy，並清楚記錄 Ownership。

---

# 9. Code Examples

除本節連結的完整檔案外，本章其他 Code fence 都是 Conceptual fragment，用來聚焦單一規則，不宣稱可獨立編譯。

## 9.1 在 Capacity 內搜尋 Terminator

[完整範例：bounded_length.c](../../../code/Volume02/Chapter06/bounded_length.c)

`c_string_length_bounded` 只讀取 `accessible_count` 個 Element；找到 Null 才輸出 Length，找不到則回傳 `UNTERMINATED` 並保持 Output 不變。它不冒充 C17 的 `strlen`，而是把 Capacity 納入 API。

## 9.2 從 Length-delimited input 建立 C String

[完整範例：copy_text.c](../../../code/Volume02/Chapter06/copy_text.c)

範例先用 `source_character_count < destination_capacity` 保留 Terminator 空間，再用允許重疊的 `memmove` Copy 已知數量，最後明確寫入 Null。Source / Destination Pointer 在這個 API 中都要求 Non-null，即使 Character count 是 0。

## 9.3 Literal view 與可修改陣列

[完整範例：literal_and_array.c](../../../code/Volume02/Chapter06/literal_and_array.c)

`literal_view` 只讀取 String literal；`modifiable_copy` 則是由 Literal 初始化的獨立 Array，可以修改。`sizeof(modifiable_copy)` 驗證 Storage 包含 Terminator。

## 9.4 Binary Zero 不等於 Payload 結束

[完整範例：binary_payload.c](../../../code/Volume02/Chapter06/binary_payload.c)

Payload 的明確大小是 4，而第一個 Zero 位於 Index 1。範例顯示若誤用 Terminator model，只會看到前一個 Element；Binary API 必須保留完整 Byte count。

## 9.5 檢查 `snprintf` Error 與 Truncation

[完整範例：snprintf_checked.c](../../../code/Volume02/Chapter06/snprintf_checked.c)

範例先處理負回傳值，再轉成 `size_t` 與 Capacity 比較。它是 Hosted-style C17 範例；實際 Firmware 使用前仍須驗證目標 C Library 的 Availability、Code size、Thread / ISR contract 與 Formatting feature。

---

# 10. Common Mistakes

## 10.1 把所有 `char[]` 當 C String

Character array 可能沒有 Terminator，也可能是固定寬度或 Binary data。只有在可存取邊界內找到 Null，才滿足 String API 前置條件。

## 10.2 接滿 Buffer 後才補 Terminator

若 `received == capacity`，`buffer[received] = '\0'` 寫到 one-past。要保留一格、使用更大的 Staging buffer，或維持 Length-delimited representation。

## 10.3 用 `sizeof(pointer)` 當 Capacity

Array 傳入函式後已調整為 Pointer。Capacity 必須由 Caller 另傳，不能從 Pointer size 推回。

## 10.4 修改 String literal

```c
/* Wrong: modification has undefined behavior. */
char *mode = "safe";
mode[0] = 'S';
```

要修改就建立 `char mode[] = "safe";`；只讀 View 則使用 `const char *`。

## 10.5 認為 `strncpy` 永遠補 Null

當 Source 在前 `n` 個 Character 內沒有 Terminator，Destination 不會自動終止。手動補 `destination[n]` 又要求 Destination 至少有 `n + 1` 空間，且可能改變固定欄位語意。

## 10.6 先 Cast `snprintf` 回傳值

負的 `int` Encoding error 轉為 `size_t` 後會成為很大的數。先判斷 `< 0`，再做 Unsigned comparison。

## 10.7 用 `strlen` 計算 Binary packet

Zero octet 是合法 Binary data。`strlen` 只表示 C String 的 Terminator model，無法取代 Protocol length。

## 10.8 認為 Length 等於可顯示字元數

在 Multibyte encoding 中，`strlen` 計算的是 Null 前的 `char` Element 數。它不驗證 Encoding，也不計算 Code point 或 Grapheme cluster。

## 10.9 直接把 Signed `char` 傳給 `isalpha`

當值為負且不是 `EOF` 時，不符合 `<ctype.h>` 契約。先轉成 `unsigned char` 再 Promotion 到 `int`。

## 10.10 以 Pointer equality 比較內容

兩個不同地址可以有相同文字，相同 Literal 也可能被合併。內容相等與 Object identity 是兩個問題。

---

# 11. Undefined / Implementation-defined Behavior

| 類別 | 本章情境 | 工程含義 |
|---|---|---|
| Standard-defined | C String 由 Null character 結束，Length 不含 Terminator | Capacity 通常至少要能容納 Length 加一個 `char` Element |
| Standard-defined | `sizeof(char) == 1`，三種 Character type 占相同 Storage size | 單位是 C byte，不等於保證 8-bit Octet |
| Implementation-defined | Plain `char` 表現為 Signed 或 Unsigned range | 不用 `char` 保存可攜的 0..255 數值假設 |
| Implementation-defined / environment-defined | Execution character set、Multibyte encoding、Locale capability | Character code 與使用者文字語意需由平台契約補充 |
| Unspecified | 相同內容 String literal 是否代表同一 Object | 不用 Literal Pointer identity 判斷內容 |
| Undefined behavior | 嘗試修改 String literal | 使用 `const char *` View；需要修改則建立 Array copy |
| Undefined behavior | `strlen`、`strcpy` 等未在 Object boundary 內找到 Source Terminator | 未受信任 Buffer 先做 Bounded validation |
| Undefined behavior | Destination 太小或不符合 String Copy / Concatenation 的重疊契約 | Capacity、所需空間與 Overlap 都是前置條件 |
| Undefined behavior | 對非 `EOF` 且不可表示為 `unsigned char` 的負值呼叫 Character classification | 對 plain `char` 先 Cast 為 `unsigned char` |
| Common implementation | ASCII、8-bit byte、Literal 放在唯讀區、Library 使用 Word-wide scan | 常見但不能當作所有 C17 Target 的語言保證 |
| Platform-specific | Freestanding Library 子集、Formatting feature、Thread safety、ISR latency | 查 Toolchain / RTOS 文件並以 Target test 驗證 |

「String literal 在 Flash，所以寫入一定 HardFault」只是特定 Linker / MPU 配置的可能結果。C17 層級已經把修改定義為 UB；有些目標可能 Fault，有些可能靜默破壞共享 Literal，另一些結果還可能受最佳化影響。

---

# 12. Best Practices

- 先判斷資料模型：C String、Length-delimited text、Fixed-width field 或 Binary payload。
- 使用 `char` 表達文字，使用 `unsigned char` 或有明確平台前提的 Exact-width type 表達 Raw byte / Octet。
- 在 API 名稱中標明 `capacity`、`character_count`、`byte_count` 與 `string_length` 的單位。
- 未受信任 Buffer 先在已知 Capacity 內找 Terminator，再交給 `strlen` / `%s` 等 String-only API。
- 使用 `length < capacity` 確保有 Terminator 空間，避免先做可能 Overflow 的 `length + 1`。
- String literal 透過 `const char *` 讀取；需要可修改內容就建立 Array。
- Copy / Append API 明確定義 Source termination、Destination capacity、Overlap、Truncation 與 Failure postcondition。
- 不把 `strncpy` 當成普遍安全替代品；按實際 Fixed-field 或 C String 需求選 API。
- 檢查 `snprintf` 時先處理負值，再比較非負結果與 Capacity。
- Format string 固定在程式中，不直接執行不受信任文字。
- 對 `<ctype.h>` 傳值前先經 `unsigned char` 正規化，除非值明確是 `EOF`。
- 文字 Protocol 明確記錄 Encoding；不要以 `strlen` 推導人類可見字元數。
- 在 Embedded Target 驗證 Library Availability、Stack / Code size、Worst-case scan、Lock 與 ISR policy。
- Boundary tests 至少涵蓋 Empty、Capacity 1、剛好容納、少一格、Missing terminator 與 Embedded Null。

---

# 13. Interview Questions

## Q1：`char buffer[8]` 是否一定是 C String？

不是。它只是 8 個 `char` Element 的 Array。只有在 Lifetime 有效且可存取範圍內存在 Null character，從相應起點開始的 Sequence 才能作為 C String。初始化與先前寫入決定 Terminator 是否存在。

## Q2：`sizeof("abc")` 與 `strlen("abc")` 各是多少？

前者是 4 個 `char` Element，包含 Literal 的尾端 Null；後者是 3，不含 Terminator。回答還要指出 `sizeof` 的單位是 C byte，而運算元若已是 Pointer，結果不再是 Array capacity。

## Q3：`char text[3] = "abc";` 合法嗎？它是 String 嗎？

在 C17 中可形成三個 Character 的 Array，但沒有空間放尾端 Null，因此不是有效 C String。Compiler 可能警告；後續不能把它交給要求 Terminator 的 API。

## Q4：String literal 在 C 中是 `const char[]` 嗎？

普通 String literal 的型別是 `char` Array，但修改其 Element 是 UB。工程介面仍應用 `const char *` 表達只讀；需要修改則用 Literal 初始化獨立 `char[]`。

## Q5：`strncpy` 為何可能產生未終止結果？

若 Source 前 `n` 個 Character 沒有 Null，它會寫入 `n` 個 Character而不附加 Terminator；若 Source 較短，才會用 Null Padding 到 `n`。它的語意更接近受限／固定寬度 Copy，不是「永遠終止的 `strcpy`」。

## Q6：如何正確判斷 `snprintf` 是否截斷？

先檢查回傳 `int` 是否小於 0；若非負，轉為 `size_t` 後判斷是否大於等於 Destination capacity。相等也代表 Terminator 所需空間不足，結果已截斷。

## Q7：為何 `strlen` 不能計算 UTF-8 使用者名稱有幾個字？

它只計算第一個 Null 前的 `char` Element 數。在常見 8-bit UTF-8 平台等同 Byte / Code-unit count，不是 Unicode Code point 或 Grapheme cluster，且不驗證 Sequence well-formedness。

## Q8：接收 API 回傳 `received == capacity` 時，如何建立 C String？

不能寫 `buffer[received] = '\0'`，那是 one-past。選擇包括：一開始只允許接收 `capacity - 1`、使用容量多一格的 Staging buffer，或維持 Pointer + Length representation 而不建立 C String。選擇由是否允許 Truncation 與 Protocol contract 決定。

---

# 14. Exercises

## Easy

### E1

列出 `""`、`"A"`、`"A\0B"` 的 `sizeof` 與 `strlen`，並畫出每個 Array 的 Element。說明為何最後一個 Literal 有兩個值為 0 的 Element。

### E2

修正一段在 `received == capacity` 時越界補 Terminator 的 UART 程式。分別提出「保留一格」與「維持 Length-delimited」兩種設計。

## Medium

### M1

設計 `fixed_field_to_string`，輸入 Pointer + Field width，輸出 Pointer + Capacity + Length。處理提前 Null、完全無 Null、Empty field、Destination 不足與 Input / Output overlap policy。

### M2

為 Bounded length function 建立 Boundary tests：Capacity 0、1、Terminator at index 0、Terminator at last accessible index、Missing terminator、Null Pointer 與 Failure output preservation。

## Hard

### H1

審查一個使用 `strncpy(destination, source, sizeof(destination))` 的模組。列出 Source 過長、Null padding 成本、Destination termination、Overlap、Source validity 與 Truncation ambiguity，並設計替代 API。

### H2

為 UTF-8 Device name 定義完整契約：Wire byte limit、Storage capacity、Well-formed validation、顯示長度政策、截斷位置、Normalization 假設與 Log escaping。指出哪些不是 `strlen` 能回答的問題。

## Interview Challenge

### I1

某認證流程先用 `strcmp(user_input, "admin")` 驗證，再把 `user_input` 與外部 Length 傳給另一模組。分析 Missing terminator、Embedded Null、不同 Length model、Lifetime、Logging 與 Parser differential 風險，並提出單一一致的資料契約。

---

# 15. Review Checklist

- [ ] 我能分辨 `char`、`signed char` 與 `unsigned char`。
- [ ] 我不假設 plain `char` 的 Signedness。
- [ ] 我知道 `sizeof(char) == 1` 不等於一個 byte 必為 8 bits。
- [ ] 我知道 `uint8_t` 只在有 Exact 8-bit type 時才存在。
- [ ] 我能分辨 Null character、`'0'`、Null Pointer 與 Empty string。
- [ ] 我能說明有效 C String 所需的 Lifetime、Accessibility 與 Terminator。
- [ ] 我不把任意 `char[]` 或接收 Buffer 直接當 C String。
- [ ] 我知道 String literal 可讀但修改是 UB。
- [ ] 我能分辨 Literal view 與可修改 Array copy。
- [ ] 我知道 `sizeof`、Length、Storage used 與 Capacity 的差異。
- [ ] 我知道 `char field[3] = "ABC"` 沒有 Terminator。
- [ ] 我不在 Pointer parameter 上用 `sizeof` 推回 Capacity。
- [ ] 我會在已知 Capacity 內找 Terminator，再呼叫 String-only API。
- [ ] 我會用 `length < capacity` 保留 Terminator 空間。
- [ ] 我知道 `strncpy` 不保證所有結果都終止。
- [ ] 我檢查 `snprintf` 時先處理負值。
- [ ] 我不把未受信任輸入當 Format string。
- [ ] 我傳給 `<ctype.h>` 前會處理 plain `char` 的負值風險。
- [ ] 我知道 Embedded Null 會讓 C String 與 Binary length 分歧。
- [ ] 我不把 `strlen` 當成 Unicode 字元計數或 Encoding validation。
- [ ] 我會在目標平台驗證 C Library、Code size、Latency 與 Context 限制。

---

# 16. Summary

本章最重要的 Mental Model 是：

> **C String 是一份跨越 Pointer、可存取 Capacity 與 Null terminator 的契約；只看到 `char *`，不能證明 String 存在。**

安全的輸入推理鏈是：

```text
pointer + accessible capacity
    -> validate lifetime and pointer contract
    -> search only within capacity
    -> terminator found
    -> string length established
    -> call string-only operation
```

安全的輸出推理鏈是：

```text
source character count + destination capacity
    -> require length < capacity
    -> copy under explicit overlap policy
    -> write terminator in bounds
    -> report success / truncation distinctly
```

必須保留的結論：

- `char` 的大小是一個 C byte；Plain `char` Signedness 與 Character encoding 不是固定的跨平台事實。
- Null character 是值 0 的 Character，不是 `'0'` 或 Null Pointer。
- Character array 可以不是 String；C String 必須在 Object boundary 內有 Terminator。
- String literal 在 C17 是 `char` Array，但修改它是 UB；只讀介面使用 `const char *`。
- `sizeof` 可在 Array type 尚存時求 Capacity；`strlen` 在有效 String 上求不含 Terminator 的 Length。
- `strncpy` 不保證所有輸出都有 Terminator；`snprintf` 也要檢查負值與 Truncation。
- Binary payload 的 Zero 是資料，不是通用結束標記。
- Multibyte Encoding 的 Storage length、Code point 與可見字元是不同單位。
- Embedded 系統還要把 Library availability、Worst-case scan、Code size、Concurrency 與 ISR policy 寫入契約。

下一章將進入 Structure、Union、Enum、`typedef` 與 Data modeling，說明如何把多個欄位組成具有狀態、Variant 與 Invariant 的型別，同時正確面對 Padding、Alignment 與 Representation boundary。

---

# Further Reading

- ISO/IEC 9899:2018：Character type、String literal、Initialization、String handling 與 Formatted I/O 規則。
- CERT C：Null termination、String bounds、Character classification、Format string 與 Integer conversion 相關規則。
- MISRA C：Character type、String handling、Library use 與 Array boundary 相關指引；實際採用以專案版本與 Compliance plan 為準。
- 目標 C Library 文件：Freestanding support、`snprintf` feature、Thread safety、Reentrancy、Code size 與 Worst-case behavior。
- 目標 Compiler 文件：Plain `char` Signedness 選項、Execution character set、Format diagnostics 與 Builtin optimization。
- [Volume 02 Chapter 04 — Pointer + Count 與 API contract](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 05 — Array extent、Capacity 與 Boundary](Chapter05-Arrays-and-Multidimensional-Arrays.md)。
