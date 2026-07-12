---
title: "Chapter 07 — Structure、Union、Enum、typedef 與資料建模"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 07 — Structure、Union、Enum、typedef 與資料建模

> Data model 不只是把欄位放在一起；它要讓「哪些狀態有效、哪個 Variant 目前有效、誰擁有間接資源」都能被程式與審查者推理。

---

## Learning Objectives

完成本章後，你應該能夠：

- 使用 Structure 將相關欄位組成一個有 Invariant 的 Object。
- 正確使用 Aggregate、Designated initializer、Assignment 與 Return by value。
- 解釋 Structure member order、Padding、Alignment、`sizeof` 與 `offsetof` 的界線。
- 說明為何不能用 Raw Structure bytes 當成可攜式 Wire / Storage format。
- 分辨 Structure value copy 與 Pointer member 所造成的 Shallow copy。
- 使用 Tagged union 表達 Variant，並在存取前驗證 Discriminant。
- 說明 Union inactive-member access、Common initial sequence 與 Type punning 的可攜性風險。
- 使用 Enum 表達有限狀態，同時驗證外部輸入與非法值。
- 不假設 Enum 的 Size、Signedness 或 ABI representation。
- 說明 `typedef` 建立 Alias，而非新的不相容型別。
- 理解 Tag、Member 與 Ordinary identifier 的 Namespace 差異。
- 判斷 Flexible array member 的配置、Overflow 與 Lifetime 契約。
- 從 Compiler、CPU、Embedded、Safety 與 Security 角度審核 Data model。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Object、Type 與 Lifetime](Chapter01-Variables-Objects-Types-and-Values.md)。
- [Volume 02 Chapter 02：Integer conversion 與 Overflow](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)。
- [Volume 02 Chapter 04：API contract 與 Value / Pointer parameter](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 05：Array、Extent 與 Structure 內的陣列](Chapter05-Arrays-and-Multidimensional-Arrays.md)。
- [Volume 02 Chapter 06：Character field 與 C String boundary](Chapter06-Character-Data-C-Strings-and-Null-Termination.md)。
- [Volume 01 Chapter 03：Memory 與 Data layout](../../Volume01-Computer-Fundamentals/Part03-Process-Memory/Chapter03-Memory-Address-Space-and-Data-Layout.md)。

本章建立 C17 Data-modeling 規則。Strict aliasing、Effective type、Packing、Endian、Raw serialization 與 MMIO register mapping 的深入做法分別留給 Volume 03 與 Volume 04。

---

# 1. Motivation / Why This Matters

Firmware 很少只處理孤立整數。Sensor reading 同時有 Channel、Value、Timestamp 與 Validity；Command 同時有 Kind 與對應 Payload；Driver context 同時有 State、Buffer view、Callback 與 Ownership。

若這些資料用互不相干的變數傳遞，呼叫端很容易組出不一致狀態：

```c
/* Conceptual fragment: relationships are only implied. */
void publish(int kind, uint32_t code, int32_t sample, bool valid);
```

當 `kind` 表示 Fault 時，`sample` 是否仍有意義？`valid == false` 時 `code` 能否讀取？這些問題沒有被型別組織。

Structure、Union 與 Enum 能把關係搬進資料模型：

- Structure 表示多個欄位同時存在。
- Union 表示多個 Representation 共用 Storage，但同一時間通常只有一個 Variant 有效。
- Enum 為有限狀態命名。
- `typedef` 為既有型別提供 Domain 名稱。

但語法不會自動建立正確 Invariant。沒有 Tag 的 Union、未驗證的 Enum、含 Pointer 的盲目 Structure copy，以及直接傳送 Padding bytes，都會把看似清楚的模型變成安全缺口。

---

# 2. Mental Model

把 Structure 視為一個外層 Object，內含依宣告順序排列的 Member subobject：

```text
Conceptual only — offsets are intentionally not fixed

struct record object
+---------+---------+-------------+---------+
| member0 | padding |   member1   | padding |
+---------+---------+-------------+---------+
^                                           ^
structure address                           sizeof(struct record)
```

C17 保證指向 Structure 的 Pointer 經適當轉換可指向第一個 Member，第一個 Member 前沒有 Unnamed padding；非 Bit-field Member 與承載 Bit-field 的 Storage unit 位址依宣告順序遞增。Implementation 可在 Member 之間及尾端加入 Padding，以滿足 Alignment 或 ABI。圖中的實際 Offset、Padding 與大小必須由目標 Implementation 決定。

Union 則讓所有 Member 共用同一段 Storage：

```text
union payload storage
+----------------------------------+
| sample OR fault OR raw view ...  |
+----------------------------------+
^ every member begins at union address
```

真正安全的 Variant 通常需要外部 Tag：

```text
tag = SAMPLE  -> only payload.sample is part of the model
tag = FAULT   -> only payload.fault is part of the model
invalid tag   -> reject before member access
```

`typedef` 最後只替型別取別名：

```text
typedef uint32_t device_id_t

device_id_t and uint32_t remain compatible types
```

它改善可讀性，卻不會像某些語言的 Strong typedef 自動阻止把 `device_id_t` 與其他 `uint32_t` 相加或互相指定。

---

# 3. Fundamental Concepts

## 3.1 Structure definition 與 Member

```c
struct sensor_record {
    uint32_t sequence;
    int32_t value;
    bool valid;
};
```

`struct sensor_record` 是型別名稱，其中 `sensor_record` 位於 Tag namespace。每個完整 Object 同時包含三個 Member subobject。以 `object.member` 存取 Object，以 `pointer->member` 存取 Pointer 所指 Structure；後者對應先 Dereference 再取 Member。

不同 Structure 的 Member 可使用相同名稱，因為 Member name 在各自 Structure / Union 中有自己的作用範圍。Tag 與 Variable 等 Ordinary identifier 也位於不同 Namespace，因此 `struct device` 與變數 `device` 可以同時存在；可讀性仍要由團隊 Style 控制。

只有宣告 `struct context;` 可建立 Incomplete structure type。此時可宣告指向它的 Pointer，但不能建立 Object、取 `sizeof` 或存取 Member。這是 Opaque handle 的基礎，完整 Header / Translation unit 設計在 Chapter 09 深入。

## 3.2 Aggregate initialization

Designated initializer 直接指出 Domain field，降低宣告順序改變或欄位看錯的風險：

```c
const struct sensor_record record = {
    .sequence = UINT32_C(7),
    .value = -INT32_C(25),
    .valid = true
};
```

有 Initializer 時，未明確指定的剩餘 Member 會依 Aggregate initialization 規則初始化為 0 / Null-equivalent value。這不代表未初始化的 Automatic structure 自動清零。

Structure 可以 Assignment、作為 Parameter value 與 Function return type。語意是複製 Member value；Implementation 可用 Register、Memory copy 或其他符合 As-if rule 的方式實作，不能從 C 語法保證特定 Calling convention 或指令。

C17 不支援直接用 `==` 比較兩個 Structure / Union。逐欄位比較能表達 Domain equality；`memcmp` 比較 Object representation 可能把 Padding、不同但等價的 Representation 或未指定 bytes 納入，不是通用 Value equality。

## 3.3 Shallow copy 與 Ownership

若 Member 是 Array，Structure assignment 會複製 Array member 的 Element value。若 Member 是 Pointer，只複製位址值：

```c
struct buffer_view {
    uint8_t *data;
    size_t size;
};

struct buffer_view copy = original;
```

此後兩個 View 指向同一底層 Object。修改 `copy.size` 不影響 `original.size`，但透過任一 `data` 修改 Storage 會被另一 View 觀察到。這是 Shallow copy，不是錯誤本身；錯誤來自沒有定義 Ownership、Mutability、Lifetime 與 Concurrent access。

## 3.4 Layout、Padding 與 `offsetof`

`sizeof(struct T)` 包含所有 Member 以及必要的內部與尾端 Padding，讓 `struct T array[N]` 的每個 Element 都能正確對齊。不能假設 Size 等於各 Member `sizeof` 總和。

`offsetof(struct T, member)` 可取得符合條件 Member 的 Byte offset，結果型別是 `size_t`。它適合 Compile-time invariant 與 Container layout 檢查，但不會讓跨 Compiler ABI 自動一致。Bit-field 不能作為 `offsetof` 的 Member operand。

以下做法不可攜：

```c
/* Wrong model: host layout is not a wire format. */
send_bytes(&header, sizeof(header));
```

風險包括 Padding disclosure、Endian、Integer width、Enum representation、Alignment 與版本差異。Wire / Flash format 應逐欄位 Encode / Decode，明確定義 Byte order、Width、Range 與版本。

## 3.5 Flexible array member

C17 允許特定 Structure 的最後一個 Member 是 Incomplete array type：

```c
struct frame {
    size_t payload_size;
    uint8_t payload[];
};
```

這是 Flexible array member，不是 zero-length array extension。Structure 必須有超過一個 Named member，Flexible member 必須位於最後；`sizeof(struct frame)` 不包含任何 Payload element，且可能含尾端 Padding。

配置 `sizeof(struct frame) + payload_size` 前必須檢查加法 Overflow，取得的 Object 要有足夠 Storage，Pointer lifetime 與 Alignment 也要成立。不能宣告 Flexible-member structure 的 Array，也不能期待普通 Structure assignment 自動複製額外 Payload。動態配置與 Ownership 在 Volume 03 深入。

---

# 4. Language Perspective

## 4.1 Union 與 Active variant

Union 的大小足以容納其最大 Member，並滿足必要 Alignment；實際 Size 仍由 Implementation 決定。寫入某個 Member 後，該 Member 形成目前保存的 Value model：

```c
union payload payload;
payload.fault_code = UINT32_C(3);
```

C 對讀取另一個 Union member 有 Representation reinterpretation 規則，結果可能取決於 Representation，甚至遇到 Trap representation；不同用法還會碰到 Effective type 與跨 Translation unit 可見性問題。不要把它當成可攜的序列化或任意 Bit cast。

若目的是複製 Object representation 到另一個型別，使用符合大小與 Representation 前提的 `memcpy` pattern，並在 Volume 03 的 Effective type 章完整審核。若目的是 Domain variant，使用 Tagged union，且只依 Tag 存取對應 Member。

## 4.2 Common initial sequence

若 Union 包含多個 Structure，且它們具有符合規則的 Common initial sequence，C17 允許在 Union declaration 可見時檢查目前保存 Structure 的共同起始 Member。這是狹窄規則，不代表任意相似 Structure 都可 Alias，也不保證後續 Member、Padding 或 Wire layout 相同。

通用 Data model 通常比依賴此技巧更適合把共同欄位提升為明確 Header，再另放 Variant payload。

## 4.3 Enum 的能力與限制

```c
enum driver_state {
    DRIVER_STATE_RESET = 0,
    DRIVER_STATE_READY,
    DRIVER_STATE_FAILED
};
```

Enumerator 是型別為 `int` 的 Integer constant；C17 的 Enumerator value 必須落在 `int` 可表示範圍。不同 Enumerator 可明確指定相同值，因此 Enum 不自動保證一對一 mapping。

每個 Enumerated type 與某個 `char`、Signed integer type 或 Unsigned integer type 相容；選擇由 Implementation 決定，但必須能表示其 Member value。不要假設 `sizeof(enum T) == sizeof(int)`、一定 Signed，或能直接映射 Protocol field。

C 的 Enum variable 也可能因 Cast、記憶體破壞或外部輸入得到沒有對應 Enumerator 名稱的值。State machine 的 `switch` 仍要有 Invalid-state path。Wire decoder 應先在 Wire integer domain 驗證，再指定合法 Enumerator，而不是直接 Cast 後相信名稱集合。

## 4.4 `typedef` 是 Alias

```c
typedef uint32_t device_id_t;
typedef struct driver_context driver_context_t;
```

第一行不建立與 `uint32_t` 不相容的新型別；第二行替 Incomplete tagged type 提供 Alias。`typedef` name 位於 Ordinary identifier namespace，因此會和 Variable / Function name 互相遮蔽或衝突。

避免用 `typedef` 隱藏 Pointer ownership，例如 `typedef struct node *node_t;` 會讓 Call site 看不出 Value 是 Pointer。Opaque API 若採此風格，文件與命名必須足夠清楚；更直接的 `struct node *` 常較容易審核 Nullability 與 Lifetime。

## 4.5 Bit-field 的界線

Bit-field 可在 Structure 中宣告有限 bit 數的 Integer field，但 Allocation order、跨 Storage unit 行為、某些型別可接受性與 Plain `int` Signedness 含 Implementation-defined 部分；也不能對 Bit-field 取 Address。

因此不要只憑 C Bit-field declaration 映射 Network packet 或 MMIO register。這些領域需要明確 Mask / Shift、Endian、Access width 與硬體副作用契約，完整內容留到 Volume 04。

---

# 5. Compiler Perspective

Compiler 依 Target ABI 決定 Structure Alignment、Padding、Enum representation、Parameter passing 與 Return mechanism。小型 Aggregate 可能放入 Register，大型 Object 可能經 Memory 或隱藏 Return pointer 傳遞；這些都不是 C17 固定規則。

Member type 與 `const` / Alias information 能幫助最佳化，但 Packed extension、Address-taken member、`volatile` 或不明 Pointer alias 會改變策略。不要用 Source 外觀猜 Machine instruction 或 Cycle。

Padding byte 不代表可自由保存秘密或自訂旗標。Assignment、Initialization 與不同 Store sequence 對 Padding 的處理不應作為 Domain contract；以 Raw bytes Hash、Compare、Transmit 前應逐欄位建立 Canonical representation。

Compiler warning 可協助發現 Missing initializer、Enum conversion、Switch coverage、Padding 與 Format mismatch，但診斷能力和選項屬 Implementation。`_Static_assert` 可固定「專案真正需要」的 ABI 前提；若只是把某次 Compiler 結果寫死，則會降低可攜性而未必增加正確性。

---

# 6. CPU / Memory Perspective

CPU 以 Base address 加 Member offset 執行 Load / Store。Padding 常用來讓 Member 對齊自然 Access boundary；某些 CPU 對未對齊 Access 較慢、需多次 Bus transaction，或直接 Fault。具體行為由 ISA、Memory type 與 SoC 決定。

調整 Member order 可能改變 Size 與 Cache locality，但也可能破壞 ABI、Persisted format 或 Debug tooling。若 Layout 沒有外部承諾，可以量測後調整；若是 ABI boundary，先做版本與相容性設計。

Union 不會在 Runtime 自動記住最後寫入哪個 Member。Tag 是程式另存的資料；若 Tag 與 Payload 更新不是同一個同步契約，Interrupt / Thread 可能看到不一致 Pair。Atomicity、Ordering 與 Concurrency 留到 Chapters 08 與 Volume 04。

---

# 7. Embedded Engineering Perspective

## 7.1 Context object 集中模組狀態

Driver context 常用 Structure 聚合 Configuration、State、Buffers 與 Callback。這能支援多實例與可重入設計，但要明確分開：

- Owned storage 與 Borrowed view。
- Immutable configuration 與 Runtime state。
- ISR 與 Task 各自可修改的 Member。
- 初始化完成前、停止後與錯誤時的有效 Invariant。

只把 Global variables 搬進 Structure，不會自動解決 Race 或 Lifetime。

## 7.2 Wire、Flash 與 MMIO 不直接等同 C layout

Protocol header 與 Persistent record 需要固定版本、Width、Endian、Range 與 Integrity check。逐欄位 Decode 到內部 Structure，可在 Boundary 驗證後建立可信 Invariant。Raw Structure dump 會把 Compiler ABI 當格式，還可能洩漏 Padding。

MMIO register block 另有 `volatile`、Access width、Reserved bits、Read side effect 與 Ordering。即使 Vendor header 使用 Structure mapping，那也是平台 ABI / Compiler extension / Hardware contract 的組合，不是一般 C Structure 自動保證。

## 7.3 Enum 是內部狀態名，不是 Wire validation

Protocol 的 8-bit Command 可先保存在 `uint8_t`，用 `switch` 驗證，再轉成內部 Enum。這樣未知未來值、損壞資料與非法狀態有明確 Error path，也避免依賴 Enum ABI。

若 Enum 寫入 Flash 或跨 Firmware version，應固定外部 Encoding，而不是儲存 `sizeof(enum)` bytes。新增 Enumerator 時還要審查 Default behavior、Downgrade 與未知值轉送策略。

---

# 8. Safety / Security Perspective

- 外部 Tag / Enum value 先驗證，再選取 Union member。
- Tagged union 的 Constructor 同時設定 Tag 與對應 Payload，避免半初始化狀態。
- Copy 含 Pointer 的 Structure 前審查 Ownership；避免 Double free、Dangling view 或共享可變資料。
- 不把 Padding 傳出 Trust boundary；逐欄位 Encode 可建立 Canonical bytes。
- Flexible array allocation 先檢查 `base_size + element_count * element_size` 的乘法與加法 Overflow。
- 解析舊版本 Structure 時先驗證 Version / Length，不能假設新欄位存在。
- Domain equality 逐欄位比較，不使用 `memcmp` 比較含 Padding 的 Aggregate。
- Union Type punning 不取代 Endian、Representation 與 Trap analysis。

安全模型的核心是讓無效組合無法進入一般處理路徑：

```text
untrusted bytes
    -> decode fixed external representation
    -> validate range, tag, length, version
    -> construct internal aggregate invariant
    -> process only validated member
```

若必須處理部分有效 Object，API 要用 Status 或明確 State 表達，不能讓任意未初始化 Member 混入正常模型。

---

# 9. Code Examples

除本節連結的完整檔案外，本章其他 Code fence 都是 Conceptual fragment。

## 9.1 Designated initialization 與 Value copy

[完整範例：designated_record.c](../../../code/Volume02/Chapter07/designated_record.c)

範例以 Designator 建立 Record，再做 Structure assignment。修改 Copy 的 Scalar member 不會改變 Original。

## 9.2 Tagged union 與 Invariant

[完整範例：tagged_union.c](../../../code/Volume02/Chapter07/tagged_union.c)

`event_is_valid` 先檢查 Tag，再讀取對應 Union member，且保留 Invalid-tag path。

## 9.3 從 Wire integer 驗證 Enum

[完整範例：enum_validation.c](../../../code/Volume02/Chapter07/enum_validation.c)

範例不直接 Cast 外部值，而是在 Wire domain 的 `switch` 中只建立合法 Enum；失敗時 Output 保持原值。

## 9.4 只斷言標準可推導的 Layout invariant

[完整範例：layout_invariants.c](../../../code/Volume02/Chapter07/layout_invariants.c)

範例用 `offsetof` 驗證第一 Member 與 Declaration order，不猜具體 Offset 或總 Size，因此不把某次 ABI 當成 C17 保證。

## 9.5 Pointer member 的 Shallow copy

[完整範例：shallow_copy.c](../../../code/Volume02/Chapter07/shallow_copy.c)

兩個 Structure 的 `size` 是獨立值，但 `data` Pointer 指向同一 Storage。範例讓 Alias 關係可觀察，提醒 API 要定義 Ownership。

---

# 10. Common Mistakes

1. 假設 `sizeof(struct)` 等於 Member size 總和，忽略內部與尾端 Padding。
2. 直接傳送或保存 Raw Structure bytes，將 ABI、Endian 與 Padding 當格式。
3. 用 `memcmp` 判斷 Structure value equality。
4. Structure assignment 後誤以為 Pointer 指向的資料也被 Deep copy。
5. 寫入 Union A member，卻依未驗證 Tag 讀 Union B member。
6. 把外部 Integer 直接 Cast 成 Enum，沒有 Invalid-value path。
7. 假設 Enum 一定和 `int` 同 Size / Signedness。
8. 認為 `typedef` 會建立 Strong type safety。
9. 隱藏 Pointer 的 `typedef` 讓 Ownership 與 Nullability 難以看見。
10. Flexible array member 配置未檢查 Size arithmetic，或用 Structure assignment 複製尾端 Payload。
11. 用 Bit-field 映射 Portable wire layout 或有副作用的 MMIO register。
12. 修改公開 Structure layout 卻沒有 ABI / Persistent version 計畫。

---

# 11. Undefined / Implementation-defined Behavior

| 類別 | 本章情境 | 工程含義 |
|---|---|---|
| Standard-defined | Structure Member 位址依宣告順序遞增，第一 Member 前無 Padding | 可推導順序，不能推導所有精確 Offset |
| Implementation-defined | Member Alignment、Padding、總 Size 與 Bit-field allocation 細節 | 查 Target ABI；不可直接當 Wire format |
| Implementation-defined | Enum compatible integer type / Representation 選擇 | 不保存或傳送 Raw Enum bytes |
| Standard-defined with narrow conditions | Union 的 Common initial sequence inspection | 只用於規則明確涵蓋的共同起始 Member |
| Representation-dependent / UB risk | 讀取非最後寫入的 Union member可能產生不可攜值或 Trap representation | Domain variant 使用 Tag；Bit copy 另行審核 |
| Unspecified | Padding byte 的值在多種 Store / Assignment 情境中不作 Domain 保證 | 不 Hash、Compare 或外洩 Raw Padding |
| Undefined behavior | 透過 Null / Dangling Structure Pointer 存取 Member | Pointer、Lifetime 與 Alignment 都是前置條件 |
| Undefined behavior | Flexible array member 存取超過實際配置 Storage | 配置與 Access 共用同一 Count contract |
| Common implementation | ABI 依自然 Alignment 插入 Padding，小 Aggregate 走 Register | 常見但非跨 Target 的 C17 保證 |
| Platform-specific | Packed extension、Register overlay、Persistent ABI | 需要 Compiler / SoC 文件與 Static assertion |

---

# 12. Best Practices

- 以 Structure 表達同時成立的欄位，以 Tagged union 表達互斥 Variant。
- 使用 Designated initializer，讓欄位意圖不依賴視覺位置。
- 為 Aggregate 寫 Constructor / Validator，集中建立 Invariant。
- Enum `switch` 保留 Invalid-state path，外部值先驗證再轉換。
- 使用固定外部 Encoding，逐欄位 Serialize / Deserialize。
- 用 `offsetof`、`sizeof` 與 `_Static_assert` 只保護真正必要且有來源的 ABI 前提。
- 含 Pointer 的 Structure 明確文件化 Owned / Borrowed、Mutable / Immutable 與 Lifetime。
- Domain equality 逐欄位實作；不要對一般 Structure 使用 `memcmp`。
- Flexible array 的乘法、加法、Alignment、配置與 Copy 共用一份 Size contract。
- `typedef` 用來表達 Domain 與隱藏實作細節，不宣稱它建立新型別。
- Bit-field、Packing 與 MMIO mapping 都要有 Target-specific 審核。
- Layout 變更前檢查 API ABI、Flash record、Bootloader 與 Debugger 相容性。

---

# 13. Interview Questions

## Q1：Structure 可以直接 Assignment 嗎？

可以，Member value 會被複製；Array member 也包含在 Structure value copy 中。Pointer member 只複製位址，因此仍是 Shallow copy。Compiler 如何實作不是 C17 保證。

## Q2：為何 `sizeof(struct)` 可能大於 Member 大小總和？

Implementation 可在 Member 間與尾端加入 Padding 以滿足 Alignment，尾端 Padding 也讓 Structure array 的下一個 Element 正確對齊。

## Q3：可以用 `memcmp` 比較兩個 Structure 嗎？

不能當通用 Value equality。Padding 值可能不同；某些型別也可能有多個 Object representation 表示相同值。應逐 Domain field 比較。

## Q4：Tagged union 解決什麼問題？

Union 本身不記錄哪個 Variant 有效。Tag 建立 Discriminant，程式先驗證 Tag，再存取相應 Member，並能處理 Invalid state。

## Q5：Enum variable 是否只可能含列出的 Enumerator？

不能如此假設。Cast、外部資料或記憶體錯誤可帶來其他可表示值；外部輸入先驗證，`switch` 保留 Invalid path。

## Q6：Enum 一定和 `int` 一樣大嗎？

不一定。Enumerated type 與 Implementation 選擇的 Character / Signed / Unsigned integer type 相容，不能把 Size 或 Signedness 寫死為跨平台事實。

## Q7：`typedef uint32_t device_id_t` 是否建立 Strong type？

沒有，它是 Alias，仍與 `uint32_t` 相容。名稱提高可讀性，但 Compiler 不會自動阻止與其他 `uint32_t` Domain 混用。

## Q8：為何不能直接把 Structure 傳上 Wire？

Padding、Endian、Integer / Enum representation、Alignment、ABI 與版本都可能不同，也可能洩漏未指定 Padding。應定義固定 Wire schema 並逐欄位 Encode。

---

# 14. Exercises

## Easy

### E1

為 Temperature sample 設計 Structure，使用 Designated initializer，並寫逐欄位 Equality function。

### E2

畫出含 `uint8_t`、`uint32_t`、`uint16_t` 的 Structure conceptual layout；標示哪些順序由標準保證、哪些 Offset 必須查 Implementation。

## Medium

### M1

設計三種 Command 的 Tagged union，為每個 Tag 寫 Constructor 與 Validator，並加入 Invalid-tag test。

### M2

把一個 Raw Structure serialization 改寫成固定 Endian、固定 Width 的逐欄位 Encoder；處理 Destination capacity 與 Range error。

## Hard

### H1

審查含 Owned pointer 的 Structure copy API，定義 Clone、Move-like transfer、Destroy 與 Borrowed view 契約，列出 Double-free 與 Dangling path。

### H2

為 Flexible array member Message 設計配置公式，證明乘法與加法不 Overflow，並定義 Payload copy、Alignment、Free 與 Maximum length。

## Interview Challenge

### I1

面試官給出以 Union Type punning 解析 Network header 的程式。請從 Active member、Representation、Endian、Alignment、Padding、Effective type、Trap、Compiler extension 與 Bounds 八個角度審核，提出可攜 Decoder。

---

# 15. Review Checklist

- [ ] 我能分辨 Structure、Union、Enum 與 `typedef` 的角色。
- [ ] 我使用 Designated initializer 表達欄位意圖。
- [ ] 我知道未初始化 Automatic aggregate 不會自動清零。
- [ ] 我知道 Structure 可 Assignment / Return，但不支援 `==`。
- [ ] 我能解釋 Array member copy 與 Pointer member Shallow copy。
- [ ] 我不假設精確 Padding、Alignment 或 ABI。
- [ ] 我知道 `sizeof(struct)` 可含尾端 Padding。
- [ ] 我不以 `memcmp` 實作通用 Structure equality。
- [ ] 我不傳送 Raw Structure / Enum bytes 當可攜格式。
- [ ] 我會用 Tag 驗證 Union active variant。
- [ ] 我知道 Inactive-member access 有 Representation 與 Trap 風險。
- [ ] 我不把 Common initial sequence 擴大成任意 Aliasing。
- [ ] 我知道 Enumerator constant 是 `int`，Enum representation 由 Implementation 選擇。
- [ ] 我會驗證外部 Enum / Tag value。
- [ ] 我知道 `typedef` 是 Alias，不是 Strong type。
- [ ] 我知道 Flexible array member 不含在普通 `sizeof` 的 Payload 中。
- [ ] 我會檢查 Flexible allocation 的 Size arithmetic。
- [ ] 我不以 Bit-field 宣稱固定 Wire / MMIO layout。
- [ ] 我會記錄 Pointer member 的 Ownership 與 Lifetime。
- [ ] 我會為 ABI / Persistent layout 變更設計 Version。

---

# 16. Summary

本章的 Mental Model 是：

> **Structure 表達同時存在的欄位；Union 共用 Storage；Enum 命名有限狀態；`typedef` 命名既有型別。真正的安全性來自額外建立並驗證 Invariant。**

```text
external representation
    -> validate length / version / tag
    -> decode fields
    -> construct structure invariant
    -> access tagged variant
    -> encode explicitly at the next boundary
```

必須保留的結論：

- Member order 有標準保證，精確 Offset、Padding、Alignment 與 ABI 沒有跨平台固定值。
- Structure assignment 是 Value copy；Pointer member 仍指向相同底層 Object。
- Raw Structure bytes 不等於 Wire / Flash schema，也不適合一般 Equality。
- Union 需要 Tag 才能可靠表達 Domain variant；Inactive-member技巧不是可攜序列化。
- Enum 改善命名，但外部值仍要驗證，Size / Signedness 不能假設。
- `typedef` 改善抽象與可讀性，不建立新的 Strong type。
- Flexible array member 需要完整 Size、Allocation、Lifetime 與 Copy contract。

下一章將處理 `const`、`volatile`、`restrict` 與 `_Atomic`，把可修改性、可觀察副作用、Aliasing promise 與跨執行 Context 的同步能力分開。

---

# Further Reading

- ISO/IEC 9899:2018：Structure / Union specifier、Member access、Enumeration、`typedef`、Alignment 與 Flexible array member 規則。
- CERT C：Structure padding disclosure、Enum validation、Integer overflow、Flexible allocation 與 Union representation 相關規則。
- MISRA C：Composite type、Union、Enum、Bit-field、Essential type 與 Object representation 相關指引。
- 目標 ABI / Compiler 文件：Aggregate layout、Enum options、Calling convention、Packing extension 與 Diagnostic。
- [Volume 02 Chapter 04 — Value copy、Ownership 與 API contract](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 05 — Array member、Extent 與 Padding boundary](Chapter05-Arrays-and-Multidimensional-Arrays.md)。
