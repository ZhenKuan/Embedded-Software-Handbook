---
title: "Chapter 10 — static、extern、inline、Linkage 與模組邊界"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 02 — Translation and Compile-time Model"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 10 — static、extern、inline、Linkage 與模組邊界

> 同一個 `static` 在不同 Scope 解決不同問題；`extern` 描述名稱如何連到別處；`inline` 改變 Definition 模型，卻不命令 Compiler 一定展開呼叫。

---

## Learning Objectives

完成本章後，你應該能夠：

- 分辨 Scope、Storage duration 與 Linkage，避免把三者混為一談。
- 解釋 File-scope `static` 的 Internal linkage。
- 解釋 Block-scope `static` 的 Static storage duration。
- 使用 `extern` Declaration 與單一 External definition。
- 判斷 Identifier 具有 External、Internal 或 No linkage。
- 說明 Function name 預設具有 External linkage。
- 建立 Header 宣告、Source 定義、Private state 的模組邊界。
- 解釋 `inline` 只是語言 Definition / call 語意，不是強制最佳化。
- 安全使用 Header 中的 `static inline`。
- 避免 C17 External inline 的 Definition 缺失與多重定義陷阱。
- 評估 Static local state 對 Reentrancy、Thread safety、ISR 與測試的影響。
- 從 Compiler、Linker、Flash / RAM、Security 與架構層審核可見性。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Storage duration、Scope 與 Object](../Part01-Language-Foundations/Chapter01-Variables-Objects-Types-and-Values.md)。
- [Volume 02 Chapter 04：Function 與 API contract](../Part01-Language-Foundations/Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 07：Opaque data model](../Part01-Language-Foundations/Chapter07-Structures-Unions-Enums-Typedef-and-Data-Modeling.md)。
- [Volume 02 Chapter 08：Qualifier 與 shared state](../Part01-Language-Foundations/Chapter08-Const-Volatile-Restrict-and-Atomic.md)。
- [Volume 02 Chapter 09：Declaration、Definition、Header 與 Translation unit](Chapter09-Declarations-Definitions-Headers-and-Translation-Units.md)。

本章以 C17 為準。Preprocessor Macro 在 Chapter 11，完整 Undefined / Unspecified / Implementation-defined 分類在 Chapter 12。

---

# 1. Motivation / Why This Matters

大型 Firmware 的風險往往不是 Function 不會運作，而是太多程式能呼叫或修改它。所有 Driver state 都具有 External linkage，任何 Translation unit 都可能繞過驗證；Helper 全放 Public Header，私有設計會變成長期 ABI。

另一方面，盲目加 `static` 也會產生問題：Block-scope Static object 讓 Function 保留隱藏狀態，破壞 Reentrancy；Header 中的 File-scope Static object讓每個 Translation unit各有一份 Copy；對 C `inline` 規則理解錯誤，可能只有特定 Optimization level 出現 Undefined reference。

核心問題是：

> 這個 Name 在哪裡可見、跨 Scope / Translation unit是否仍指向同一 Entity、Entity存在多久，以及誰被授權使用它？

---

# 2. Mental Model

三個獨立軸線：

```text
Scope            -> declaration 在 source 的哪一區域可見？
Linkage          -> 不同 scope / translation unit 的同名 declaration 是否指同一 entity？
Storage duration -> object storage 從何時存在到何時？
```

常見組合：

| 宣告位置 | 例子 | Linkage | Storage duration |
|---|---|---|---|
| File scope object | `uint32_t x;` | 通常 External | Static |
| File scope static object | `static uint32_t x;` | Internal | Static |
| Block automatic object | `uint32_t x;` | No linkage | Automatic |
| Block static object | `static uint32_t x;` | No linkage | Static |
| File scope function | `void f(void);` | 通常 External | Function 不以 Object storage duration 描述 |
| File scope static function | `static void f(void);` | Internal | 同上 |

因此「Static variable」不夠精確：必須說 File-scope Static 還是 Block-scope Static。

---

# 3. Fundamental Concepts

## 3.1 Scope 不等於 Linkage

Scope 決定某 Declaration 的 Name 可從 Source 何處直接使用。Linkage 則讓不同 Declaration 指向同一 Entity。Block scope 的 `extern` Declaration可把一個 External entity 的 Name引入 Block；它 Scope有限，Entity卻不因此變成 Local object。

沒有 Linkage 的兩個同名 Automatic variable即使位於不同Block，也不是同一 Object。Internal linkage 的 Name只在同一 Translation unit內連接；External linkage可跨 Translation unit連接。

## 3.2 File-scope `static`

```c
static uint32_t retry_count;

static void reset_retry_count(void)
{
    retry_count = 0U;
}
```

兩個 Name具有 Internal linkage。其他 Translation unit 即使宣告同名 Entity，也不會藉由 C Linkage規則指向這一份。這適合 Module private state / Helper，並縮小可修改面。

Internal linkage不是 Runtime access control或 Memory protection。錯誤 Pointer、Debugger、DMA或Memory corruption仍可能接觸Storage；它是Language / Link boundary。

## 3.3 Block-scope `static`

```c
uint32_t next_id(void)
{
    static uint32_t current;
    return ++current;
}
```

`current`只有Block scope、No linkage，但具有Static storage duration；程式啟動時依規則初始化一次，Function return後仍存在。C17不提供C++那套一般Dynamic local-static initialization模型；這個Zero-initialized Scalar從Program start已存在。

隱藏狀態使Call順序影響結果，且未同步Concurrent call可能Data race。它也可能讓Unit test互相污染。若狀態屬於Instance，通常放入Caller-owned Context更清楚。

## 3.4 `extern`

```c
/* header */
extern uint32_t system_status;

/* exactly one source definition */
uint32_t system_status = 0U;
```

`extern`常用來宣告在別處定義、具有External linkage的Entity。帶Initializer的File-scope Object declaration通常是Definition，即使寫了`extern`：

```c
extern uint32_t system_status = 0U; /* definition, usually poor style */
```

不要把`extern`解釋為「一定不是Definition」。判斷要看Entity、Scope、Initializer與先前可見Declaration。

## 3.5 Function linkage

File scope Function declaration預設具有External linkage；Function不能以Block-scope Definition建立。加`static`可讓Definition只在目前Translation unit連接。

Public Function在Header宣告、單一Source定義。Private Helper在Source以`static`定義，讓Compiler和審查工具知道沒有跨Unit Caller。

---

# 4. Language Perspective

## 4.1 Linkage分類

C17 Identifier可有External linkage、Internal linkage或No linkage。同一Translation unit內對同一Identifier宣告Internal與External linkage若組合不合規，可能造成Undefined behavior或Constraint問題；不要用Declaration順序做技巧。

Typedef name、Enumerator、Parameter與一般Block variable沒有Linkage。Structure / Union / Enum Tag的連接規則與其Scope相關，不能只由拼字相同推論不同Unit型別相容；共同Header仍是契約來源。

## 4.2 Header 中的 `static` Object

```c
/* Wrong for one shared program-wide object. */
static uint32_t error_count;
```

每個Include此Header的Translation unit會得到各自Internal-linkage Object。這有時是刻意的Per-unit state，但通常是誤以為建立單一Global。它也增加RAM、讓Address不同、測試與統計分裂。

若要共享一份，Header使用`extern` Declaration並由單一Source定義；若要Compile-time constant，選擇Enum、Macro或符合型別 / Linkage需求的模式。

## 4.3 `inline` 不等於必定展開

Inline function specifier表示Implementation應優先考慮讓Call快速，但Compiler仍可產生普通Call，也可在沒有`inline`時Inline。Observable behavior必須相同；是否展開由Optimization、Debug、Address-taken、Code-size與Target cost model決定。

所以`inline`不保證：

- 沒有Stack frame。
- 沒有可連結Function body。
- 固定Cycle或Code size更小。
- Debugger一定能逐步進入或跳過。

## 4.4 Header 的 `static inline`

```c
static inline uint32_t minimum_u32(uint32_t a, uint32_t b)
{
    return (a < b) ? a : b;
}
```

這是Header中常用且穩健的模式：每個Translation unit得到自己的Internal-linkage Function definition，沒有External definition需求。Compiler可展開或保留Local Function。

代價是每Unit可能產生一份Out-of-line code、Function address identity依Unit不同，且Implementation改動會觸發所有Consumer重編。`static inline` body只能依賴每個Consumer都看得到且語意一致的Declaration。

## 4.5 External inline 的 C17 規則

非`static` Inline涉及Inline definition與External definition。只寫在Header的`inline` Definition不一定提供Linker所需External definition；若某Call未被Inline，Program仍可能需要恰好一份External definition。

不同Compiler dialect、歷史GNU inline semantics與旗標會讓網路範例看似矛盾。除非專案明確定義C17策略並測試所有Optimization level，公開小Helper優先使用`static inline`；需要穩定External symbol的Function則用Header Prototype加Source Definition。

## 4.6 `extern inline` 要集中政策

`extern inline`不是通用「強迫Inline」Keyword。它會影響哪個Declaration提供External definition，且必須和同Translation unit其他Declaration、Header展開方式一起判斷。專案若採用，應有單一Style、Compiler mode、Link test與文件；不要逐Function自由組合。

---

# 5. Compiler Perspective

Internal linkage讓Compiler知道Entity不會被其他Translation unit按Name參照；可進行Dead-code elimination、Constant propagation或更積極Inline。Address escaping、`volatile`、LTO與Extension仍會影響結果。

External linkage會產生Symbol或讓Compiler保留跨Unit可能性。Visibility attribute、Weak symbol、Section attribute與Symbol export是Implementation / Platform extension，不等同C Linkage。

`inline`最終是否展開由As-if rule與Cost model決定。LTO甚至能Inline普通External Function跨Unit；沒有LTO時Header `static inline`讓Body在Consumer編譯時可見。

Compiler可能移除未使用Internal Function / Object，但若Build要把Entity保留給Startup table、Linker script或外部工具，需使用平台認可的`used` / section / linker `KEEP`機制；`static`或`volatile`本身不一定足夠。

---

# 6. CPU / Memory Perspective

Linkage本身是Source / Object-file Name關係，CPU執行時只看到Address與Instruction。Internal Function仍可能有Machine code和Address；Inline展開後可能沒有獨立Call site。

Static-duration Object通常由Toolchain放入Data / BSS或平台Section，但C17不指定RAM、Flash或精確Startup copy / zero sequence。Block-scope Static也不是一般Stack object；實際Placement查Map file。

減少External symbol能改善封裝，卻不自動減少Memory。Header Static object可能讓每Unit複製RAM；Header Static inline可能增加或減少Flash，必須看Map、Disassembly與Target measurement。

---

# 7. Embedded Engineering Perspective

## 7.1 Module pattern

```text
module.h
  public types + public prototypes

module.c
  include module.h first
  static private state
  static helper functions
  external public definitions
```

Public API負責Validation與Synchronization，Private state不讓Caller直接繞過Invariant。需要多Instance時，將State放入Context而非單一File-static Object。

## 7.2 Startup與Registration

Firmware常用Static table或Linker section自動Registration。這超出純C Linkage：Archive extraction可能丟棄沒有普通Reference的Object file，Garbage collection也可能移除Section。要以Build / Linker規則和Map-file test驗證。

## 7.3 Weak override不是C標準

HAL常使用Weak Function讓Board layer覆寫。Weak semantics、勝出規則與未覆寫行為屬Toolchain extension。公開架構若依賴它，需記錄Compiler / Linker契約並測試Duplicate / Missing override；Function pointer table或Explicit registration往往更可控。

## 7.4 Static local與Context

Static local適合真正Program-wide、Call間需保留且有同步策略的小狀態；不適合把Instance state藏起來。ISR / Task共享時仍需Atomic / Critical section；遞迴或Reentrant callback也可能觀察半更新狀態。

---

# 8. Safety / Security Perspective

- 最小化External linkage，縮小可呼叫 / 可修改介面。
- 不公開Mutable global讓任意Module繞過Validation。
- Static local隱藏狀態需納入Race、Reset、Fault recovery與Test isolation。
- Header Static object可能讓Security counter、Nonce或Lock被意外複製成多份。
- Inline Function仍要驗證Argument；展開不會建立Trust boundary。
- External inline部署錯誤可能在特定Optimization出現Missing symbol。
- Weak override、Dynamic registration與Linker table要防止未授權替換或遺漏。
- Linker visibility不是Memory protection；MPU / privilege是另一層。

Module review應列出External symbol allowlist、Owner、Caller、Concurrency與Failure policy，再和`nm` / Map file實際Export比對。

---

# 9. Code Examples

除本節連結的完整檔案外，本章其他Code fence都是Conceptual fragment。

## 9.1 Internal-linkage State與Helper

[完整範例：internal_counter.c](../../../code/Volume02/Chapter10/internal_counter.c)

File-scope Object與Function都以`static`限制在同一Translation unit。

## 9.2 Public API與Private state

[Header：module.h](../../../code/Volume02/Chapter10/module.h)、[Definition：module.c](../../../code/Volume02/Chapter10/module.c)

Header只公開Operation；`module_value`留在Source具有Internal linkage。

## 9.3 External Consumer

[完整範例：module_demo.c](../../../code/Volume02/Chapter10/module_demo.c)

Consumer透過Header呼叫External Function，無法按Name直接存取Private state。

## 9.4 Block-scope Static lifetime

[完整範例：block_static.c](../../../code/Volume02/Chapter10/block_static.c)

`sequence`在Call之間保留Value。範例是單執行Context；產品設計還需處理Wrap、Reentrancy與Synchronization。

## 9.5 Header `static inline`

[Header：inline_math.h](../../../code/Volume02/Chapter10/inline_math.h)、[完整範例：inline_demo.c](../../../code/Volume02/Chapter10/inline_demo.c)

每個Consumer取得Internal-linkage Definition；是否真的Inline由Compiler決定。

---

# 10. Common Mistakes

1. 把所有`static`都解釋成「只初始化一次」。
2. 把File-scope Static和Block-scope Static的Linkage混淆。
3. 認為`extern` Declaration永遠不可能是Definition。
4. Header放Static Mutable object，誤以為全Program共享。
5. Public Header暴露不必要External global。
6. Private Helper忘記`static`，擴大Symbol面。
7. 用Static local保存Per-instance state。
8. 用`volatile`修正Static local的Data race。
9. 認為`inline`強迫展開或保證效能。
10. 只在Header寫External `inline`，未提供策略所需Definition。
11. 混用C17與GNU89 Inline semantics。
12. 依賴Weak / Section extension卻不測Linker行為。

---

# 11. Undefined / Implementation-defined Behavior

| 類別 | 本章情境 | 工程含義 |
|---|---|---|
| Standard-defined | Scope、Internal / External / No linkage | 可建立Module Name boundary |
| Standard-defined | Block-scope Static object具有Static storage duration | Call間保留值，不代表Thread-safe |
| Undefined behavior / constraint risk | 對同一Identifier組合不相容Linkage Declaration | 由共同Header與單一Style避免 |
| Standard-defined | `inline`不強迫Call substitution | 效能依Compiler與量測 |
| Link failure / undefined program model | 需要External definition卻未提供，或提供多份 | 所有Optimization level都要Build / Link test |
| Implementation-defined / extension | GNU inline dialect、Weak、Visibility、Section與Retention | 固定Compiler mode並查文件 |
| Common implementation | Internal object放BSS / Data、未使用Static Function被移除 | 查Map file，不寫成C17保證 |
| Platform-specific | Linker table、Archive extraction、Startup與MPU | 需Build / SoC契約 |

---

# 12. Best Practices

- 每次談`static`都註明File scope或Block scope。
- Public Header只宣告真正Public Entity。
- Source中的Private Function / Object使用Internal linkage。
- Mutable shared state優先封裝在Function或Instance Context。
- Header需要共享一份Object時用`extern` Declaration加單一Definition。
- 不在Header放非必要Static Mutable object。
- 小型Header Helper優先使用可審核的`static inline`。
- 需要Stable symbol時使用Prototype加Source Definition。
- External inline採專案級單一政策並跨Optimization測試。
- Static local需文件化Reset、Wrap、Reentrancy、Thread / ISR語意。
- 以Symbol / Map report檢查實際Export、RAM copy與Dead stripping。
- Weak / Section / Visibility等Extension集中包裝並保留Target test。

---

# 13. Interview Questions

## Q1：File-scope `static`與Block-scope `static`差在哪裡？

前者讓Name具有Internal linkage且Object是Static duration；後者的Name只有Block scope、No linkage，但Object仍是Static duration並跨Call存在。

## Q2：`static` Function能被其他`.c`呼叫嗎？

不能按C Linkage直接以該Name連接；它具有Internal linkage。相同拼字在另一Unit可代表另一Entity。

## Q3：`extern int x = 1;`是Declaration還是Definition？

有Initializer，因此是Definition。`extern`不能被簡化成「不配置Storage」。

## Q4：Header中`static int counter;`有幾份？

每個Include且使用該Declaration的Translation unit各有Internal-linkage Object；不是一份Program-wide counter。

## Q5：`inline`是否保證沒有Function call？

不保證。Compiler可保留Call，也可Inline未標`inline`的Function；需看生成碼與量測。

## Q6：為何Header常用`static inline`？

每Unit得到Internal-linkage Definition，不需要External definition，且Body對Compiler可見。代價是可能Code duplication與不同Function identity。

## Q7：Static local為何可能不可重入？

所有Call共享同一Object；遞迴、Callback、Thread或ISR可能互相覆寫或Data race。要用Context或同步策略。

## Q8：Internal linkage是否等於Security protection？

不是。它限制Name連接，不防止Memory bug、Pointer、DMA或Privilege access；安全仍需Validation與硬體隔離。

---

# 14. Exercises

## Easy

### E1

為十種Declaration標出Scope、Linkage與Storage duration，不使用模糊的「Global / Local」作答案。

### E2

把Header Static counter改成單一Shared object，再改成每Instance Context，說明兩種需求差異。

## Medium

### M1

審查一個有20個External Helper的Driver；建立Public allowlist，其餘改Internal linkage並驗證Symbol table。

### M2

為Static local sequence generator加入Wrap、Reset、Concurrent caller與Test isolation契約，或重構為Context。

## Hard

### H1

建立C17 External inline最小實驗，在`-O0`、`-O2`、LTO與兩種Compiler下驗證Symbol與Definition；提出專案政策。

### H2

審查Linker-section registration在Archive與Garbage collection下的保留行為，設計Map-file CI與Missing-entry failure。

## Interview Challenge

### I1

某Function只在Release Link失敗，Header寫`inline`且沒有Source Definition。解釋C17 Inline、Call substitution、External definition、Compiler dialect與LTO如何導致差異，提出穩健修正。

---

# 15. Review Checklist

- [ ] 我不把Scope、Linkage與Storage duration混為一談。
- [ ] 我能區分File-scope與Block-scope `static`。
- [ ] 我知道Block Static跨Call存在但沒有Linkage。
- [ ] 我知道File-scope Static提供Internal linkage。
- [ ] 我不把`extern`簡化成永遠非Definition。
- [ ] Public Object只有一份External Definition。
- [ ] Private Helper / State不意外Export。
- [ ] 我不在Header放誤導性的Static Mutable object。
- [ ] 我知道Function預設通常External linkage。
- [ ] 我知道`inline`不保證展開。
- [ ] 我能安全使用Header `static inline`。
- [ ] External inline有明確專案政策與Link test。
- [ ] Static local已審查Reentrancy、Race、Reset與Wrap。
- [ ] 我不把Internal linkage當Memory protection。
- [ ] Weak / Section / Visibility都標為平台Extension。
- [ ] 我會檢查Map與Symbol report。

---

# 16. Summary

本章Mental Model是：

> **Scope決定Name在哪裡可見，Linkage決定多個Declaration是否指同一Entity，Storage duration決定Object存在多久；`static`、`extern`與`inline`只能放進這三軸理解。**

```text
public header prototypes
    -> external public definitions
source-only static names
    -> internal implementation
block static object
    -> hidden persistent state
static inline header helper
    -> per-translation-unit definition
```

必須保留的結論：

- File-scope `static`是Internal linkage；Block-scope `static`是No linkage加Static duration。
- `extern`常用於外部Declaration，但帶Initializer仍可成為Definition。
- Header Static object通常每Unit一份，不是Shared global。
- Private Name最小化能改善封裝，但不是硬體Security boundary。
- `inline`不命令Compiler展開；C17 External inline還涉及Definition責任。
- Header `static inline`是常見穩健模式，但仍有Code size與Address identity取捨。
- Static local共享狀態需審查Reentrancy、Concurrency與Test isolation。
- Linker / Compiler Extension必須用Target文件與CI驗證。

下一章將處理Preprocessor、Macro與Conditional compilation，說明文字替換如何在Type checking前改變每個Translation unit，以及如何控制多重求值、優先序與Configuration drift。

---

# Further Reading

- ISO/IEC 9899:2018：Scope、Linkage、Storage-class specifier、Function specifier與Inline definition規則。
- 目標Compiler文件：Inline dialect、LTO、Visibility、Weak、Section與`used` attribute。
- 目標Linker文件：Symbol binding、Archive extraction、Garbage collection、`KEEP`與Map file。
- CERT C：Internal linkage、Shared object、Inline與Identifier visibility相關規則。
- MISRA C：External identifier、Declaration visibility、Inline與Module interface相關指引。
- [Volume 02 Chapter 09 — Translation unit與Header contract](Chapter09-Declarations-Definitions-Headers-and-Translation-Units.md)。
- [Volume 02 Chapter 08 — Atomic、Volatile與Shared state](../Part01-Language-Foundations/Chapter08-Const-Volatile-Restrict-and-Atomic.md)。
