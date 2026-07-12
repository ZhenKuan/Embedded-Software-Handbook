---
title: "Chapter 04 — 函式、參數、回傳值與 API 契約"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 04 — 函式、參數、回傳值與 API 契約

> 函式呼叫不是把控制流程「送進另一段程式碼」而已；它是在 Caller 與 Callee 之間交換值、權限、責任與失敗語意的一次契約邊界。

---

## Learning Objectives

完成本章後，你應該能夠：

- 分辨 Function declaration、prototype、definition 與 function type。
- 解釋 C 為何只有 Pass by Value，以及傳入 Pointer 時究竟複製了什麼。
- 設計能清楚表達輸入、輸出、容量與可修改性的參數。
- 說明 Array parameter adjustment，以及為何 `sizeof` 無法在 Callee 內推回陣列長度。
- 選擇合適的回傳模式，將執行狀態與輸出資料分離。
- 為 API 寫出可檢查的前置條件（Precondition）與後置條件（Postcondition）。
- 表達 Pointer、Buffer、Handle 與其他資源的所有權（Ownership）及生命週期。
- 辨識 Variadic function、遞迴與不相容 Function Pointer 的風險。
- 分辨可重入性（Reentrancy）、Thread safety 與 ISR-callable。
- 說明 Pure / Impure function 對測試、最佳化與硬體副作用的意義。
- 從 Compiler、CPU、Stack 與 ABI 觀點解釋函式，但不把常見實作誤當成 C17 保證。
- 在 Security boundary 先驗證長度、範圍、狀態與物件生命週期，再進行運算或寫入。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Variable、Object、Type 與 Value](Chapter01-Variables-Objects-Types-and-Values.md)，特別是 object lifetime、storage duration 與 declaration / definition。
- [Volume 02 Chapter 02：Integer、Operator、Promotion 與 Conversion](Chapter02-Integer-Types-Operators-Promotions-and-Conversions.md)，特別是 narrowing conversion、signed / unsigned 與 overflow check。
- [Volume 02 Chapter 03：控制流程、分支、迴圈與錯誤路徑](Chapter03-Control-Flow-Branches-Loops-and-Error-Paths.md)，特別是 Guard clause、Cleanup、Retry 與 Timeout path。
- [Volume 01 Chapter 02：CPU 如何執行程式](../../Volume01-Computer-Fundamentals/Part02-How-Program-Is-Executed/Chapter02-CPU-How-It-Executes-Code.md)，了解 call、return 與 Stack Frame 的概念。
- [Volume 01 Chapter 04：Register 與 CPU State](../../Volume01-Computer-Fundamentals/Part04-Undefined-Behavior/Chapter04-Register-How-CPU-Holds-and-Uses-Data.md)，了解 Calling Convention、Caller-saved 與 Callee-saved。

閱讀本章也需要基本的 `if`、`return` 與 error path 知識。

---

# 1. Motivation / Why This Matters

函式常被教成「輸入參數、執行工作、回傳結果」。這個模型沒有錯，但不足以設計 Firmware API。考慮：

```c
/* Conceptual example: declarations only. */
int read_data(char *buffer, int length);
```

只看這個宣告，Caller 無法確定：

- `buffer` 是輸入、輸出，還是兩者皆是？
- `length` 的單位是 byte、element 還是 word？
- `length` 可否為負數？
- Buffer 至少要有多大？
- 函式成功時回傳 byte count，失敗時回傳負數，還是回傳其他狀態？
- 失敗時 Buffer 保持不變，還是可能包含部分資料？
- 可否由 ISR 呼叫？會不會等待 Lock、配置記憶體或阻塞？
- Callee 會保留 `buffer`，在函式返回後繼續使用嗎？

一個能編譯的 signature 不一定是一個可安全使用的 API。對 Embedded system 而言，模糊契約會在模組邊界放大成：

- Buffer overflow 或長度截斷。
- Driver error 被誤認為有效資料。
- ISR 與 Thread 之間的 deadlock 或 race condition。
- Caller 已釋放 Buffer，但非同步操作仍持有 Pointer。
- 部分更新讓裝置或狀態機進入不一致狀態。
- 不相容宣告跨 Translation Unit，直到特定 ABI 或最佳化設定才暴露。

因此本章的核心問題不是「怎麼宣告函式」，而是：

> 如何讓型別、參數與回傳值共同承載一份可被 Caller、Callee、Compiler、測試與維護者理解的契約？

---

# 2. Mental Model

把函式想成一個有明確邊界的狀態轉換：

```text
Caller-owned state
       |
       |  values + borrowed access + explicit capacity
       v
+---------------- API boundary ----------------+
|  1. Validate preconditions                   |
|  2. Compute using valid objects              |
|  3. Commit observable changes                |
|  4. Produce status and output                |
+----------------------------------------------+
       |
       v
Postconditions visible to Caller
```

這個模型有四個關鍵：

1. **Value crossing**：C 的 argument 都以值傳遞，Pointer argument 也只是複製位址值。
2. **Access authority**：Pointer 讓 Callee 能存取另一個 Object；`const` 可限制透過該 Pointer 的修改能力。
3. **Lifetime and ownership**：Pointer 有效不只取決於非 `NULL`，也取決於所指 Object 是否仍存在、大小是否足夠、對齊是否正確，以及存取權是否允許。
4. **Observable result**：回傳值、Output parameter、共享狀態、I/O 與 MMIO 都可能是結果。好的契約會說明成功與失敗各自留下什麼狀態。

## 2.1 宣告只描述型別，完整契約還需要語意

```c
/* Conceptual example: public interface fragment. */
typedef enum {
    SENSOR_STATUS_OK = 0,
    SENSOR_STATUS_INVALID_ARGUMENT,
    SENSOR_STATUS_NOT_READY,
    SENSOR_STATUS_IO_ERROR
} sensor_status_t;

sensor_status_t sensor_read_temperature(
    const struct sensor *device,
    int32_t *temperature_milli_celsius);
```

型別已經表達：

- `device` 是借用的輸入，Callee 不透過此 Pointer 修改其 Object。
- `temperature_milli_celsius` 是可修改的輸出位置。
- 溫度單位由名稱明示。
- 回傳值屬於有限的 status domain，不與溫度值混在一起。

但文件仍須補上：

- 兩個 Pointer 是否可為 `NULL`。
- 失敗時輸出是否保持不變。
- 函式是否會等待硬體。
- 可在哪些執行 Context 呼叫。
- `device` 與輸出 Object 必須存活多久。

Function signature 是契約的可機器檢查部分，不是契約的全部。

---

# 3. Fundamental Concepts

## 3.1 Function declaration、prototype 與 definition

Function declaration 告訴 Compiler 函式名稱與型別：

```c
int32_t clamp_i32(int32_t value, int32_t minimum, int32_t maximum);
```

上式也是 Function prototype，因為參數型別完整列出。參數名稱在 prototype 中可以省略：

```c
int32_t clamp_i32(int32_t, int32_t, int32_t);
```

名稱不屬於 function type，但保留有意義的名稱通常更適合 public header，因為它能提示每個位置的語意。

Function definition 同時提供 body：

```c
int32_t clamp_i32(int32_t value, int32_t minimum, int32_t maximum)
{
    if (value < minimum) {
        return minimum;
    }

    if (value > maximum) {
        return maximum;
    }

    return value;
}
```

跨 Translation Unit 使用的函式，應在共用 Header 提供 prototype，Definition 所在的 `.c` 也 include 同一 Header。這讓 Compiler 在 Definition 與呼叫點都能比對同一份介面。

## 3.2 `f(void)` 與 `f()` 在 C17 不相同

```c
void watchdog_kick(void);  /* prototype: no parameters */
void watchdog_service();   /* declaration without a parameter-type list */
```

在 C17 中，空的 `()` 不是「明確不接受參數」的 prototype，而是參數資訊未指定的舊式宣告。這會削弱型別檢查，呼叫時還會套用 Default argument promotions。新程式應使用 `(void)` 表達沒有參數。

C99 起不再允許靠「尚未宣告的函式」建立 implicit declaration。缺少可見 declaration 是必須診斷的問題，不能依賴舊 Compiler 猜測回傳型別或參數。

## 3.3 Function type

Function type 由回傳型別與參數型別等資訊構成。例如：

```c
typedef bool sample_filter_fn(uint16_t sample, void *context);

bool accept_sample(uint16_t sample, void *context);
sample_filter_fn *filter = accept_sample;
```

`sample_filter_fn` 是 Function type；`sample_filter_fn *` 才是 Pointer-to-function type。Function designator 在許多 expression 中會轉成指向該函式的 Pointer，概念上類似 Array designator 的調整，但兩者規則與用途不同。

透過不相容 Function Pointer type 呼叫函式是未定義行為（Undefined Behavior, UB）。不能因為某個 ABI 剛好把參數放在相同 Register，就認為 cast 後可安全呼叫。

標準 C 保證 Object Pointer 與 `void *` 之間的往返轉換，但沒有對 Function Pointer 提供同一份 `void *` 保證。某些作業系統 ABI 另有擴充，仍屬平台契約。Portable callback API 應保存精確的 Function Pointer type，不以 `void *` 當通用函式位址容器。

## 3.4 所有參數都是 Pass by Value

C 沒有語言層的 Pass by Reference。每次呼叫中的 parameter 都是具有 Automatic storage duration 的 Object；其抽象值由對應 argument 初始化，但實際位址、排列與 Register / Stack 配置並非 C17 保證。以下函式只修改自己的 parameter object：

```c
/* Conceptual example: illustrates value semantics. */
static void set_to_zero(uint32_t value)
{
    value = 0U;
}
```

Caller 的變數不會因此改變。若傳入 Pointer，複製的仍是 Pointer value：

```text
Caller                                Callee

value object: 42U                     parameter p
+------------+                        +------------+
|    42U     | <----------------------| copied     |
+------------+      points to         | address    |
                                      +------------+

Changing p        changes only Callee's pointer parameter.
Writing *p        accesses Caller's pointed-to object.
```

這就是 Output parameter 能運作的原因：不是把 Object 本身「傳參考」，而是把可抵達該 Object 的位址值傳給 Callee。

Struct parameter 也以值傳遞，但這是 member value 的複製，不是遞迴複製所有資源。若 Struct 內含 Pointer，Pointer value 會被複製，兩份 Struct 仍指向同一個 Pointee；因此這通常稱為 shallow copy。修改 Callee 自己的 Struct parameter 不影響 Caller 的 Struct Object，透過其中 Pointer 寫入則可能影響共享 Object。

## 3.5 Parameter object 與 argument expression

呼叫 `f(expression)` 時，argument expression 先依 C 的求值與轉換規則產生值，再用來初始化對應 parameter。Function argument 的求值順序在 C17 中通常未指定；不要寫：

```c
/* Wrong: two unsequenced modifications of the same object. */
consume(index++, index++);
```

這不是「Compiler 可能選左右任一順序」這麼簡單，而是對同一 Scalar object 發生未排序的多次修改，屬於 UB。先拆成具名步驟，讓 Sequencing 明確。

---

# 4. Language Perspective

## 4.1 Pointer 作為 Output parameter

Output parameter 適合下列情況：

- 回傳值要保留給 Status code。
- 一次需要輸出多個值。
- 輸出 Object 較大，直接回傳不符合介面或平台需求。
- Caller 必須提供既有儲存空間，例如固定容量 Buffer。

安全模式是先驗證，再以 temporary 計算，最後一次 Commit：

```c
/* Conceptual example: output is unchanged on failure. */
typedef enum {
    DIVIDE_OK = 0,
    DIVIDE_INVALID_ARGUMENT,
    DIVIDE_BY_ZERO
} divide_status_t;

divide_status_t divide_i32(
    int32_t numerator,
    int32_t denominator,
    int32_t *quotient)
{
    int32_t result;

    if (quotient == NULL) {
        return DIVIDE_INVALID_ARGUMENT;
    }

    if (denominator == 0) {
        return DIVIDE_BY_ZERO;
    }

    if ((numerator == INT32_MIN) && (denominator == -1)) {
        return DIVIDE_INVALID_ARGUMENT;
    }

    result = numerator / denominator;
    *quotient = result;
    return DIVIDE_OK;
}
```

這個契約可明確寫成：

- Defined-call precondition：`quotient == NULL` 是可處理的錯誤輸入；若非 `NULL`，它必須指向一個存活、可寫且正確對齊的 `int32_t` Object。
- Success postcondition：`*quotient` 等於商。
- Failure postcondition：`*quotient` 保持呼叫前的值。

只檢查 `NULL` 並不能證明 Pointer 有效；它只是阻擋一種明顯錯誤。C 本身沒有通用方法可在 runtime 證明任意 Pointer 的來源、範圍與生命週期，這些仍需由 API 設計與系統邊界保證。

## 4.2 Array parameter adjustment

在 Function parameter list 中，陣列型式會調整成 Pointer type：

```c
void clear_words(uint32_t words[16]);
void clear_words(uint32_t *words);
```

對 function type 而言，上述兩個宣告相容；`16` 不會讓 Callee 自動知道 Caller 傳入了 16 個 element。

```text
At caller:                           At callee:

uint32_t data[16]                    parameter words
+----+----+----+-----+               +----------------+
|  0 |  1 |  2 | 15  |               | pointer value  |
+----+----+----+-----+               +----------------+
^ object has 16 elements             array extent is not carried
```

因此：

```c
/* Conceptual example: sizeof(words) is pointer size here. */
void wrong_clear(uint32_t words[16])
{
    const size_t count = sizeof(words) / sizeof(words[0]);
}
```

`count` 計算的是 Pointer size 除以 element size，不是 16。實際 API 應帶入 element count：

```c
void clear_words(uint32_t *words, size_t word_count);
```

或者使用 Pointer pair、描述 Buffer 的 Struct，或固定大小的 Struct member。`size_t` 表示 element count 時，名稱與文件必須說清楚單位；傳給 `memcpy()` 時才是 byte count。

C99 起可在 parameter 中寫 `uint32_t words[static 16]`，它不是 runtime bounds check，而是 Caller 對至少 16 個 element 可存取的承諾。違反這項要求會讓程式失去語言保證；不應把 `static` 當成自動防護。

方括號內外的限定詞位置也不同：

```c
/* Conceptual declarations: all array parameters adjust to pointers. */
void read_words(const uint32_t words[16]);
void fill_words(uint32_t words[const 16]);
void transform_words(uint32_t words[static restrict 16]);
```

- 第一個宣告的 `const` 限定 element，調整後是 Pointer to `const uint32_t`。
- 第二個宣告中，方括號內的 `const` 限定調整後的 Pointer parameter 本身。
- 第三個宣告同時表達至少 16 個 element 的存取要求與 `restrict` aliasing promise；違反 `restrict` 所建立的存取關係可能造成 UB。

這些語法都不會把 runtime extent 包進 Pointer value，也不會自動驗證 Caller。Public API 若只靠這些註記仍不足以表達動態 Buffer Capacity。

多維陣列只會調整最外層。例如 `uint16_t image[][8]` 的 parameter type 是 Pointer to array of 8 `uint16_t`，不是 `uint16_t **`。更深入的 Array 與 Pointer 模型留到後續章節。

## 4.3 Return value 的能力與限制

C function 可以回傳 Arithmetic type、Pointer、Struct 或 Union，也可回傳 `void`；不能宣告為回傳 Array 或 Function。回傳 expression 會轉成宣告的 return type，因此 narrowing 與 signed / unsigned 風險仍然存在：

```c
/* Wrong design: silently narrows a size. */
uint8_t packet_size(const struct packet *packet)
{
    return packet->payload_size;
}
```

若 `payload_size` 大於 `UINT8_MAX`，轉換結果不再表示原長度。安全介面應選足以表示 domain 的型別，或在轉換前檢查範圍並回報失敗。

Struct-by-value 可把 Status 與小型結果包成單一回傳值：

```c
/* Conceptual example: small result object. */
struct measurement_result {
    bool valid;
    int32_t milli_units;
};

struct measurement_result measurement_invalid(void)
{
    const struct measurement_result result = {
        .valid = false,
        .milli_units = 0
    };
    return result;
}
```

是否以 Register 或隱藏 Pointer 實作 Struct return 屬於 ABI。應先依 API 清晰度與量測結果設計，不要僅憑臆測避開 Struct return。

## 4.4 Missing return

非 `void` 函式若有控制路徑到達 body 結尾，卻沒有提供值，是嚴重缺陷。當 Caller 使用該 Function call 的值時，C17 將其定義為 UB。即使某些特殊情境的標準措辭較窄，也不應建立依賴；Compiler 可能使用任意殘留值，或基於「合法路徑必定 return」進行最佳化。

在 Hosted C implementation 中，`main` 是例外：從 `main` 的結尾離開等價於回傳 0。Freestanding / bare-metal 系統的 entry point、是否呼叫 `main`，以及 `main` 返回後的行為由實作與 startup contract 決定，不能套用成通用 Firmware 保證。其他回傳非 `void` 的函式應讓每條可達路徑明確 `return`，並開啟 `-Wreturn-type` 類警告。

## 4.5 Function Pointer 與 Callback 初步

Callback 讓 Caller 提供一個行為：

```c
/* Conceptual example: callback with explicit context. */
typedef bool (*sample_sink_fn)(uint16_t sample, void *context);

size_t visit_samples(
    const uint16_t *samples,
    size_t sample_count,
    sample_sink_fn sink,
    void *context);
```

`context` 避免 Callback 必須使用 Global mutable state，也讓同一個 Callback implementation 可服務多個 instance。契約仍需說明：

- `sink` 可否為 `NULL`。
- Callback 可否保留 `context` 或 `samples`。
- Callback 是否可重入呼叫原模組。
- Callback 回傳 `false` 時，迭代停止點與輸出狀態。
- 呼叫發生在 Thread、ISR 還是 Driver completion context。

Function Pointer、Dispatch table 與 Callback lifetime 的深度模型留到 Volume 03；本章先建立「型別必須相容、Context 與生命週期必須明示」的邊界。

## 4.6 Variadic function 的風險

Variadic function 以 `...` 接受型別與數量不由 function type 完整描述的 argument，例如 `printf()`。在 C17 中：

- `float` 經 Default argument promotions 轉成 `double`。
- `char`、`short` 與部分小型整數先 promotion 成 `int` 或 `unsigned int`。
- Callee 必須從 Format、Count 或 Sentinel 等額外協定得知數量與型別。
- 用不符合實際 promoted type 的 `va_arg` 讀取，除少數標準允許的對應情況外，會造成 UB。
- `va_list` 不保證是可直接 Assignment 的普通 Pointer；轉交副本時使用 `va_copy`，每次 `va_start` / `va_copy` 都要配對 `va_end`。
- Ellipsis 沒有目標 Pointer type 可套用一般 parameter conversion。若 Sentinel protocol 需要 `void *`，不能假設整數形式的 `0` 或某個實作的 `NULL` 會自動變成 Pointer；應傳入協定要求的正確型別，例如 `(void *)0`。
- 錯誤或不可信 Format string 可能造成資訊洩漏、錯誤讀取，甚至寫入風險。

Embedded public API 通常更適合使用具名 Struct、Array + Count，或多個明確函式。若必須包裝 `printf` 類介面，應讓 Format 為受控字串、啟用 Format warning，並限制輸出長度。Variadic API 不是「比較彈性而沒有代價」。

---

# 5. Compiler Perspective

## 5.1 Prototype 讓 Compiler 能檢查與轉換

可見的完整 prototype 讓 Compiler 知道：

- Argument 應轉成哪些 parameter types。
- 回傳 expression 應如何解讀。
- Argument 數量是否正確。
- Function Pointer 是否相容。
- Format attribute 等工具擴充是否可進一步檢查。

若各 Translation Unit 各自手寫不一致 declaration，Compiler 通常只能檢查單一 Translation Unit 內所見資訊。Linker 可能只看 Symbol name，無法替你證明 C type 相容。共用 Header 並讓 Definition include 它，是防止介面漂移的核心做法。

## 5.2 Inlining 不等於 `inline` 保證

Inlining 是 Compiler 把 Callee 的運算整合到 Caller 的最佳化。Compiler 可以 inline 沒寫 `inline` 的函式，也可以不 inline 寫了 `inline` 的函式。C17 的 `inline` 還涉及 Definition 與 Linkage 規則，不能只當成「強制加速」關鍵字；其模組邊界細節留到 Translation Unit 相關章節。

Inlining 可能：

- 移除 call overhead。
- 讓常數傳播與 dead-code elimination 跨函式發生。
- 增加 code size，造成 instruction cache 或 Flash 壓力。
- 讓 Debugger 中的 Stack Frame 與 source stepping 更難對應。

是否值得必須以目標 Build 的 code size、latency 與可除錯性量測。

## 5.3 Tail call 是最佳化機會，不是 C 保證

若函式最後只回傳另一個呼叫的結果：

```c
/* Conceptual example: tail position does not guarantee tail-call optimization. */
int32_t dispatch(const struct request *request)
{
    return handle_request(request);
}
```

Compiler 可能把 call + return 轉成直接跳轉，減少 Stack 使用；也可能因 ABI、Debug、instrumentation、最佳化選項或其他限制而保留一般呼叫。C17 不保證 Tail-call optimization，不能用它來證明遞迴 Stack 有上限。

## 5.4 Pure / Impure 是推理概念

Pure function 概念上只由輸入決定輸出，且沒有可觀察副作用：

```c
static uint16_t saturating_add_u16(uint16_t left, uint16_t right);
```

Impure function 可能讀寫：

- Global mutable object。
- MMIO 或 `volatile` object。
- Clock、Random source 或外部輸入。
- File、Socket、Log 或 Device。

Pure function 通常較容易 Unit test、快取結果與重新排序。Impure 並非錯誤；Driver 本來就必須與硬體互動。設計重點是把純計算與副作用邊界分開，例如「解析 Buffer」與「讀取 UART」分成兩層。

C17 沒有通用的 `pure` 關鍵字。Compiler attribute 是實作擴充；如果錯誤標記會讓 Compiler 合法地刪除或重排你原本依賴的操作，尤其不可把會讀 MMIO 的函式宣告成 Pure。

---

# 6. CPU / Memory Perspective

Function parameter 最後可能位於 Register、Stack，或被最佳化消除；Return value 也可能位於 Register、Memory，或直接被 Caller 的後續運算吸收。這些由 ISA、ABI、Compiler 與最佳化設定共同決定，不是 C17 規定。

CPU 的 call / return、Stack Frame 與控制流程已在 [Volume 01 Chapter 02](../../Volume01-Computer-Fundamentals/Part02-How-Program-Is-Executed/Chapter02-CPU-How-It-Executes-Code.md) 說明；Argument Register、Return Register、Caller-saved 與 Callee-saved 已在 [Volume 01 Chapter 04](../../Volume01-Computer-Fundamentals/Part04-Undefined-Behavior/Chapter04-Register-How-CPU-Holds-and-Uses-Data.md) 說明。本章只補充兩個與 C 契約直接相關的結論：

1. **ABI 不能修補型別錯誤**：兩個不相容 function types 剛好產生相似 machine sequence，仍不代表 C 呼叫合法。
2. **Source-level copy 不等於一定執行 Memory copy**：Pass by Value 描述抽象語意；Compiler 可以在保持可觀察行為的前提下，用 Register、共享位址、Return slot 或完全消除 copy。

## 6.1 Recursion 與 Stack

C 允許函式直接或間接遞迴：

```text
parse_node(depth 0)
    |
    +-- parse_node(depth 1)
            |
            +-- parse_node(depth 2)

Common implementation:
each unfinished call may retain return state, parameters,
local objects, saved registers, and temporary values.
```

常見實作會讓每一層尚未返回的呼叫占用額外 Stack，但每層確切大小不是 C 保證，也不能只靠 source 中 local variable 數量推算。Interrupt 可在最深遞迴點再疊加 Context，Library call、Instrumentation 與最佳化選項也會改變需求。

Embedded system 對遞迴的主要問題是上界：

- 深度是否可由輸入控制？
- 最壞深度是否可證明？
- Stack 是否有 Guard、Watermark 或靜態分析？
- Stack overflow 會被硬體隔離，還是靜默覆寫其他 Object？
- Error path 是否也可能遞迴？

對不可信樹狀資料做遞迴解析時，攻擊者可刻意提供極深結構。若無法建立嚴格深度上限，應改用 Caller 提供且有容量上限的顯式 Work stack。即使函式寫成 tail-recursive，也不能依賴 Tail-call optimization。

---

# 7. Embedded Engineering Perspective

## 7.1 將 Status 與輸出分離

把有效資料與 Error code 混在同一數值 domain，會迫使 Caller 猜測：

```c
/* Ambiguous: is -1 an error or a valid sensor value? */
int32_t sensor_read(void);
```

若感測器本來可量到負值，`-1` 不能同時安全代表 I/O error。常見替代：

1. 回傳 Status，以 Output parameter 寫入資料。
2. 回傳含 `status` 與 `value` 的小型 Struct。
3. 若輸出是數量，回傳 Status 並以另一個 `size_t *` 回報實際 count。

Status domain 應有限且穩定。不要在 Module boundary 直接外洩每個底層硬體 bit；可保留診斷資訊，但 public API 應提供 Caller 能採取行動的分類，例如 Invalid argument、Busy、Timeout、I/O error 與 Integrity error。

## 7.2 Error path 也是契約

以下資訊必須可回答：

- Timeout 前是否可能完成部分傳輸？
- 失敗時 Output parameter 是否不變、清零，或包含 partial result？
- API 是否重試？重試會不會重複不可逆的硬體操作？
- Error 是否已清除硬體 Flag？
- Caller 是否必須呼叫 Recovery / Release？
- 同一 Handle 失敗後能否再次使用？

「回傳非零表示失敗」仍不夠。Postcondition 應描述失敗後可觀察狀態。能採 Transactional pattern 時，先在 local temporary 完成驗證與運算，成功後再一次更新 Caller-visible state。

## 7.3 Reentrancy、Thread safety、ISR-callable 不相同

| 性質 | 核心問題 | 常見破壞原因 |
|---|---|---|
| Reentrant | 前一次呼叫未完成時再次進入是否仍正確？ | Static local scratch、Global mutable state、非可重入 dependency |
| Thread-safe | 多個 Thread 同時呼叫是否正確？ | Data race、Lock 規則不完整、共享 Handle 無同步 |
| ISR-callable | 從 ISR 呼叫是否符合正確性與 latency 要求？ | Blocking、不可界定迴圈、配置、會 deadlock 的 Lock、非 ISR-safe dependency |

可重入函式不一定 Thread-safe。例如它可能操作由 Caller 傳入的不同 Object 時可重入，但兩個 Thread 傳入同一 Object 仍會 race。Thread-safe 函式也不一定 ISR-callable；Mutex 可保護 Thread，ISR 卻可能不能等待該 Mutex。

使用 Static local Object 保存工作區會破壞常見的可重入需求：

```c
/* Wrong for overlapping calls: shared scratch state. */
static uint8_t *encode_frame(const struct frame *frame)
{
    static uint8_t scratch[64];
    encode_into(scratch, sizeof(scratch), frame);
    return scratch;
}
```

較清楚的介面由 Caller 提供 Buffer 與 Capacity，Callee 回報實際使用量。每個 Caller 有獨立 Storage，也能在 Contract 中明示 aliasing 與 lifetime。

## 7.4 ISR-callable API 的契約欄位

若 API 宣稱可由 ISR 呼叫，至少應審查：

- Worst-case execution time 是否有上界。
- 是否可能等待 Interrupt 才能完成；若正在 ISR 內等待同一事件，會 deadlock。
- 是否呼叫 allocator、一般 log、阻塞 I/O 或不明 Library。
- 共享 Object 使用的操作是否在該平台具備所需 Atomicity 與 Ordering。
- Thread 與 ISR 的 Critical section protocol 是否一致。
- Callback 是否會在 ISR context 執行，Caller 是否知道。
- Stack 使用是否符合 ISR Stack budget。

`volatile` 只能提供特定語言層可觀察存取語意，不能讓 Read-Modify-Write atomic，也不能建立 Inter-thread happens-before。真正的同步方法是平台特定設計，會在 Embedded Programming Volume 深入。

## 7.5 Handle 與 Instance-based API

與其讓所有函式操作隱藏的 Global device，可讓 Caller 傳入 Instance handle：

```c
/* Conceptual example: instance-based interface. */
struct uart;

enum uart_status uart_write(
    struct uart *instance,
    const uint8_t *data,
    size_t data_size,
    size_t *bytes_accepted);
```

這種設計可：

- 同時支援多個 UART instance。
- 在測試中替換 fake instance。
- 將 Lock、Queue 與硬體 base address 歸屬到明確 Object。
- 讓 concurrency policy 以每個 instance 描述。

Opaque handle 不是自動安全。仍要定義誰建立、誰銷毀、能否複製 Handle、銷毀時是否可能仍有 Callback，以及跨 Context 的同步責任。

---

# 8. Safety / Security Perspective

## 8.1 Precondition 與 Postcondition 必須可操作

模糊說法：

> Caller 應傳入有效 Buffer。

可操作的契約：

- `input` 可為 `NULL` 當且僅當 `input_size == 0U`。
- 若 `input_size > 0U`，`input` 指向至少 `input_size` 個可讀 byte。
- `output` 指向至少 `output_capacity` 個可寫 byte。
- `input` 與 `output` 不得重疊；若允許重疊，必須說明規則。
- Success 時 `*output_size <= output_capacity`。
- Failure 時 `*output_size` 設為 0，且 `output` 內容不保證保持不變。

Precondition 可以由 Caller 保證，也可以由 Callee runtime 驗證。Security boundary 上不可信輸入不能只靠文件；能驗證的條件應在任何 Pointer arithmetic、copy、allocation 或 MMIO 動作前驗證。

`assert()` 適合捕捉開發期間的程式內部不變量，但定義 `NDEBUG` 後可能不執行，不能取代 Security boundary validation。`_Static_assert` 只能檢查 Translation-time constant expression，同樣不能驗證 runtime Pointer、Length 或裝置狀態。

## 8.2 邊界驗證的順序

一個安全解析 API 可採：

```text
1. Validate required pointers and object state
2. Validate enum / command domain
3. Validate lengths and capacities
4. Check addition and multiplication overflow
5. Check ranges before pointer arithmetic
6. Parse into local temporary state
7. Commit output
```

例如先算 `end = offset + field_size` 再檢查 `end <= input_size` 可能已經 unsigned wrap。更安全的形式是：

```c
if (offset > input_size) {
    return PARSE_RANGE_ERROR;
}

if (field_size > (input_size - offset)) {
    return PARSE_TRUNCATED;
}
```

先證明減法不 underflow，再比較剩餘容量。本模式延續 Chapter 02 的整數防護，但本章強調它是 API boundary 的前置條件。

## 8.3 Ownership contract

對每個 Pointer parameter 應能回答：

- **Borrowed input**：Callee 只在呼叫期間讀取，不保留 Pointer。
- **Borrowed output**：Callee 只在呼叫期間寫入 Caller-owned Object。
- **Retained reference**：Callee 在返回後仍保存 Pointer；Caller 必須讓 Object 存活到明確的 unregister / completion。
- **Ownership transfer**：成功後由 Callee 負責釋放；失敗時誰負責也要說明。
- **Shared ownership**：需要額外的 reference count 或生命週期協定，C type 本身不會自動完成。

`const uint8_t *` 只代表不能透過該 Pointer 修改 byte，不代表 Callee 不會保留 Pointer，也不代表其他 Alias 不會修改 Object。`const` 不是 Ownership annotation。

Callback registration 特別容易形成 Use-after-lifetime：

```c
/* Wrong if registration retains context beyond this function. */
void start_request(void)
{
    struct request_context context = {0};
    register_completion(on_complete, &context);
}
```

若 Callback 在 `start_request` 返回後才執行，`context` 的 lifetime 已結束。修正方式取決於系統：使用生命週期足夠長的 Object、由模組擁有的 Request slot，或具有明確成功 / 取消 / 完成協定的配置資源。

## 8.4 資料與控制邊界

Function Pointer、Callback ID、Command enum 與 Length 都可能由不可信來源間接影響。Security design 應避免：

- 未驗證 index 就查 Dispatch table。
- 把 wire-format 數值直接 cast 成 Function Pointer 或 Handle。
- 外部長度先轉成較窄型別才檢查。
- Callback 執行期間釋放其 Context。
- 驗證後、使用前由另一個 Context 改變共享 Buffer，形成 Time-of-check to time-of-use 問題。

若輸入可被 DMA、另一核心或不可信共享記憶體同步修改，單次 range check 可能不足。可以把必要資料複製到受控 Storage 後再驗證，或用平台提供的 ownership handoff / synchronization protocol。這屬於 Platform-specific behavior，`volatile` 不能建立安全快照。

---

# 9. Code Examples

以下完整範例放在 `code/Volume02/Chapter04/`。它們沒有平台依賴，方便品質腳本以 C17 警告旗標檢查。

## 9.1 Pass by Value 與 Output parameter

[`output_parameter.c`](../../../code/Volume02/Chapter04/output_parameter.c) 示範：

- Scalar parameter 的修改不影響 Caller。
- Pointer parameter 本身仍是 copied value。
- 成功前先算 temporary，失敗時輸出不變。
- 對可能溢位的 `uint32_t` 加法先做 range check。

核心 API：

```c
/* Conceptual excerpt; complete program is linked above. */
enum add_status add_u32_checked(
    uint32_t left,
    uint32_t right,
    uint32_t *result);
```

## 9.2 Array + Count

[`array_count.c`](../../../code/Volume02/Chapter04/array_count.c) 示範 Callee 不從 Array parameter 推測長度，而由 Caller 明確傳入 `element_count`。API 先驗證 Pointer / Count 組合，再逐項累加並檢查溢位。

契約允許 `values == NULL` 當且僅當 `element_count == 0U`，因此空集合是明確且可測試的輸入，不需要虛構一個 dummy element。

## 9.3 Status 與資料分離

[`status_output.c`](../../../code/Volume02/Chapter04/status_output.c) 解析固定格式的小型訊息。它先檢查 Marker、長度與輸出 Pointer，成功時才 Commit 結果。Caller 不需把某個合法 `uint16_t` 值保留作 Error sentinel。

## 9.4 Callback + Context

[`callback_context.c`](../../../code/Volume02/Chapter04/callback_context.c) 以具型別的 Callback 與 `void *context` 實作可提前停止的走訪。Callback 不依賴 Global mutable state，兩組獨立 Context 可重用同一個行為。

## 9.5 Reentrant Caller-provided Storage

[`reentrant_encode.c`](../../../code/Volume02/Chapter04/reentrant_encode.c) 讓 Caller 提供 Output buffer、Capacity 與 Output size。函式沒有 Static scratch buffer；先驗證 Capacity，再一次寫入固定格式，適合作為 Reentrant API 的最小模型。

這些範例只證明語言層的介面模式；它們沒有宣稱 Thread safety 或 ISR safety。若兩個 Context 同時傳入重疊 Object，或系統對一般 Memory access 有額外 Ordering 要求，仍需平台協定。

---

# 10. Common Mistakes

## 10.1 把 `f()` 當成無參數 Prototype

在 C17 應寫 `f(void)`。空 `()` 省略了 parameter type information，讓錯誤更晚被發現。

## 10.2 Header 與 Definition 各寫一份宣告

兩份會漂移。Header 應是介面唯一來源，Definition 的 `.c` 也 include 它。

## 10.3 說「Pointer 是 Pass by Reference」

Pointer value 仍以值傳遞。Callee 改變 parameter `p` 不會改變 Caller 的 Pointer object；寫 `*p` 才是透過 copied address 修改 pointee。

## 10.4 在 Array parameter 上用 `sizeof` 求 element count

Parameter 已調整為 Pointer，Extent 不會隨呼叫傳入。明確傳 `size_t count`。

## 10.5 回傳指向 Automatic local Object 的 Pointer

函式返回後 Object lifetime 結束。之後透過該 Pointer 存取不再存在的 Object 是 UB。改由 Caller 提供 Storage、回傳 Object value，或使用生命週期明確的資源。

## 10.6 讓 Error sentinel 與合法值重疊

如果 `-1` 可能是合法讀值，就不能也表示失敗。使用 Status + Output，或 Result struct。

## 10.7 失敗前先寫一半 Output

Caller 很難判斷哪些欄位有效。能 Transactional commit 時先用 temporary；若硬體操作無法 rollback，文件必須描述 partial progress。

## 10.8 Function Pointer cast 後直接呼叫

Cast 只改變 expression type，不會改造 Callee，也不會保證 Calling Convention 相容。透過不相容型別呼叫是 UB。

## 10.9 把 `const` 當成 Ownership 或 Thread-safety

`const` 限制透過特定 lvalue 的修改；不承諾 Pointer 不被保留，不阻止 Alias 修改，也不提供同步。

## 10.10 使用 Static scratch 卻宣稱 Reentrant

重疊呼叫會共享同一 Object。改由 Caller 提供 Storage，或以每個 instance 的 Context 管理並明確同步。

## 10.11 在 ISR 呼叫一般 Thread-safe API

Thread-safe 可能依賴 Mutex 或 blocking wait；ISR 無法因此自動安全。ISR-callable 必須是另一項明確契約。

## 10.12 假設 Recursion 會被 Tail-call optimization 消除

C17 沒有此保證。Stack budget 必須以最壞深度與實際 Toolchain 證據評估。

---

# 11. Undefined / Implementation-defined Behavior

本節把常見問題依 C17 與平台層次分類。

| 類別 | 本章相關案例 | 工程處置 |
|---|---|---|
| Standard-defined | Argument 以值傳入；Array parameter 調整為 Pointer；Hosted `main` 到達結尾等價於成功回傳 | 依規則設計，不用 ABI 猜測語意 |
| Unspecified | 多個 Function arguments 的求值先後通常未指定 | 不讓 correctness 依賴左右順序 |
| Implementation-defined | 某些不可表示的整數轉換結果；型別寬度與 plain `char` signedness | 避免跨 API 隱含 narrowing，查 Toolchain 文件 |
| Undefined Behavior | 不相容 Function Pointer 呼叫；解參考失效或越界 Pointer；除零；某些 missing return；未排序修改同一 Scalar object；錯誤 `va_arg` type | 在邊界阻擋，開 Warning 與 Static analysis |
| Common implementation | Argument / Return value 優先放 Register；Recursion 每層使用 Stack；Struct return 使用 Register 或隱藏 Pointer | 可量測與除錯，但不可寫成語言保證 |
| Platform-specific | ISR 能呼叫哪些 API；Stack 大小；Atomic access width；Memory ordering；ABI | 由 BSP / RTOS / ABI 契約與測試定義 |

## 11.1 不相容宣告不是 Linker 能可靠攔下的錯

假設一個 Translation Unit 宣告 `uint32_t read_value(void)`，另一個卻定義 `uint64_t read_value(void)`。即使 Symbol name 能連結，程式仍違反 C 的 compatible type 要求；不同 ABI 下 Caller 可能只取部分結果或誤解回傳位置。使用共用 Header 與 Link-time type diagnostics，不能把「Link 成功」當成介面正確。

## 11.2 Pointer 的四種不同失敗

`p != NULL` 只排除 Null pointer。以下仍可能 UB：

- `p` 指向 lifetime 已結束的 Object。
- `p` 的對齊不符合所指型別。
- Object 範圍不足以完成預定存取。
- 寫入實際不可修改的 Object，或違反型別 / aliasing 規則。

API review 不能把所有 Pointer 問題縮成一個 Null check。

## 11.3 Variadic mismatch

如果 Caller 傳入 promoted `double`，Callee 卻用 `va_arg(args, int)` 取值，型別協定已破壞。這不是安全的 bit reinterpretation。Format warning 只能涵蓋工具能理解的介面，無法替自訂未標註協定提供完整保護。

---

# 12. Best Practices

- Public function 在 Header 提供完整 Prototype；Definition include 同一 Header。
- 無參數函式使用 `(void)`，不使用空的 `()`。
- 參數名稱表達角色與單位，例如 `capacity_bytes`、`sample_count`、`timeout_ticks`。
- Read-only borrowed input 使用 Pointer-to-`const`；不要把 `const` 誤寫成 Ownership 保證。
- Buffer 同時傳 Pointer 與 Capacity；Output count 使用獨立 `size_t *` 或 Result struct。
- 定義 `NULL` 與零長度的組合是否合法，不讓各 Caller 自行猜測。
- Status 與合法資料分離；Status domain 對 Caller 應具可行動性。
- 失敗時 Output 優先保持不變，或清楚記錄 partial-update postcondition。
- 在任何 Pointer arithmetic、copy 或配置前檢查 Range 與 Arithmetic overflow。
- Function Pointer 不以 Cast 掩蓋 type mismatch。
- Callback 帶明確 Context，並記錄 Context 的 Ownership、Lifetime 與呼叫 Context。
- Pure calculation 與 I/O、MMIO、Clock、Log 等副作用分層。
- 需要 Reentrancy 時避免 Static scratch 與隱藏 Global mutable state。
- Thread-safe、ISR-callable、blocking 與 worst-case latency 分別記錄，不以單一「safe」概括。
- 對 Recursion 建立可證明的 Depth limit 與 Stack budget；無法證明時改用有容量上限的迭代結構。
- Variadic API 僅在協定與工具檢查足夠時使用；不可信資料不能成為 Format string。
- 開啟嚴格 Warning，並將 `-Wmissing-prototypes`、`-Wstrict-prototypes`、`-Wformat`、`-Wreturn-type` 視 Toolchain 支援情況納入專案。

---

# 13. Interview Questions

## Q1：C 是 Pass by Value 還是 Pass by Reference？傳 Pointer 為何能改 Caller 的資料？

C 只有 Pass by Value。傳 Pointer 時，Callee 收到的是位址值的副本；修改 Pointer parameter 本身不影響 Caller，但透過 `*p` 會存取該位址所指的 Caller-owned Object。回答時要把「Pointer 被複製」與「Pointee 可被 Alias 存取」分開。

## Q2：`void f(int a[10])` 能否在 `f` 內用 `sizeof(a)` 得到 10 個 element？

不能。在 parameter list 中，`a` 調整成 `int *`；`sizeof(a)` 是 Pointer size。`10` 可提供文件或工具提示，但不會攜帶 runtime extent。API 應另傳 `size_t count`，或使用能保存 extent 的 Struct。

## Q3：為什麼 `int f()` 與 `int f(void)` 在 C17 不相同？

`f(void)` 是明確沒有參數的 Prototype；`f()` 是沒有 parameter-type list 的舊式宣告，無法提供相同的 argument type checking。不要把 C++ 對空括號的直覺直接套到 C17。

## Q4：Status + Output parameter 比回傳 `-1` 有何優點？

它把失敗 domain 與資料 domain 分開，合法負值不會與 Error sentinel 衝突；也能一次輸出多個值。成熟答案還要說明 Null / Lifetime precondition，以及失敗時 Output 是否保持不變。

## Q5：Reentrant、Thread-safe 與 ISR-callable 有何差異？

Reentrant 關心呼叫重疊；Thread-safe 關心多 Thread 對共享狀態的同步；ISR-callable 另要求不可使用不適合 ISR 的 blocking、Lock、配置與無界操作。三者可能重疊，但不能互相推出。

## Q6：把 Function Pointer cast 成另一個型別再呼叫，若實測正常，是否安全？

不安全。C 要求透過相容 Function type 呼叫；ABI 偶然一致只是某次實作結果。最佳化、參數寬度、Variadic 規則或不同 Target 都可能讓問題暴露。

## Q7：Recursive function 能否依賴 Compiler 做 Tail-call optimization，從而不使用額外 Stack？

不能。Tail-call optimization 不是 C17 保證，還會受 ABI、Build option、Instrumentation 與程式形狀影響。Embedded 設計必須對最壞深度與實際 Stack usage 建立證據。

## Q8：如何審查一個接受不可信 Buffer 的 Parser API？

先確認 Pointer / Length 組合與 Object lifetime，再檢查 Command domain、Capacity、加乘法 overflow，以及 Offset 在 Pointer arithmetic 前是否位於範圍。解析到 local temporary，成功後才 Commit；若共享 Buffer 可被其他 Context 改變，還要處理同步或建立受控快照。

---

# 14. Exercises

## Easy

### E1

分析以下呼叫後 `value` 與 `pointer` 各自是否改變，並解釋「哪個值被複製」：

```c
void update(uint32_t value, uint32_t *pointer)
{
    value = 9U;
    *pointer = 7U;
    pointer = NULL;
}
```

### E2

把 `size_t checksum(const uint8_t data[64]);` 改成能正確處理任意長度、空輸入規則明確，且不讓 Callee 猜測 Array extent 的 Prototype 與契約。

## Medium

### M1

重構以下介面，使合法溫度 `-1` 不會與錯誤混淆，並寫出成功與失敗的 Postcondition：

```c
int32_t read_temperature(void);
```

### M2

某 Callback registration 會保留 `context` 到 DMA 完成。設計 Register、Cancel 與 Completion 的 Ownership / Lifetime 規則，並說明 Caller 何時可以釋放 Context。

## Hard

### H1

審查以下 API：

```c
bool decode(
    const uint8_t *input,
    int input_length,
    uint8_t *output,
    int output_length);
```

找出 signed length、單位、Capacity、Overlap、Partial update、Null 與錯誤資訊的問題，提出新的 type signature 與完整 Precondition / Postcondition。

### H2

為一個同時由 Main loop 與 Timer ISR 使用的 Ring-buffer API 建立 Context matrix。逐一標示每個 operation 是否 Blocking、是否 Reentrant、需要何種平台同步，以及 Worst-case execution time 如何界定。不要用 `volatile` 當成完整同步答案。

## Interview Challenge

### I1

某 Recursive TLV Parser 在一般測試正常，但攻擊者輸入會造成 HardFault。請從 Input-controlled depth、Stack Frame、Interrupt nesting、Tail-call 不保證與 Boundary validation 五個角度提出診斷與修正方案。

---

# 15. Review Checklist

- [ ] 我能分辨 Function declaration、Prototype、Definition 與 Function type。
- [ ] 我知道 C17 的 `f()` 不等於明確的無參數 Prototype。
- [ ] 我能用 Pass by Value 解釋 Scalar、Pointer 與 Pointee 的差異。
- [ ] 我知道 Array parameter 會調整為 Pointer，Extent 不會自動傳入。
- [ ] 我不會在 Array parameter 上用 `sizeof` 推測 Caller 的 element count。
- [ ] 我能設計 Status + Output 與 Result struct，並解釋取捨。
- [ ] 我會為 Success 與 Failure 分別寫 Postcondition。
- [ ] 我能指出 Pointer 的 Null、Range、Alignment、Lifetime 與 Access permission 是不同問題。
- [ ] 我能表達 Borrow、Retain、Transfer 與 Callback Context lifetime。
- [ ] 我知道不相容 Function Pointer 呼叫是 UB。
- [ ] 我理解 Variadic function 的 Default promotions 與 Format risk。
- [ ] 我能分辨 Pure / Impure，而不把 Hardware I/O 錯標為 Pure。
- [ ] 我能分辨 Reentrant、Thread-safe 與 ISR-callable。
- [ ] 我不依賴 Tail-call optimization 證明 Stack safety。
- [ ] 我能在 Pointer arithmetic 前完成 Length 與 Overflow validation。
- [ ] 我能說明 ABI 是平台契約，而不是 C Pass-by-value 規則本身。

---

# 16. Summary

本章最重要的 Mental Model 是：

> **Function boundary 同時傳遞值與責任；Type signature 描述可機器檢查的部分，Precondition、Postcondition、Ownership 與 Execution context 補上語意契約。**

從 Language semantics 看：

```text
Argument expression
      |
      v
Parameter initialized by value
      |
      +-- scalar value: Callee changes its own copy
      |
      +-- pointer value: Callee receives copied address
                         and may access the pointee
```

從安全 API 設計看：

```text
Validate
  -> compute without exposing partial state
  -> commit output
  -> return an unambiguous status
```

需要保留的結論：

- Prototype 是跨模組型別檢查的基礎；Header 與 Definition 不應漂移。
- Array parameter 不攜帶長度；Pointer + Count / Capacity 必須成對設計。
- Status、資料與 partial progress 要有不同且清楚的表示。
- `const`、`volatile` 與 Pointer type 都不能取代 Ownership / Lifetime 文件。
- Reentrancy、Thread safety、ISR-callable 與 Real-time bound 是不同維度。
- Function Pointer、Variadic、Recursion 與 Missing return 都有明確的 C17 風險。
- Compiler 可以 Inline 或進行 Tail-call optimization，但 Source correctness 不能依賴最佳化發生。
- Security boundary 必須在 Arithmetic、Pointer movement、Copy 與 Side effect 前驗證。

下一章將把本章建立的「Pointer + Extent」契約帶入 Array 與 Multidimensional Array，深入理解 Array object、Index、Layout 與 Function parameter adjustment 的關係。

---

# Further Reading

- ISO/IEC 9899:2018：Function declarator、Function call、Return statement 與 `<stdarg.h>`。
- CERT C：Function declaration、Pointer validation、Integer overflow 與 Variadic interface 相關規則。
- MISRA C：Interface type consistency、Essential type model、Recursion 與 Side effect 指引。
- 目標平台 ABI：Argument / Return convention 與 Stack alignment。
- 目標 RTOS / BSP 文件：ISR-callable API、Blocking policy 與同步原語。
- [Volume 01 Chapter 02：Function call 的 CPU 模型](../../Volume01-Computer-Fundamentals/Part02-How-Program-Is-Executed/Chapter02-CPU-How-It-Executes-Code.md)。
- [Volume 01 Chapter 04：Calling Convention 與 Register 保存](../../Volume01-Computer-Fundamentals/Part04-Undefined-Behavior/Chapter04-Register-How-CPU-Holds-and-Uses-Data.md)。
