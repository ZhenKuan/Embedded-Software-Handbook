---
title: "Chapter 08 — const、volatile、restrict 與 _Atomic：四種不同的型別承諾"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 08 — const、volatile、restrict 與 _Atomic：四種不同的型別承諾

> `const` 管可修改性、`volatile` 管可觀察存取、`restrict` 管特定期間的 Aliasing 承諾、`_Atomic` 管原子操作與 Memory ordering。它們不能互相替代。

---

## Learning Objectives

完成本章後，你應該能夠：

- 解讀 Object type 與 Pointer type 上不同位置的 `const` / `volatile`。
- 說明 `const` 是透過特定 Lvalue 的修改限制，不等於物理唯讀或 Deep immutability。
- 判斷 Cast away `const` 後寫入何時造成未定義行為（Undefined Behavior, UB）。
- 說明 Volatile access 的 C17 語意與 Implementation boundary。
- 明確指出 `volatile` 不提供 Atomicity、Mutual exclusion 或 Thread happens-before。
- 使用 Snapshot 避免同一個 Volatile expression 被意外讀取多次。
- 解釋 `restrict` 的 No-alias contract，以及違反承諾為何是 UB。
- 判斷 `restrict` 應放在 Implementation boundary，而非盲目加入所有 Pointer。
- 使用 `<stdatomic.h>` 的 Atomic type 與 Explicit operation。
- 分辨 Relaxed、Acquire、Release、Acq_rel 與 Sequentially consistent ordering 的用途。
- 說明 Atomic lock-free 與硬體單指令都不是普遍保證。
- 分辨 Atomic object、Volatile device register 與多欄位 Transaction invariant。
- 在 Compiler、CPU、ISR / Thread、Safety 與 Security 層正確描述同步假設。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Object、Type、Value 與 Lifetime](Chapter01-Variables-Objects-Types-and-Values.md)。
- [Volume 02 Chapter 02：Operator、Conversion 與 Sequencing](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)。
- [Volume 02 Chapter 03：Control flow 與 Polling boundary](Chapter03-Control-Flow-Branches-Loops-and-Error-Paths.md)。
- [Volume 02 Chapter 04：Parameter qualification 與 API contract](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 05：Array parameter、Pointer 與 Object boundary](Chapter05-Arrays-and-Multidimensional-Arrays.md)。
- [Volume 02 Chapter 07：Aggregate、Ownership 與 Invariant](Chapter07-Structures-Unions-Enums-Typedef-and-Data-Modeling.md)。
- [Volume 01 Chapter 04：Register 與 CPU state](../../Volume01-Computer-Fundamentals/Part04-Undefined-Behavior/Chapter04-Register-How-CPU-Holds-and-Uses-Data.md)。

Volume 02 聚焦語言語意。MMIO、ISR、DMA、Cache、Barrier 與 Driver pattern 留到 Volume 04；本章不會用一句「加 `volatile`」取代平台同步契約。

---

# 1. Motivation / Why This Matters

這四個 Keyword 常被混成「讓 Compiler 特別處理」。結果是：

- 用 `const` 宣稱資料永遠不會改變，忽略另一個 Alias 仍可合法修改非 Const object。
- 用 `volatile` 修正 Thread race，以為每次讀寫都 Atomic 且有順序。
- 加上 `restrict` 追求效能，卻讓原本允許重疊的 Caller 進入 UB。
- 使用 Atomic counter，便推論整個 Structure 更新是不可分割 Transaction。

Qualifier 的真正價值是承載可被 Compiler 與維護者使用的承諾。承諾太弱，最佳化與審查失去資訊；承諾不實，程式語意可能直接失效。

本章的核心問題是：

> 這個宣告究竟限制哪一個 Type、誰對哪個 Object 做了什麼承諾，以及該承諾是否涵蓋目前的並行與硬體情境？

---

# 2. Mental Model

先把四者放在不同軸線：

```text
const      -> may this lvalue modify the object?
volatile   -> must accesses through this lvalue remain observable?
restrict   -> which pointer-based access path is promised to be exclusive?
_Atomic    -> which operations are indivisible, and how do they order memory?
```

它們可以組合，卻不因此合併語意。例如 `volatile const uint32_t *` 表示「Pointer 指向 Volatile-qualified 且不可透過此 Pointer 修改的 `uint32_t`」；它沒有自動成為 Atomic Pointer 或同步事件。

Pointer declarator 要由名稱向外讀：

```c
const uint32_t *data;          /* pointer to const uint32_t */
uint32_t *const fixed = data2; /* const pointer to uint32_t */
const uint32_t *const both = data3;
```

第一個可以讓 Pointer 改指別處，但不能透過它寫 Pointed-to object；第二個不能改 Pointer value，但可修改所指的非 Const object；第三個同時限制兩者。

Atomic mental model 則需要兩層：單一 Atomic operation 不會被其他執行緒觀察成一半完成；Memory order 再決定它和其他存取之間能建立多少順序。原子性不是整段 Function 自動成為 Critical section。

---

# 3. Fundamental Concepts

## 3.1 `const` 限制 Lvalue access

`const`-qualified object 建立後不能透過一般方式修改：

```c
const uint32_t limit = UINT32_C(100);
```

若 Object 本來不是 Const，只是透過 `const uint32_t *` View 讀取，其他可修改 Alias 仍能合法更新它：

```c
uint32_t value = UINT32_C(1);
const uint32_t *view = &value;
value = UINT32_C(2); /* valid; view now observes 2 */
```

因此 `const` 不等於 Value 永不改變，也不是跨 Thread Snapshot。它是 Type system 對特定 Access path 的修改限制。

Structure 的 `const` 是 Shallow type qualification：不能透過該 Structure Lvalue 指定 Member，但 Pointer member 指向的另一個 Object 不會自動變成 Const。API 仍要描述 Deep mutability 與 Ownership。

## 3.2 Cast away qualification

轉型可移除 `const`，但不會改變原始 Object：

```c
const uint32_t limit = UINT32_C(100);
uint32_t *writable = (uint32_t *)&limit;
/* *writable = 101U;  Wrong: modifying a const-defined object is UB. */
```

若原始 Object 確實以非 Const type 定義，經由其他合法 Modifiable Lvalue 修改不必然是 UB；但 API 強迫 Caller Cast away qualification 通常表示契約設計錯誤。String literal 即使在 C17 不是 Const-qualified Array，修改仍另有明確 UB 規則。

## 3.3 `volatile` 與 Observable access

存取 Volatile-qualified object 是 Abstract machine 中的 Side effect。Compiler 必須保留符合 C observable behavior 與 Implementation 對 Volatile access 定義的存取，不能只因一般資料流認為 Value 沒用就任意刪除。

但 C17 對「一次 Volatile access 對應哪種 Machine instruction、寬度與 Bus transaction」留有 Implementation-defined 部分。以下只能表達一次 C expression 的讀取意圖：

```c
const uint32_t snapshot = *status_register;
```

它不保證硬體一定只發生一次總線交易，也不保證 Access atomic、具 Barrier、Cache bypass 或適合特定 MMIO register。這些要查 Compiler、ABI 與 SoC 文件。

## 3.4 Snapshot 與 Read-Modify-Write

Volatile expression 每次出現都可能是另一次 Access：

```c
/* Conceptual fragment: two source reads may observe different values. */
if ((*source != 0U) && (*source < limit)) {
    use(*source); /* a possible third read */
}
```

若邏輯要用同一次觀測值，先讀 Snapshot，再以普通 Object 計算。相反地，`*reg |= mask` 是 Read-Modify-Write：先讀、在 CPU 中修改、再寫回。對 W1C、Read-to-clear 或由硬體並行更新的 Register 可能不安全；`volatile` 不會修正 Peripheral semantics。

## 3.5 `restrict` 的 No-alias promise

`restrict` 用於 Pointer-derived access contract。在一個執行期間，若某 Object 透過某個 Restricted pointer-based path 被修改，相關存取必須遵守標準的 Based-on 關係；簡化的工程理解是：Caller 承諾相應輸入輸出區域不以違反規則的方式重疊。

```c
void transform(
    uint32_t *restrict output,
    const uint32_t *restrict input,
    size_t count);
```

Compiler 可據此避免某些 Alias reload，甚至 Vectorize。若 Caller 傳入不符合契約的重疊區域，結果不是「最佳化較差」，而可能是 UB。完整 Based-on 規則比「Pointer 值不相等」更嚴謹；兩個不同 Pointer 仍可指到重疊 Array region。

`restrict` 不提供 Runtime check、Ownership、Thread synchronization 或唯讀保證。它適合放在已能證明不重疊的 Hot path，不該作為裝飾性 Keyword。

## 3.6 Atomic type 與操作

C17 可透過 `_Atomic(T)` 或 `<stdatomic.h>` 提供的 Alias 宣告 Atomic object：

```c
_Atomic(uint32_t) counter;
atomic_uint_least32_t portable_counter;
```

使用 `atomic_init` 建立初始狀態，並以 `atomic_load`、`atomic_store`、`atomic_fetch_add`、Compare-exchange 等 Operation 操作。對 Atomic object 的適當操作避免單一 Object 上的非原子 Data race，但仍須設計 Ordering 與跨 Object invariant。

C17 Implementation 可不支援 Atomic feature，並以 `__STDC_NO_ATOMICS__` 表示；Build system 要檢查能力。即使支援，某 Atomic type 是否 Lock-free 必須用對應 Macro 或 `atomic_is_lock_free` 查詢。實作可能呼叫 Library 或使用 Lock，故不能從 `_Atomic` 推論 ISR-safe、Wait-free 或固定 latency。

---

# 4. Language Perspective

## 4.1 Qualification conversion

一般可把 `T *` 轉成 `const T *`，因為新增讀取限制；反向轉換會丟失 Qualification，通常需要 Explicit cast 且可能導致前述 UB。多層 Pointer 的 Qualification conversion 更複雜：

```c
char **source;
const char **unsafe = source; /* constraint violation */
```

若允許此轉換，可經 `unsafe` 把 `const char *` 寫入原本 `char *` Slot，再透過 `source` 嘗試修改 Const object。因此 C 不允許簡單把第二層 Pointed-to type加 `const`。Pointer qualification 深度在 Volume 03 續談。

## 4.2 Volatile 不修正 Data race

兩個 Thread 對同一個普通或僅 Volatile object 進行未同步的衝突存取，其中至少一個寫入，仍可能形成 Data race，而 Data race 在 C memory model 是 UB：

```c
/* Wrong for portable thread synchronization. */
volatile bool ready;
```

`volatile` 可能讓每次 Loop 都重新讀取，但不建立 Happens-before，也不保證完整物件 Access 不被撕裂。Signal handler 對 `volatile sig_atomic_t` 有特定狹窄用途；它不能直接推廣成 RTOS Task / ISR 的萬用規則。ISR 互動必須結合平台對 Atomic access、Compiler barrier、Interrupt masking 與 Memory ordering 的定義。

## 4.3 Memory order

Explicit Atomic operation 可指定：

- `memory_order_relaxed`：只保證該 Atomic operation 的原子性與 Modification order，不建立一般資料的跨 Thread發布順序。
- `memory_order_release`：常用於發布先前完成的寫入。
- `memory_order_acquire`：若讀到相應 Release sequence 的值，可讓後續讀取觀察被發布資料。
- `memory_order_acq_rel`：用於同時讀與改的 Atomic read-modify-write。
- `memory_order_seq_cst`：除 Acquire / Release 效果外，參與單一 Sequentially consistent total order；較易推理但仍不是整個程式單執行緒化。

Release / Acquire 要配對同一同步協定；只在兩行程式各寫一個 Keyword，不能自動保證讀到預期版本。Failure memory order 也有額外限制，Compare-exchange 的失敗路徑不會執行 Store。

## 4.4 Atomic 與 Compound invariant

兩個獨立 Atomic object 各自不撕裂，不代表 `(head, tail)`、`(pointer, size)` 或 `(tag, payload)` 的組合永遠一致。需要單一 Atomic representation、Lock、Sequence counter、Protocol state machine 或其他已證明同步設計。

Atomic read-modify-write 如 Fetch-add 可避免普通 `counter++` 的遺失更新，但 Unsigned wrap、上限、ABA、Lifetime 與資源回收仍是另外問題。

## 4.5 `volatile _Atomic`

型別可同時具有 Volatile 與 Atomic qualification，Standard Atomic API 也接受 Volatile Atomic object 的相應 Pointer。這不表示任意 MMIO register 支援 C Atomic operation。Hardware register 可能有 Access width、副作用與 Bus protocol，Atomic library 也可能用不適合 Device memory 的指令或 Lock。只有平台文件明確建立映射時才可組合。

---

# 5. Compiler Perspective

`const` 提供不可透過該 Lvalue 修改的資訊，但 Compiler 仍要考慮其他 Alias、External call 與 Volatile / Atomic side effect。它不必把所有 Const object 放入 ROM；Storage placement 由 Linker、ABI 與 Address-taken 等因素決定。

Volatile access 限制某些刪除、合併與移動，但不是普遍的 Compiler barrier。普通存取是否能跨 Volatile access重排，要依 C observable behavior、Alias 與 Implementation 保證判斷，不能把 Source order直接當 Bus order。

`restrict` 是最佳化承諾，讓 Compiler 假設受規則約束的 Access path 不 Alias。Debug build 看似正確而 Release build 錯誤，是違反 Contract 的典型表現之一。

Atomic memory order會限制 Compiler transformation，並可能選擇 Target-specific instruction、Fence、Runtime call 或 Lock。相同 C 程式在單核心 MCU、多核心 SoC 與 Hosted platform 可產生不同 Machine sequence，皆可能符合標準。

---

# 6. CPU / Memory Perspective

CPU 的單次 Load / Store 是否原子，取決於 Width、Alignment、ISA、Memory type 與 Bus。C Atomic abstraction要求 Implementation 對支援型別提供正確語意，但不要求全部以一條指令完成。

Acquire / Release 可映射為具有 Ordering 語意的 Load / Store、Fence 或較強指令，也可能在強 Memory model 上不產生額外指令。不要因某次 Disassembly「沒有 Barrier」就斷言錯誤，也不要把某顆 CPU 的強順序外推到所有 Target。

MMIO、DMA 與 Cache coherency 屬於 C abstract machine 之外的裝置互動。Volatile 常是 Toolchain contract 的一部分，卻通常還需要 Device memory attribute、Platform barrier、Cache maintenance 與 Peripheral-specific sequence。這些在 Volume 04 建立完整鏈結。

---

# 7. Embedded Engineering Perspective

## 7.1 Read-only API

Input Buffer 使用 `const T *`，能防止 Callee 透過該 Pointer 修改資料，並讓 Caller 看見方向。但它不保證 Callee 不保存 Pointer、Buffer 不被 DMA / 其他 Context 改動，或 Lifetime 足夠；這些仍要寫入 API contract。

## 7.2 Device observation

Vendor header 常把 Register 宣告為 `volatile`。安全 Driver 還要確認 Read / Write permission、W1C、Reserved bits、Access width、Read side effect、Ordering 與 Timeout。先讀 Snapshot 可避免 Decision 期間不一致，但某些 Register 本來就要求多次讀取或特定 sequence，必須遵守 Manual。

## 7.3 ISR / Task communication

不要只問「需不需要 `volatile`」，而要問：

- Access width 在此 Target 是否不可分割？
- 是否可能 Data race，C / Compiler 對 ISR 有何 extension contract？
- 需要 Visibility、Ordering，還是 Mutual exclusion？
- Atomic operation 是否 Lock-free 且可從 ISR 呼叫？
- 是否需要 Critical section、RTOS primitive 或 Queue？
- Object lifetime 是否跨越 Pending interrupt / DMA？

`volatile`、Atomic、Interrupt masking 與 RTOS primitive解決的問題不同。

## 7.4 `restrict` 的部署

DSP、Filter、Image line 與 Buffer transform 可能受益於 `restrict`。公開 API 必須明確寫「區域不得重疊」，並用 Test / Static analysis維持。若重疊本來是合法 Use case，應提供另一路徑或使用具 Overlap semantics 的演算法。

---

# 8. Safety / Security Perspective

- Cast away `const` 會繞過 API review；實際 Const object寫入是 UB。
- Volatile flag 不是 Authentication、Synchronization 或 Race protection。
- 重複 Volatile read 可能造成 Check/use 看到不同硬體狀態；必要時使用 Snapshot。
- `restrict` 契約若能被外部 Offset / Length 破壞，先做 Range 與 Overflow validation。
- Atomic state transition 仍要驗證合法來源狀態與失敗路徑。
- Relaxed counter 不適合發布 Pointer / Payload；Publication 需要匹配的 Ordering protocol。
- Lock-free 與 ISR-safe 要在目標平台驗證，不從型別名稱推論。
- Atomic保護單一操作，不自動保護 Tagged union、Pointer + Length 或多 Register sequence。

Security review 應畫出所有 Access context：

```text
object
  <- task A ordinary / atomic access
  <- task B access
  <- ISR access
  <- DMA or device update
```

再為每條 Edge標示語言、Compiler、CPU 與平台機制。缺少其中一層，測試通過也可能只是 Timing coincidence。

---

# 9. Code Examples

除本節連結的完整檔案外，本章其他 Code fence 都是 Conceptual fragment。

## 9.1 `const` Pointed-to data 與 Const pointer

[完整範例：const_contract.c](../../../code/Volume02/Chapter08/const_contract.c)

`sum_values` 只取得 Read-only view；`fixed_view` 本身不能改指別處，但仍能修改其非 Const Pointed-to array。

## 9.2 單次 Volatile Snapshot

[完整範例：volatile_snapshot.c](../../../code/Volume02/Chapter08/volatile_snapshot.c)

範例只示範 C expression 的 Volatile read 與 Snapshot，不聲稱 MMIO transaction、Atomicity 或 Thread synchronization。

## 9.3 `restrict` Buffer contract

[完整範例：restrict_transform.c](../../../code/Volume02/Chapter08/restrict_transform.c)

三個 Array 不重疊，符合範例的 Restricted access contract。Unsigned addition採模數語意，避免把 Aliasing主題混入 Signed overflow。

## 9.4 Relaxed Atomic counter

[完整範例：atomic_counter.c](../../../code/Volume02/Chapter08/atomic_counter.c)

Fetch-add 回傳修改前的值；Relaxed 足以維持 Counter 自身原子性，但此範例沒有用它發布其他資料。

## 9.5 Compare-exchange State transition

[完整範例：atomic_state.c](../../../code/Volume02/Chapter08/atomic_state.c)

只有 `IDLE` 能轉到 `RUNNING`。第二次嘗試失敗，展示 Compare-exchange 同時處理預期狀態與競爭失敗。

---

# 10. Common Mistakes

1. 把 `const` 解釋成 Object 永遠不變或一定放 ROM。
2. 分不清 `const T *` 與 `T *const`。
3. Cast away `const` 後修改原本以 Const type 定義的 Object。
4. 用 `volatile` 修正 Thread / ISR Data race。
5. 認為每個 Volatile access 都是一條特定寬度 Machine instruction。
6. 對 Volatile register 使用 `|=`，忽略 Read-Modify-Write 與 W1C。
7. 同一判斷多次讀 Volatile object，卻假設值不變。
8. 加上 `restrict`，但仍允許 Caller 傳重疊 Subarray。
9. 認為 Pointer 位址不同就符合所有 `restrict` 規則。
10. 把 Relaxed Atomic flag當 Publication barrier。
11. 認為兩個 Atomic field 合起來就是 Atomic transaction。
12. 假設所有 Atomic type 都 Lock-free、Wait-free 或 ISR-safe。
13. 把 `volatile _Atomic` 直接映射任意 MMIO register。

---

# 11. Undefined / Implementation-defined Behavior

| 類別 | 本章情境 | 工程含義 |
|---|---|---|
| Standard-defined | `const` 限制透過相應 Lvalue 修改 | 不等於 Deep immutable 或值不會被其他合法 Alias改變 |
| Undefined behavior | 修改實際以 Const-qualified type定義的 Object | Cast 不會讓 Object變可寫 |
| Implementation-defined | 何種行為構成 Volatile object access | 查 Compiler / ABI，不能猜 Bus transaction |
| Standard-defined limitation | `volatile` 不建立 Thread happens-before | 同步使用 Atomic / Lock / 平台 Primitive |
| Undefined behavior | 違反 `restrict` Based-on / Access contract | Release-only 故障可能源自虛假 No-alias promise |
| Standard-defined | Atomic operation與各 Memory order 的抽象語意 | Ordering強度必須符合 Protocol |
| Implementation capability | C17 Atomic feature可缺少；支援的 Atomic type也未必 Lock-free | Build與 Target都要檢查 |
| Undefined behavior | 未同步的非 Atomic conflicting Thread access形成 Data race | `volatile` 不改變此結論 |
| Standard-defined | Strong Compare-exchange在比較相等時交換，否則把觀察值寫回 Expected；Weak版本另可 Spurious failure | 程式必須正確處理成功與失敗路徑 |
| Platform-specific | ISR、MMIO、DMA、Cache與 Barrier semantics | 依 Compiler + RTOS + SoC contract實作 |

---

# 12. Best Practices

- 先寫出要限制的 Type，再放置 Qualifier；對複雜 Pointer建立 Type alias要小心可讀性。
- Input view 優先使用 `const T *`，並另寫 Lifetime / Retention contract。
- 不要求 Caller Cast away `const` 才能使用 API。
- Volatile value若需一致判斷，先讀一次 Snapshot。
- MMIO避免未審核的 Read-Modify-Write；依 Register semantics選 Dedicated set / clear操作。
- `restrict` 只用在能證明並文件化 Non-overlap 的路徑。
- Atomic object以 `atomic_init` 與 Standard operation處理，不混入普通競爭存取。
- 先用清楚可證明的 Ordering，再以量測與 Formal reasoning決定能否放寬。
- 用 `atomic_is_lock_free` / Toolchain文件驗證 Lock-free，不憑型別猜測。
- 多欄位 Invariant使用 Lock、單一 Atomic encoding或已證明 Protocol。
- ISR / Thread / DMA互動寫出 Context map、Lifetime、Atomicity、Ordering與Recovery。
- 用 Thread sanitizer、Stress test與 Target測試補強，但不把測不到 Race當證明。

---

# 13. Interview Questions

## Q1：`const int *p` 與 `int *const p` 差在哪裡？

前者是可改指向、不可透過它修改 `int` 的 Pointer；後者是不可改指向、但可修改所指非 Const `int` 的 Const pointer。

## Q2：`const` 是否表示值不可能改變？

不一定。若原 Object不是 Const，其他 Modifiable alias可更新；硬體或其他 Context也可能依平台改變資料。`const` 限制特定 Lvalue access。

## Q3：`volatile` 是否使 `counter++` Atomic？

不會。Increment是 Read-Modify-Write，可能被拆成多個步驟；`volatile` 不提供 Mutual exclusion、Atomicity或 happens-before。

## Q4：為何同一個 Volatile register最好先讀 Snapshot？

每次 Expression出現都可能再次讀取，硬體值或副作用可能不同。Snapshot讓後續 Decision使用同一次觀測；前提仍要符合 Register manual。

## Q5：違反 `restrict` 會怎樣？

若實際 Access違反 Based-on contract，行為可為 UB，而不只是失去最佳化。不同 Pointer值也可能指向重疊範圍。

## Q6：Relaxed Atomic保證什麼？

保證該 Atomic object操作的原子性與 Modification order，但不替其他普通資料建立 Acquire / Release publication。

## Q7：Atomic是否一定是一條 CPU指令？

不一定。Implementation可能使用指令、Fence、Library routine或 Lock。是否 Lock-free要查 Macro / `atomic_is_lock_free`與目標文件。

## Q8：兩個 Atomic欄位能否保證 Pair一致？

不能自動保證。各自操作不撕裂，讀者仍可能看到不同更新世代。需要額外 Transaction protocol、Lock或單一 Atomic representation。

---

# 14. Exercises

## Easy

### E1

為四種 Pointer declarator標出 Pointer與 Pointed-to object各自是否可修改：`const T *`、`T *const`、`const T *const`、`volatile const T *`。

### E2

把一個在 Condition中三次讀取 Volatile status的 Function改成 Snapshot，並列出何時不應使用 Snapshot。

## Medium

### M1

為 `restrict` Vector add API寫 Non-overlap契約與 Boundary tests，包含完全重疊、部分重疊、相鄰與 Empty range。

### M2

以 Release store / Acquire load設計單 Producer、單 Consumer publication，說明 Payload寫入、Flag同步與 Object lifetime。

## Hard

### H1

審查 ISR與 Task共享的 `(buffer_pointer, length, ready)`。比較僅 Volatile、兩個 Atomic、Critical section與 Queue設計，指出每種 Invariant / Lifetime風險。

### H2

在兩個 Target上查詢五種 Atomic type是否 Lock-free，檢視生成碼 / Library call，評估 ISR latency；不要由桌面結果推論 MCU。

## Interview Challenge

### I1

面試官說「加 `volatile` 就能修正多執行緒 Flag」。請從 Abstract machine、Data race、Atomicity、Compiler ordering、CPU ordering、Cache、Lifetime與平台 Primitive八層反駁並提出正確 Publication protocol。

---

# 15. Review Checklist

- [ ] 我能由 Declarator辨認 Qualifier套用的 Type。
- [ ] 我知道 `const` 不是 Deep immutability或 ROM保證。
- [ ] 我不修改實際 Const-defined object。
- [ ] 我不把 String literal規則與一般 Const object混淆。
- [ ] 我知道 Volatile access的具體定義依 Implementation補充。
- [ ] 我不把 `volatile` 當 Atomic、Lock或 Barrier。
- [ ] 我會用 Snapshot控制重複 Volatile read。
- [ ] 我知道 `|=` 對 Volatile register仍是 Read-Modify-Write。
- [ ] 我能說明 `restrict` 是 Caller / Callee共同維持的 No-alias contract。
- [ ] 我知道違反 `restrict` 可造成 UB。
- [ ] 我知道 C17 Implementation可能不支援 Atomics。
- [ ] 我會使用 Standard Atomic operation與初始化。
- [ ] 我能區分 Relaxed、Acquire、Release、Acq_rel與 Seq_cst。
- [ ] 我不假設 Atomic一定 Lock-free或單指令。
- [ ] 我知道 Atomic單一操作不等於 Compound transaction。
- [ ] 我不把 `volatile _Atomic` 盲目套到 MMIO。
- [ ] 我會為 ISR / Task / DMA建立平台同步契約。

---

# 16. Summary

本章最重要的 Mental Model 是：

> **四個 Keyword分別承諾可修改性、可觀察存取、Aliasing與原子／順序語意；只有先說清楚問題在哪一個軸線，才能選對工具。**

```text
const    -> access permission
volatile -> observable access under implementation contract
restrict -> no-alias promise during execution
_Atomic  -> indivisible operation + chosen memory ordering
```

必須保留的結論：

- `const T *` 與 `T *const` 限制不同 Type；`const` 不保證 Value永不改變。
- 修改實際 Const object是 UB，Cast不會改變 Object定義。
- `volatile` 不提供 Atomicity、Thread synchronization、Cache coherency或硬體 Barrier。
- Volatile Read-Modify-Write仍須符合 Register side-effect語意。
- `restrict` 是強契約；重疊違約可能是 UB。
- Atomics可能不受 Implementation支援，也不一定 Lock-free。
- Memory order必須嵌入完整 Publication / State transition protocol。
- 單一 Atomic object不能自動保護多欄位 Invariant。
- Embedded正確性需要 C語意、Compiler、ISA、RTOS與SoC文件共同成立。

下一章進入 Declaration、Definition、Header與 Translation unit，說明型別與符號如何跨檔案維持一致，以及不相容宣告為何會在 Link前後形成系統性風險。

---

# Further Reading

- ISO/IEC 9899:2018：Type qualifier、Volatile access、Restricted pointer、Atomic type與 Memory order規則。
- CERT C：Qualifier、Signal、Data race、Atomic與 MMIO相關規則。
- MISRA C：`const`、`volatile`、Pointer alias、Essential type與Concurrency相關指引。
- 目標 Compiler / ABI文件：Volatile access definition、Atomic lock-free Macro、Intrinsic、Barrier與ISR extension。
- 目標 RTOS / SoC文件：Critical section、ISR-safe API、Memory attribute、DMA coherency與Device barrier。
- [Volume 02 Chapter 03 — Polling與Infinite loop](Chapter03-Control-Flow-Branches-Loops-and-Error-Paths.md)。
- [Volume 02 Chapter 04 — Qualification與API contract](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
