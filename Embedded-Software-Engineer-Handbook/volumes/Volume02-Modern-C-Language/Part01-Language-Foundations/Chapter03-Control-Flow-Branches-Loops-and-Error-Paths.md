---
title: "Chapter 03 — 控制流程、分支、迴圈與錯誤路徑"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 03 — 控制流程、分支、迴圈與錯誤路徑

> 控制流程不是把 Statement 排成可執行順序而已；它定義每一個成功、失敗、逾時與異常狀態能走到哪裡，以及程式憑什麼保證最後離開。

---

## Learning Objectives

完成本章後，你應該能夠：

- 把 Function 內的控制流程畫成節點與邊組成的 Control-flow graph。
- 精確解釋 `if`、`else` 與 Scalar controlling expression 的 C17 語意。
- 使用 `switch` 表達有限狀態，並處理 Promotion、Case、Fallthrough 與 Invalid state。
- 分辨 `while`、`do-while`、`for` 的求值時機與適用情境。
- 為每個 Loop 說出 Invariant、Progress measure 與 Exit / Bound。
- 解釋 `break`、`continue`、`return` 與 `goto` 實際轉移到哪個位置。
- 使用 Guard clause 壓低巢狀深度，並在多資源情境設計反向 Cleanup ladder。
- 設計有總嘗試次數與整體 Deadline 的 Retry / Timeout 流程。
- 以 `enum` + `switch` 建立有 Invalid-state path 的有界 State machine step。
- 分辨 Polling control flow 與 Interrupt execution context，不把 `volatile` 當同步機制。
- 理解 Intentional infinite loop 與 Compiler 終止假設的邊界。
- 區分 Statement、Decision / Branch、Condition Coverage 與 MC/DC。
- 從 Embedded、Safety 與 Security 角度審查 Error path、Worst-case bound 與無進度迴圈。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01 — Variable、Object、Type 與 Value](Chapter01-Variables-Objects-Types-and-Values.md)，了解 `_Bool`、Enum、Scope 與 Error type。
- [Volume 02 Chapter 02 — Integer、Operator、Promotion 與 Conversion](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)，了解比較、Short-circuit、Sequencing、Overflow 與 Timeout counter。
- [Volume 01 Chapter 02 — CPU 到底是什麼？它如何執行程式？](../../Volume01-Computer-Fundamentals/Part02-How-Program-Is-Executed/Chapter02-CPU-How-It-Executes-Code.md)，了解 Compare、Branch 與 Loop 的 CPU 模型。

本章聚焦「一個 Function 內的路徑如何形成」。整數轉換的深度留在 Chapter 02；跨 Function 的 Status、Failure postcondition、Retry idempotency 與 Return contract 可在讀完本章後延伸至 [Volume 02 Chapter 04](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)；ISR 同步、MMIO、Atomic 與 RTOS 則留到後續 Volume。

---

# 1. Motivation / Why This Matters

下面兩段程式都可能通過一般 Happy-path 測試。除第 9 節連結的獨立檔案外，本章內 Code fence 均是用來聚焦控制邊的 Conceptual fragment，可能省略周邊型別與 Helper definition，不宣稱可單獨編譯。

```c
/* Wrong: no timeout and no error exit. */
while (!device_ready()) {
}
```

```c
/* Conceptual example: the loop has explicit exit edges. */
for (;;) {
    const enum poll_result result = poll_device();

    if (result == POLL_READY) {
        break;
    }

    if (result == POLL_PERMANENT_ERROR) {
        return STATUS_DEVICE_ERROR;
    }

    if (deadline_reached()) {
        return STATUS_TIMEOUT;
    }
}
```

差異不只在第二段比較長。第一段沒有回答：

- Hardware 永遠不 Ready 時，Function 何時返回？
- Bus error 是否被誤當成「繼續等」？
- Watchdog 要把這種 Hang 視為 Fault，還是允許無限餵狗？
- 若被不可信輸入控制，攻擊者能否讓 CPU 永久困在 Loop？
- 此路徑的 Worst-case execution time 如何估算？

Embedded bug 常發生在不常走的邊：

- 第三個資源取得失敗，前兩個沒有釋放。
- `switch` 新增 Enum value，某個 Case 沒更新。
- Retry 每次都重設 Timeout，總等待時間沒有上限。
- `continue` 跳過 Progress update，Loop 永不結束。
- `size_t` 反向迴圈使用 `i >= 0U`，條件永遠成立。
- Error path 寫入一半狀態後返回，Caller 誤認所有欄位都有效。

因此成熟的控制流程設計必須回答：

> 每個 Decision 有哪些 Edge？每條 Edge 是否可達、可測、可離開，而且離開時資源與狀態是否一致？

---

# 2. Mental Model

## 2.1 Control-flow graph

Compiler 與測試工具常把 Function 看成 Control-flow graph（CFG）：

```text
              +----------------+
              | Validate input |
              +-------+--------+
                      |
             valid?   | no
              +-------+-------> [Invalid return]
              |
              v
        +-----+------+
        | Do one step|
        +--+------+--+
           |      |
       done|      |retryable
           v      v
       [Success] [Deadline?] -- yes --> [Timeout return]
                      |
                      no
                      |
                      +-----------> Do one step
```

- **Node**：一段依序執行、中央沒有 Branch 的 Statement。
- **Decision**：`if`、Loop condition、`switch` 等產生多條 Edge 的位置。
- **Edge**：可能的控制轉移，例如 Success、Failure、Retry 與 Timeout。
- **Exit**：`return`、Function 結尾，或轉移到下一個模組的邊界。

Source code 的縮排只是呈現方式；真正的正確性來自所有可能路徑的語意。

## 2.2 每個 Loop 的三個證據

一個可審查的 Loop 至少需要三個概念：

```text
Invariant  ：每次 iteration 開始時，哪些條件必定成立？
Progress   ：什麼量會朝結束方向改變？
Exit/Bound ：在哪個條件離開？最壞執行幾次？
```

例如走訪 `count` 個 element：

```c
for (size_t index = 0U; index < count; ++index) {
    process(values[index]);
}
```

- Invariant：`index <= count`，已處理範圍是 `[0, index)`。
- Progress：每次正常 iteration 後 `index` 增加 1。
- Exit / Bound：`index == count` 時離開，最多執行 `count` 次。

若 `continue`、Error recovery 或 Callback 能繞過 `index` 的更新，就必須重新證明 Progress。

## 2.3 Error path 不是附屬流程

```text
Acquire A -> Acquire B -> Operate -> Release B -> Release A
    |           |           |
    |           |           +------ failure must release B and A
    |           +------------------ failure must release A
    +------------------------------ no resource acquired
```

Success path 與 Error path 共用同一份資源狀態。錯誤處理不是「最後補幾個 `if`」，而是 CFG 的正式部分。

---

# 3. Fundamental Concepts

## 3.1 `if` 的 Controlling expression

C17 要求 `if` 的 Controlling expression 具有 Scalar type，也就是 Arithmetic type 或 Pointer type。Expression 與 0 比較不相等時走 True edge：

```c
if (count) {
    /* count != 0 */
}

if (pointer) {
    /* pointer compares unequal to a null pointer */
}
```

Struct 或 Union 不能直接當 Condition。整數 Promotion、Signed / Unsigned 比較與 Short-circuit 的細節已在 [Chapter 02](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md) 說明；本章只關心這些 Expression 產生哪些控制邊。

賦值 Expression 可合法出現在 Condition：

```c
if ((status = read_status()) != STATUS_OK) {
    handle_error(status);
}
```

它不是 UB，但很容易與 `==` 打錯混淆。若真的需要，使用額外括號、清楚型別與 Compiler warning；介面複雜時，先獨立 Assignment 再判斷通常更易讀。

## 3.2 `else`、大括號與 Guard clause

`else` 會配對到語法上最近、尚未配對的 `if`。省略大括號容易讓縮排與真實結構不一致：

```c
/* Wrong style: indentation does not control the grammar. */
if (ready)
    if (valid)
        start();
    else
        report_error();
```

所有 Control body 使用 `{}`，可以消除這類視覺歧義。

Guard clause 先處理不能繼續的條件：

```c
enum parse_status parse_header(
    const uint8_t *input,
    size_t input_size,
    struct header *output)
{
    if ((input == NULL) || (output == NULL)) {
        return PARSE_INVALID_ARGUMENT;
    }

    if (input_size < HEADER_SIZE) {
        return PARSE_TRUNCATED;
    }

    if (!marker_is_valid(input)) {
        return PARSE_BAD_MARKER;
    }

    return decode_header(input, output);
}
```

Guard clause 適合在尚未取得資源、尚未修改 Caller-visible state 時提早返回。開始持有多個資源後，任意 Early return 反而容易漏掉 Cleanup；這時應使用單一 Cleanup 區域或明確的 Resource abstraction。

## 3.3 `switch` 的型別與 Case

`switch` 的 Controlling expression 必須具有 Integer type，Enum 也屬於此類。Expression 先做 Integer promotions；每個 `case` 必須是 Integer constant expression，並轉成 Promotion 後的 Controlling type。

```c
switch (state) {
case STATE_IDLE:
    handle_idle();
    break;

case STATE_ACTIVE:
    handle_active();
    break;

default:
    handle_invalid_state();
    break;
}
```

重要規則：

- 轉換後的 Case value 不得重複，否則違反 Constraint，Implementation 必須診斷。
- 一個 `switch` 最多一個 `default`。
- 沒有 Case match 且沒有 `default` 時，不執行 Switch body 內的任何 Statement。
- `break` 離開最內層的 `switch` 或 Loop。
- Case label 不建立 Scope，也不自動阻止 Fallthrough。

## 3.4 Fallthrough 是定義良好的控制邊

```c
switch (command) {
case COMMAND_RESET_AND_START:
    reset_device();
    /* Intentional fallthrough: start after reset. */
case COMMAND_START:
    start_device();
    break;

default:
    reject_command();
    break;
}
```

Fallthrough 不是 UB；危險在於它可能是遺漏 `break`。C17 沒有標準 `[[fallthrough]]` Attribute，應使用清楚註解或專案已驗證的 Compiler abstraction，不可把 C23 / C++ Attribute 當成 C17 保證。

Default policy 需要依 Domain 選擇：

- 外部輸入、Memory corruption 或不可信 Cast 可能產生非 Enumerator value 時，Fail-safe `default` 很重要。
- 完全受控的內部 Enum 有時刻意省略 `default`，讓 `-Wswitch-enum` 在新增 Enumerator 時提醒未處理 Case。

不存在「所有 Switch 一定要有／一定不能有 `default`」的通用規則。

## 3.5 Case scope 與初始化

C17 的 Label 必須接在 Statement 前，Declaration 本身不是 Statement。Case 內需要 Local declaration 時，使用 Compound statement：

```c
switch (event) {
case EVENT_DATA: {
    const size_t length = read_length();
    consume(length);
    break;
}

case EVENT_STOP:
    stop();
    break;

default:
    reject_event();
    break;
}
```

控制可以直接跳到 Case label，略過 Label 前的 Statement 與普通 Initializer。不要依賴放在第一個 Case 前的初始化會執行，也不要讓不同 Case 共用一個可能尚未初始化的 Local Object。

---

# 4. Language Perspective

## 4.1 `while`：先測試再執行

```text
        +------------------+
        | evaluate condition|
        +----+---------+---+
             |true     |false
             v         v
          [ body ]   [ exit ]
             |
             +-----------> condition
```

Condition 第一次就是 False 時，Body 執行 0 次。適合「可能完全不做」的走訪與等待。

```c
size_t index = 0U;

while (index < count) {
    process(values[index]);
    ++index;
}
```

## 4.2 `do-while`：至少執行一次

```c
do {
    result = perform_attempt();
} while (result == RESULT_RETRY);
```

Body 先執行，再測試 Condition，所以至少一次。這不代表它天然適合 Retry；仍需有 Attempt / Deadline bound。尾端的分號是語法的一部分：

```c
do {
    service_once();
} while (should_continue());
```

## 4.3 `for` 的四個階段

```text
clause-1 (once)
       |
       v
expression-2? ---- false ----> exit
       |
      true
       v
      body
       |
       v
expression-3
       |
       +---------------------> expression-2
```

```c
for (size_t index = 0U; index < count; ++index) {
    process(values[index]);
}
```

- Clause-1 執行一次。若是 Declaration，其 Scope 延伸到整個 Loop，且此處只能宣告 Automatic 或 `register` Object。
- Expression-2 每次 Body 前判斷；省略時，語意上視為非零常數。
- Expression-3 在每次正常 Body 之後執行。
- Body 可執行 0 次。

`for (;;)` 因省略 Expression-2，形成明確的 Constant-condition endless loop；是否真的應永不返回仍是系統設計問題。

## 4.4 `break` 與 `continue`

| Statement | 所在結構 | 轉移位置 |
|---|---|---|
| `break` | Loop | 離開最內層 Loop |
| `break` | `switch` | 離開最內層 `switch` |
| `continue` | `for` | 先到 Expression-3，再做下一次 Condition |
| `continue` | `while` | 到下一次 Condition |
| `continue` | `do-while` | 到尾端 Condition |

`switch` 本身不是 `continue` 的目標。若 `switch` 位於 Loop 內，Case 中的 `continue` 會作用到最內層 Loop：

```c
for (size_t index = 0U; index < count; ++index) {
    switch (items[index].kind) {
    case ITEM_IGNORED:
        continue; /* Continues the for loop. */

    case ITEM_DATA:
        process(&items[index]);
        break;

    default:
        report_invalid(index);
        break;
    }
}
```

`break` 與 `continue` 都只作用到最內層結構。想一次離開多層 Loop，通常應抽成 Function、使用狀態變數，或在確實改善資源流程時使用 `goto`，而不是堆疊難以追蹤的 Flag。

## 4.5 Reverse loop 與 Unsigned trap

錯誤：

```c
/* Wrong: size_t is unsigned, so index >= 0U is always true. */
for (size_t index = count - 1U; index >= 0U; --index) {
    process(values[index]);
}
```

`count == 0U` 時，Initializer 已 underflow；即使非零，Condition 也永遠為 True。安全的常見寫法：

```c
for (size_t index = count; index > 0U; --index) {
    process(values[index - 1U]);
}
```

這同時正確處理 Empty range。Unsigned conversion 與 Wraparound 的完整規則請回顧 Chapter 02。

## 4.6 `return` 與 Reachability

`return` 結束目前 Function；它不會自動釋放 C 資源、解鎖或取消硬體操作。Expression 形式必須符合 Function return type，轉換與 Missing return 的細節在 [Chapter 04](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md) 說明。

Multiple return 是合法 C，不必為了「單一出口」把所有 Function 變成深層巢狀。實務分界：

- 尚未取得資源：Guard return 常最清楚。
- 已取得一個且語意簡單：每條 Return 明確 Cleanup 也可接受。
- 已依序取得多個資源：共同的反向 Cleanup ladder 較不易遺漏。

無條件 `return` 之後的 Statement 不可達。Compiler warning 可找到部分 Dead code，但「可達」不等於「測試一定走到」，也不代表路徑安全。

## 4.7 `goto` 的合法範圍與限制

`goto` 只能跳到同一 Function 內的 Label。它不是自動 Cleanup，也不會呼叫 Destructor；C 沒有 C++ RAII 的隱含離開動作。

```c
status = acquire_first(&first);
if (status != STATUS_OK) {
    return status;
}

status = acquire_second(&second);
if (status != STATUS_OK) {
    goto cleanup_first;
}

status = operate(first, second);

release_second(second);
cleanup_first:
release_first(first);
return status;
```

Cleanup ladder 應：

- 只釋放已成功取得的資源。
- 依取得的反向順序釋放。
- 保留原始、最能採取行動的 Error status。
- 讓每個 Label 的資源狀態可從名稱看出。

C17 不允許從 Scope 外 `goto` 進入含 Variably modified type Object 的 Scope，VLA 是常見例子；這是 Constraint violation。跳過普通 Initializer 可能語法合法，但若之後讀取未初始化的 Automatic Object，會產生 Indeterminate-value 風險。避免用 `goto` 建立這種路徑。

另外，C17 Label 必須接 Statement。若 Label 後只剩 `}`，需寫 Null statement：

```c
done:
    ;
}
```

---

# 5. Compiler Perspective

## 5.1 Source 結構會轉成 CFG

Compiler 不需要保留每個 Source-level `if` 的樣子。它可以：

- 把簡單 Condition 轉成 Conditional move。
- 合併共同的 Error tail。
- 移除證明不可達的 Branch。
- Unroll、Vectorize 或完全移除 Loop。
- 將 `switch` 實作成比較鏈、Jump table 或其他形式。

前提是對所有 Standard-defined execution 保持相同 Observable behavior。不要依 Source 中「只有一行」就推論 Timing，也不要假設 `switch` 必然比 `if` 快。

## 5.2 Undefined Behavior 會改變可達性推理

```c
if (value + 1 > value) {
    normal_path();
} else {
    overflow_path();
}
```

若 `value` 是 Signed integer，Compiler 可基於合法程式不發生 Signed overflow 進行推理，讓 `overflow_path` 被視為不可達。這不是 Compiler 忽略 Error handling，而是 Error check 本身建立在 UB 之後。應在運算前檢查，或使用設計好的 Unsigned arithmetic；詳細模式在 Chapter 02。

## 5.3 非常數無副作用 Loop 的終止假設

C17 允許 Implementation 對某類 Loop 假設它終究會終止：Controlling expression 不是 Constant expression，且 Condition、Body 與 `for` 的 Expression-3 不執行 I/O、Volatile access、Synchronization 或 Atomic operation。

```c
/* Wrong as a portable wait for another context. */
bool done = false;

while (!done) {
}
```

這項規則是 Optimizer permission，不應簡化成「Infinite loop 本身都是 UB」。它不套用到省略 Condition 的 `for (;;)`，也不套用到 Constant condition 的 `while (1)`。但即使 Source 能保留 Endless loop，普通非 `volatile` Flag 仍不是 Portable Thread / ISR synchronization。

Firmware 的 Idle、Fault 與 Reset wait 應使用平台文件定義的 Pattern，並納入 Watchdog、Diagnostic、Power 與 Debug 行為；不應只靠一個看似不會結束的普通 C Loop。

## 5.4 Branch hint 與最佳化不是正確性工具

Profile、Compiler extension 或 Link-time optimization 可能改善 Hot path，但不能修正缺少 Timeout、錯誤 Fallthrough 或 UB。先建立正確的 CFG 與可測 Edge，再以目標 Firmware 的 Measurement 決定是否需要調整 Layout。

---

# 6. CPU / Memory Perspective

CPU 層通常以 Compare、Conditional branch、Unconditional branch 與間接 Jump 實作控制轉移，已在 [Volume 01 Chapter 02](../../Volume01-Computer-Fundamentals/Part02-How-Program-Is-Executed/Chapter02-CPU-How-It-Executes-Code.md) 說明。

```text
C condition
    |
    v
Compiler proves types and paths
    |
    v
Compare / Test -----> Status or predicate
    |
    v
Branch / Select / Jump table
```

需要避免三個過度推論：

1. 一個 `if` 不保證恰好一條 Branch instruction。
2. Branch cost、Prediction 與 Pipeline penalty 是 Microarchitecture 特性，不是 C17 語意。
3. Loop counter、State 與 Local Object 不一定在 Memory；Compiler 可放 Register 或消除。

Embedded Timing 應在指定 Target、Compiler、Optimization、Memory wait state 與 Cache policy 下量測。Safety / Real-time analysis還需關注 Worst-case path，而不是只看平均速度最快的 Happy path。

---

# 7. Embedded Engineering Perspective

## 7.1 Guard clause 與 Commit point

良好的流程通常先拒絕不合法輸入，再做不可逆副作用：

```text
Validate Pointer / State
        |
Validate Length / Range
        |
Acquire required resources
        |
Perform operation
        |
Commit caller-visible state
        |
Cleanup and return status
```

若先寫 Register、清除 W1C Flag 或啟動 DMA，之後才發現 Length 不合法，Error path 可能無法回復。控制流程的順序本身就是 API Contract 的實作。

## 7.2 Bounded retry

Retry 必須先定義名詞：

- `max_attempts` 是總嘗試次數，還是第一次失敗後的 Retry 次數？
- `0` 代表完全不嘗試，還是使用預設值？
- 哪些 Error 是 Transient，哪些是 Permanent？
- Operation 是否 Idempotent？若第一次已部分成功，再做一次會不會重複寫入？

一個有界流程：

```text
attempt = 0
    |
    v
deadline reached? -- yes --> Timeout
    |
    no
    v
perform attempt
 |       |          |
OK    permanent   transient
 |       |          |
 v       v          v
Done    Error    attempt++
                    |
           attempt == max? -- yes --> Retry limit
                    |
                    no
                    +-------------> deadline check
```

不能讓每次 Retry 都重新取得一份完整 Timeout，否則 `N` 次嘗試可能等待 `N * timeout`，甚至在外層也 Retry 時失去總上限。使用整體 Absolute deadline 或從固定 Start tick 計算 elapsed time。

## 7.3 Timeout 與 Counter wrap

常見 Unsigned tick 模式：

```c
if ((uint32_t)(now_ticks - start_ticks) >= timeout_ticks) {
    return STATUS_TIMEOUT;
}
```

這利用 Unsigned modulo arithmetic，但仍有系統前提：觀察區間不能悄悄跨過一整個 Counter modulus，`timeout_ticks` 也必須在專案定義的可表示範圍內。不要把它改寫成 `now > start + timeout`，後者的加法可能先 Wrap。

若 Function 在每次 Poll 都餵 Watchdog，即使完全沒有 Progress，系統可能從「可被 Watchdog 偵測的 Hang」變成永久卡住。Watchdog 是否在 Retry loop 中服務，必須服從 Recovery policy，而不是固定 Best practice。

## 7.4 Polling 與 Interrupt-driven flow

Polling 不是天然錯誤。它可能適合：

- Boot early stage，Interrupt 尚未啟用。
- 操作預期在幾個 Cycle 內完成。
- 系統簡單，Latency / Power budget 可接受。

但完整 Polling loop 至少有：

```text
Read status
  | ready ----------> Success
  | hardware error -> Failure / recovery
  | timeout --------> Timeout
  | otherwise ------> Optional bounded wait, then poll again
```

Interrupt-driven design 不是把 Polling Condition 搬到 ISR；它引入另一個非同步 Execution context，以及共享狀態、Ordering 與 Lifetime 問題。這些屬於 Volume 04。`volatile` 可讓指定 Access 保有語言層可觀察性，但不提供 Atomicity、Cache coherence 或 Thread / ISR synchronization。

## 7.5 State machine：一次處理一個 Event

State machine 把「允許的路徑」明確列出：

```text
          START             READY
 [OFF] ----------> [STARTING] ----------> [RUNNING]
   ^                     |                    |
   | RESET               | ERROR             | ERROR
   |                     v                    v
   +------------------ [FAULT] <--------------+
                         ^
                         | invalid events rejected
```

語言層的安全模式：

1. 驗證 State / Event domain。
2. 以 `switch` 選擇 Transition。
3. 執行有界 Action。
4. Action 成功後才 Commit `next_state`。
5. 不允許的 State / Event pair 回傳明確 Error。

Enum 不是 Wire format，也不能阻止 Memory corruption 產生非 Enumerator value，所以仍需 Invalid-state path。Event queue、Hierarchical state machine 與 Event-driven architecture 留到 Volume 09；本章只建立有限控制轉移。

---

# 8. Safety / Security Perspective

## 8.1 Input-controlled bound

攻擊者若能控制 `count`、Depth 或 Retry limit，就可能把小型 Parser 變成 CPU exhaustion 或 Stack exhaustion。驗證必須在進入 Loop / Recursion 前完成：

```c
if (record_count > MAX_RECORDS_PER_PACKET) {
    return PARSE_LIMIT_EXCEEDED;
}

for (size_t index = 0U; index < record_count; ++index) {
    status = parse_record();
    if (status != PARSE_OK) {
        return status;
    }
}
```

`MAX_RECORDS_PER_PACKET` 應來自 Protocol 與 CPU budget，不只是型別最大值。

## 8.2 Fail-open 與 Fail-closed

`default` 或 Error path 如何處理 Invalid state，取決於 Safety / Security goal：

- Access-control decision 通常在不確定時拒絕。
- 某些 Safety actuator 需要進入明確 Safe state。
- Logging failure 不一定能阻止核心 Recovery。

不能把「任何 Error 都繼續」或「任何 Error 都 Reset」寫成通用規則。應記錄 Threat model、Hazard analysis 與 Recovery contract。

## 8.3 Cleanup failure

Cleanup 本身也可能失敗，例如 Bus unlock、Flush、Close 或 Hardware reset。流程需決定：

- 保留 Primary operation error，還是 Cleanup error 更嚴重？
- 是否需要進入 Faulted state，阻止 Handle 再使用？
- 哪些 Diagnostic 能在低資源情境安全記錄？

不要讓 Cleanup success 覆蓋原始 Error，也不要為了回報第二個 Error 而遺失系統已部分修改的事實。

## 8.4 Coverage 不是正確性證明

執行到每個 Statement 仍可能漏掉 Decision 的 False edge；跑過 True / False 也不代表複合 Condition 中每個 Atomic condition 的影響已被隔離。Coverage 是「哪些路徑有被觀察」的證據，不是沒有 Bug 的證明。

### Statement Coverage

每個可執行 Statement 至少執行一次。

### Decision / Branch Coverage

每個 Decision 的結果都走過，例如 `if` 的 True / False、`switch` 各 Case 與 No-match path。

### Condition Coverage

複合 Decision 中每個 Atomic condition 都曾為 True 與 False，但不一定證明它能獨立改變 Decision。

### MC/DC

Modified Condition / Decision Coverage 要求每個 Atomic condition 能在其他相關 Condition 維持適當固定時，獨立改變整體 Decision outcome。考慮：

```c
decision = enabled && (primary_ready || backup_ready);
```

一組 Unique-cause 示範：

| Test | enabled | primary_ready | backup_ready | Decision |
|---:|---:|---:|---:|---:|
| 1 | 0 | 1 | 0 | 0 |
| 2 | 1 | 1 | 0 | 1 |
| 3 | 1 | 0 | 0 | 0 |
| 4 | 1 | 0 | 1 | 1 |

- Test 1 / 2 顯示 `enabled` 獨立影響結果。
- Test 2 / 3 顯示 `primary_ready` 獨立影響結果。
- Test 3 / 4 顯示 `backup_ready` 獨立影響結果。

Short-circuit 會影響哪些 Operand 實際求值；測試工具與採用的 MC/DC 定義必須一致。Certification-specific 變體與 Instrumentation 留到 Volume 02 Chapter 14。

Loop 測試至少涵蓋 0、1、多次、最大 Bound、正常 Exit、`break`、Timeout 與 Error；State machine 則要涵蓋 State / Event pair、Invalid state 與 Action failure。

---

# 9. Code Examples

以下完整範例位於 `code/Volume02/Chapter03/`。它們沒有硬體依賴，方便以 C17 與專案 Warning flags 驗證。

## 9.1 Guard clause

[`guard_clauses.c`](../../../code/Volume02/Chapter03/guard_clauses.c) 先檢查 Output Pointer 與數值範圍，再做 Narrowing 與 Commit。失敗時 Output 保持不變，示範 Guard clause 適合放在尚未取得資源的階段。

## 9.2 Reverse cleanup ladder

[`cleanup_ladder.c`](../../../code/Volume02/Chapter03/cleanup_ladder.c) 依序取得 Clock 與 Bus 狀態，並透過 Label 只釋放已取得資源。Success 與三個 Failure path 最後都回到一致狀態。

## 9.3 Bounded retry + Deadline

[`bounded_retry.c`](../../../code/Volume02/Chapter03/bounded_retry.c) 明確把 `max_attempts` 定義為總 Poll 次數，區分 Busy 與 Permanent error，並使用從固定 Start tick 計算的整體 Timeout。

## 9.4 Enum + `switch` State machine

[`state_machine.c`](../../../code/Volume02/Chapter03/state_machine.c) 驗證 State / Event pair，Action failure 時不 Commit State，並以 `default` 偵測非 Enumerator state。

## 9.5 MC/DC decision set

[`mcdc_decision.c`](../../../code/Volume02/Chapter03/mcdc_decision.c) 將四個測試向量寫成可執行 Table，逐一證明三個 Atomic condition 對 Decision 的獨立影響。

這些範例呈現 Control-flow pattern，不聲稱具備 ISR safety、Hard real-time bound 或 Hardware recovery。那些屬性需要目標平台證據。

---

# 10. Common Mistakes

## 10.1 省略大括號並相信縮排

Grammar 不看縮排；新增一行就可能改變控制結構。所有 Body 使用 `{}`。

## 10.2 把 Assignment condition 一律當 UB

它是合法 C，但容易誤寫與誤讀。意圖不明時拆成 Assignment + Check。

## 10.3 認為 Fallthrough 是未定義行為

Fallthrough 有明確語意；問題是意圖不明。刻意使用時清楚標示。

## 10.4 每個 `switch` 都機械式加 `default`

外部狀態需要 Fail-safe path；內部 Exhaustive enum 可能刻意讓 Warning 發現新 Enumerator。依 Domain 決定。

## 10.5 在 Case label 前放必要初始化

控制可直接跳到 Case，略過前方 Statement。Case-local Object 使用 Compound statement。

## 10.6 `size_t` 反向 Loop 寫 `index >= 0U`

Unsigned 永不小於 0，且 `count - 1U` 在 Empty input 先 Wrap。使用 `index > 0U` 與 `index - 1U`。

## 10.7 `continue` 跳過 Progress

若 Progress update 位於 Body 尾端，Early `continue` 可能讓 Condition 永遠不變。`for` 的 Expression-3 或 `continue` 前的明確更新較安全。

## 10.8 Retry 沒有總上限

只有單次 Timeout、每次又重新計時，不代表整體有界。設 Total attempts 與 Absolute deadline。

## 10.9 對 Permanent error 仍重試

Invalid argument、Integrity failure 或不支援 Command 通常不會因重做而成功，反而增加延遲與副作用。

## 10.10 用 `goto` 期待自動 Cleanup

`goto` 只轉移 Control；每個 Label 仍要明確釋放正確資源，並保持 Error status。

## 10.11 以 `volatile bool done` 當完整同步

它不建立 Atomicity、Ordering 或 Happens-before。Thread / ISR synchronization 是平台與 C memory model 問題。

## 10.12 看到 100% Statement coverage 就宣稱流程完整

False edge、Error edge、Condition independence、Loop bound 與 Invalid state 仍可能沒有測到。

---

# 11. Undefined / Implementation-defined Behavior

| 分類 | 控制流程案例 | 工程判斷 |
|---|---|---|
| Constraint / diagnostic required | `if` 使用 Struct；`switch` 使用非 Integer type；重複 Case；多個 `default`；結構外使用 `break` / `continue`；`goto` 進入 Variably modified Object scope | 修正 Source，不把 Diagnostic suppression 當解法 |
| Standard-defined but risky | Intentional Fallthrough；Assignment condition；無 Match 且無 `default`；Constant-condition endless loop；跳過普通 Initializer | 語意可定義，但需證明後續不讀 Indeterminate value且符合系統需求 |
| Unspecified | Function arguments 等 Expression 的部分求值先後 | Control correctness 不依賴未指定順序；細節連回 Chapter 02 |
| Undefined Behavior | Condition / Body 內 Signed overflow；越界存取；讀取不合法 Indeterminate value；使用非 `void` Function 缺少值的結果 | 在運算與存取前驗證，開啟 Warning / Static analysis |
| Implementation / optimizer permission | 符合條件的非常數、無可觀察副作用 Loop 可被假設終止 | 不把普通 Flag busy-wait 當同步或永久 Loop |
| Platform-specific | Polling 的 MMIO access、ISR context、Watchdog、Tick source、Atomicity、Worst-case timing | 依 BSP / RTOS / ABI 與 Target measurement 定義 |

## 11.1 跳過普通初始化不必然立刻 UB

```c
goto use_value;

int value = 3;

use_value:
consume(value);
```

Forward jump 本身在沒有 VLA / Variably modified scope 問題時可能語法合法；真正問題是 `value` 的 Initializer 被跳過，之後讀取 Indeterminate value 可能造成 UB。應描述精確原因，不把所有 Forward `goto` 一概標成 UB。

## 11.2 Empty statement 是合法 Statement

```c
while (hardware_busy()) {
    /* Intentional bounded polling body belongs here. */
}
```

不小心寫成：

```c
while (condition());
{
    work();
}
```

第一行已是一個 Body 為 Empty statement 的 Loop；後面的 Block 無條件執行一次。這通常是 Bug，卻不是語法錯誤。Mandatory braces 與 Warning 能降低風險。

---

# 12. Best Practices

- 所有 `if` 與 Loop body 使用大括號；Case-local Declaration 使用 Compound statement 建立清楚 Scope。
- Condition 優先表達 Domain intent；複雜 Assignment / Side effect 拆成具名步驟。
- Guard clause 用於尚未取得資源的 Invalid input 與不允許狀態。
- 每個 Loop 記錄 Invariant、Progress、Exit 與最大 Iteration count。
- 測試 Empty、One element、Boundary 與 Maximum-size input。
- `switch` 的 Fallthrough 必須有明確意圖；Case-local Declaration 使用 Compound statement。
- Default policy 依 Trust boundary 與 Exhaustiveness warning 取捨。
- Error path 保留 Primary status，並描述 Partial progress。
- 多資源 Cleanup 依取得反向順序，只釋放成功取得的資源。
- Retry 明確區分 Attempt 與 Retry，分類 Transient / Permanent error。
- 使用整體 Deadline，不讓每次 Retry 重設無界等待。
- Timeout arithmetic 使用已驗證的 Unsigned elapsed-time pattern 與明確 Wrap 假設。
- State machine 只在 Action 成功後 Commit next state，並處理 Invalid state / event。
- Polling 同時檢查 Ready、Hardware error、Timeout 與 Recovery edge。
- Constant endless loop 仍需符合 Watchdog、Power、Diagnostic 與 Debug policy。
- Coverage review 同時看 Branch、Condition、Loop bound、Error path 與 State transition。
- Performance 優化以 Target measurement 為準，不用 `switch` / `if` 外觀猜 Instruction cost。

---

# 13. Interview Questions

## Q1：`while` 與 `do-while` 的核心差異是什麼？

`while` 在 Body 前測試，因此可能執行 0 次；`do-while` 在 Body 後測試，因此至少執行 1 次。成熟答案還要說明是否「至少一次」符合 Domain，並指出兩者都需要 Progress 與 Bound。

## Q2：`continue` 在 `for` 中會跳到哪裡？

它先轉移到 Expression-3，再回到 Expression-2；不是直接回 Body 開頭。`while` 與 `do-while` 則到各自的 Condition。這會影響 Counter update 與 Side effect。

## Q3：`switch` Fallthrough 是 UB 嗎？

不是，它是 Standard-defined control flow。風險是遺漏 `break` 與意圖不明；C17 應用註解或專案 abstraction 標示 Intentional fallthrough。

## Q4：為什麼 `for (size_t i = n - 1; i >= 0; --i)` 有問題？

`size_t` 是 Unsigned，`i >= 0` 永遠為 True；`n == 0` 時 `n - 1` 先 Wrap。可改成 `for (size_t i = n; i > 0; --i) use(i - 1);`。

## Q5：`goto` 何時可能比多個 Early return 更安全？

當 Function 已依序取得多個 C 資源，集中式 Cleanup ladder 可確保反向釋放且不漏路徑。`goto` 只做控制轉移，Label 仍須對應明確資源狀態；未取得資源前的 Guard return 通常更直接。

## Q6：如何讓 Retry 保證有上限？

定義總 Attempts、區分 Permanent / Transient error，並使用不在每次 Retry 重設的整體 Deadline。還要確認 Operation 是否 Idempotent，以及 Watchdog policy 是否需要 Progress 證據。

## Q7：`while (!done) {}` 為什麼不是 Portable 的 ISR / Thread wait？

普通 Object 沒有同步語意，而且符合條件的非常數、無可觀察副作用 Loop 可被 Implementation 假設終止。單加 `volatile` 也不提供 Atomicity、Ordering 或 Happens-before；應使用平台 / C memory model 定義的同步。

## Q8：Branch coverage 與 MC/DC 差在哪裡？

Branch coverage 要求每個 Decision outcome 被走過；MC/DC 進一步要求每個 Atomic condition 能獨立改變整個 Decision 結果。100% Branch coverage 不必然達到 MC/DC，兩者也都不是正確性證明。

---

# 14. Exercises

## Easy

### E1

畫出以下程式的 CFG，列出 True / False edge，並說明 `else` 配對哪個 `if`：

```c
if (ready) {
    if (valid) {
        run();
    }
} else {
    stop();
}
```

### E2

修正一個能正確處理 `count == 0U` 的 `size_t` 反向 Loop，並寫出它的 Invariant、Progress 與 Bound。

## Medium

### M1

設計 `switch` 處理五個 Command，其中兩個刻意共享 Action。標示 Intentional fallthrough，並解釋你是否加入 `default` 以及原因。

### M2

某 Driver 依序 Enable clock、Lock bus、Start DMA。為三個步驟各自失敗的情況畫出 Cleanup ladder，說明 Primary error 與 Cleanup error 如何保存。

## Hard

### H1

設計 Polling API 的完整 CFG，必須包含 Ready、Busy、Permanent hardware error、Timeout、Retry limit 與 Watchdog policy。說明如何證明 Worst-case Poll 次數。

### H2

為四狀態、六事件的 State machine 建立 Transition table。測試所有允許 Transition、Invalid State / Event pair、Action failure，以及 State 只在成功後 Commit。

## Interview Challenge

### I1

面試官展示：

```c
while (!ready_flag) {
}
```

請從 C17 Optimizer permission、`volatile` 限制、Atomicity / Ordering、Timeout、Interrupt context、Power 與 Watchdog 七個角度說明為何不能只回答「加 `volatile`」。

---

# 15. Review Checklist

- [ ] 我能把 `if`、Loop、`switch` 畫成 CFG Edge。
- [ ] 我知道 Controlling expression 需要哪類型別。
- [ ] 我知道 `else` 配對規則，並一律使用大括號。
- [ ] 我能解釋 Case conversion、Duplicate Case 與 Fallthrough。
- [ ] 我知道 Case label 與 Local declaration 的 Scope pattern。
- [ ] 我能精確描述三種 Loop 的求值順序。
- [ ] 我能為 Loop 寫出 Invariant、Progress 與 Bound。
- [ ] 我知道 `break` / `continue` 作用於最內層哪個結構。
- [ ] 我能寫出 Empty-safe 的 Unsigned reverse loop。
- [ ] 我知道何時使用 Guard return，何時使用 Cleanup ladder。
- [ ] 我知道 `goto` 進入 VLA / Variably modified scope 的限制。
- [ ] 我能區分 Transient / Permanent error 與 Attempt / Retry。
- [ ] 我能設計不被每次 Retry 重設的整體 Deadline。
- [ ] 我能建立有 Invalid-state path 的 Enum + `switch` State machine。
- [ ] 我不會用普通或僅 `volatile` Flag 宣稱完成 ISR / Thread synchronization。
- [ ] 我能區分 Statement、Branch、Condition coverage 與 MC/DC。
- [ ] 我知道 Coverage 是測試證據，不是正確性證明。

---

# 16. Summary

本章最重要的 Mental Model 是：

> **控制流程是一組可證明的 Edge；每個 Decision 要有明確 Domain，每個 Loop 要有 Progress 與 Bound，每個 Error path 要把資源與狀態帶回已定義的位置。**

Selection 建立路徑：

```text
if / switch
    -> validate domain
    -> choose one explicit edge
    -> handle invalid or no-match state
```

Iteration 建立重複：

```text
Invariant
    -> condition
    -> bounded work
    -> progress
    -> exit / timeout / error
```

Error handling 建立回復：

```text
Guard before acquisition
    -> acquire in order
    -> operate
    -> release in reverse order
    -> preserve actionable status
```

必須保留的結論：

- `if` 接受 Scalar condition；`switch` 接受 Integer condition，且 Promotions 會影響 Case matching。
- Fallthrough、Assignment condition 與 Empty statement 都可能是合法但高風險的 C。
- `continue` 的目的地依 Loop 種類不同，可能影響 Progress。
- `goto` 可讓多資源 Cleanup 更清楚，但不會自動釋放任何資源。
- Retry 同時需要 Attempt bound、Overall deadline、Error classification 與 Idempotency contract。
- Polling 必須有 Ready、Error、Timeout 與 Recovery edge；Interrupt 會引入另一 Execution context。
- State machine 應驗證 State / Event，Action 成功後才 Commit。
- 非常數、無可觀察副作用 Loop 有特殊 Optimizer permission；Constant endless loop 仍需平台 policy。
- MC/DC 比 Branch coverage 更深入，但 Coverage 仍不能取代 Boundary analysis 與正確性證明。

下一章將在這些控制邊界上加入 Function boundary，說明 Parameter、Return value、Ownership 與 API Contract 如何跨模組傳遞責任。

---

# Further Reading

- ISO/IEC 9899:2018：Selection、Iteration 與 Jump statement 規則。
- CERT C：Loop bound、Error handling、Integer range 與 Control-flow 相關規則。
- MISRA C：Essential type、Control statement body、Single point of exit 與可達性相關指引；實際採用規則以專案版本為準。
- 目標 Compiler 文件：CFG dump、Unreachable-code、Switch 與 Loop optimization diagnostics。
- 目標 BSP / RTOS 文件：Tick、Watchdog、Polling、ISR 與 Critical-section contract。
- [Volume 01 Chapter 01 — Boot 與 Startup control flow](../../Volume01-Computer-Fundamentals/Part01-How-Computer-Really-Works/Chapter01-What-Happens-When-You-Press-Power.md)。
- [Volume 02 Chapter 02 — Conversion、Sequencing 與 Timeout arithmetic](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)。
- [Volume 02 Chapter 04 — Return、Status 與 Failure postcondition](Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
