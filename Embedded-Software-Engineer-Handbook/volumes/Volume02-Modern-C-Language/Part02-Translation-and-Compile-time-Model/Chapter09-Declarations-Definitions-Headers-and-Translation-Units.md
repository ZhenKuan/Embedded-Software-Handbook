---
title: "Chapter 09 — Declaration、Definition、Header 與 Translation unit"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 02 — Translation and Compile-time Model"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 09 — Declaration、Definition、Header 與 Translation unit

> Header 不是文字倉庫，而是 Translation unit 之間共同遵守的型別契約；Linker 能連接 Symbol，卻通常無法替你證明兩端宣告相容。

---

## Learning Objectives

完成本章後，你應該能夠：

- 分辨 Declaration、Definition、Tentative definition 與 Function prototype。
- 說明 Preprocessing file、Translation unit、Object file 與 Program image 的關係。
- 判斷 Object / Function 何時需要唯一 External definition。
- 解釋相容宣告與跨 Translation unit 型別一致的重要性。
- 建立 Self-contained、可重複 Include 的公開 Header。
- 使用 Include guard，避免同一 Translation unit 重複定義型別。
- 將公開契約與私有 Implementation 分離。
- 使用 Incomplete structure type 建立 Opaque interface。
- 說明為何不應 `#include` `.c` 檔案或在 Header 放一般 External object definition。
- 解釋 Compiler 與 Linker 各自能檢查哪些錯誤。
- 辨識 ABI mismatch、Stale object、Conditional declaration 與 Include-order dependency。
- 為 Embedded Build 建立可追蹤的 Header dependency 與 generated configuration boundary。

---

## Prerequisites

建議先閱讀：

- [Volume 02 Chapter 01：Declaration、Definition 與 Object](../Part01-Language-Foundations/Chapter01-Variables-Objects-Types-and-Values.md)。
- [Volume 02 Chapter 04：Function prototype 與 API contract](../Part01-Language-Foundations/Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 07：Tag、Incomplete type 與 Opaque model](../Part01-Language-Foundations/Chapter07-Structures-Unions-Enums-Typedef-and-Data-Modeling.md)。
- [Volume 02 Chapter 08：Qualifier 與跨模組型別契約](../Part01-Language-Foundations/Chapter08-Const-Volatile-Restrict-and-Atomic.md)。
- [Volume 01 Chapter 01：Boot image 與 Startup](../../Volume01-Computer-Fundamentals/Part01-How-Computer-Really-Works/Chapter01-What-Happens-When-You-Press-Power.md)。

本章聚焦跨檔案模型。`static`、`extern`、`inline` 與 Linkage 的完整規則在 Chapter 10；Macro 與 Conditional compilation 在 Chapter 11。

---

# 1. Motivation / Why This Matters

單檔 C 程式中，Compiler 同時看得到 Caller 與 Callee。Firmware 分成 Driver、HAL、Protocol、RTOS adapter 與 Application 後，每個 `.c` 通常獨立編譯。若兩端對 Function 或 Object 型別理解不同，Compiler 可能各自接受，Linker 也只看到同名 Symbol，錯誤直到 Runtime 才以 Register、Stack 或資料 Layout 破壞呈現。

例如一個檔案誤寫：

```c
/* Wrong conceptual fragment in one translation unit. */
uint32_t read_sample(uint32_t channel);
```

而 Definition 實際是：

```c
/* Different translation unit. */
uint16_t read_sample(uint16_t channel);
```

兩端若沒有 Include 同一份 Header，傳參與回傳的 ABI 可能不一致。這不是 Linker 能可靠修正的問題。正確方向是讓 Declaration 只有一個維護來源，Definition 所在 `.c` 也 Include 它。

---

# 2. Mental Model

典型 Build pipeline：

```text
source.c + recursively included headers
        -> preprocessing
        -> one translation unit
        -> compiler
        -> object file + symbol / relocation information

many object files + libraries + linker script
        -> linker
        -> executable / firmware image
```

Header 的內容會被前處理器納入每個 Include 它的 Translation unit；Header 本身通常不是獨立編譯單位。每個 `.c` 在編譯時只對自己的 Translation unit 負責，跨檔一致性需由共同 Header、Build dependency、Link-time tool 與測試共同維持。

契約分層：

```text
public header     -> names, types, constants, prototypes, caller contract
private header    -> module-internal declarations shared by selected .c files
source file       -> definitions and private implementation
linker boundary   -> resolves external symbols, not full C type proof
```

---

# 3. Fundamental Concepts

## 3.1 Declaration 與 Definition

Declaration 將 Identifier 與 Type 等資訊引入 Scope。Definition 是同時建立 Function body、配置 Object storage，或完整定義某些 Entity 的 Declaration。

```c
extern uint32_t tick_count;  /* declaration, not an object definition here */
void tick_update(void);      /* function declaration with prototype */

uint32_t tick_count = 0U;    /* object definition */
void tick_update(void)       /* function definition */
{
    ++tick_count;
}
```

每個 Definition 也是 Declaration，但不是每個 Declaration 都是 Definition。Prototype 中使用 `void` 表示無 Parameter；空括號 `f()` 在 C17 表示 Parameter 資訊未指定，不等於「無參數」。

## 3.2 Tentative definition

File scope 下，Object declaration若沒有 Initializer，且沒有 Storage-class specifier或只使用`static`，會形成Tentative definition：

```c
uint32_t error_count;
```

若同一 Translation unit 到結尾都沒有該 Object 的一般 Definition，語意如同提供 Zero initializer 的 Definition。把這種行放在 Header，會讓每個 Include 它的 Translation unit各自產生問題；現代 Compiler 的 Common-symbol選項也可能讓結果由 Link設定改變。

公開 Header 應寫 `extern uint32_t error_count;`，並在恰好一個 `.c` 提供 Definition。更佳設計常用 Function封裝共享狀態，降低直接寫入與同步風險。

## 3.3 相容 Declaration

同一 Identifier 的各 Declaration 必須符合 C 的 Compatible type 與 Linkage 規則。Return type、Parameter type、Qualifier、Array adjustment、Calling convention extension 與 Structure definition 都可能影響契約。

重複相容 Declaration 通常可接受，矛盾 Declaration 則可能需要 Diagnostic；若不相容型別分散在不同 Translation unit，整個程式可進入 Undefined behavior，且不一定要求實作提供診斷。

因此 Definition `.c` 第一個 Include 應是自己的公開 Header，讓 Compiler 直接比較 Prototype 與 Definition。

## 3.4 Translation unit

Preprocessing 完成後得到 Translation unit。Include guard只在「同一 Translation unit」防止 Header body 重複展開；不同 `.c` 各自會得到一份 Declaration，這正是共享契約的目的。

Macro、`#if`、Compiler command-line define與 Include search path 都會改變 Translation unit。兩個 `.c` 若用不同 Feature macro看到不同 Structure layout或 Prototype，即使 Include同名 Header，仍可能不相容。

---

# 4. Language Perspective

## 4.1 Header guard 與 Self-contained header

基本 Header：

```c
#ifndef PROJECT_SENSOR_H
#define PROJECT_SENSOR_H

#include <stddef.h>
#include <stdint.h>

enum sensor_status sensor_read(
    uint16_t channel,
    uint32_t *value);

#endif
```

Guard macro 要在專案內唯一，且避免 Standard保留的 Identifier pattern。`#pragma once` 很常見但不是 C17 標準；可在 Toolchain policy 明確時採用。

Self-contained 表示任何 `.c` 可在沒有特定 Include順序的情況下先 Include 此 Header。Header 若在公開宣告中使用 `size_t` 或 `uint32_t`，應自行 Include 定義它們的 Standard header，而不是要求 Caller先 Include。

## 4.2 Header 應放什麼

常見適合內容：

- Public type、Enum、Structure contract或 Incomplete tag。
- Function prototype。
- `extern` Object declaration（只有確實需要公開 Object 時）。
- Compile-time constant與後續章節會說明的安全 Macro / Inline interface。
- API前置條件、Ownership、Context與 Failure postcondition。

不適合直接放入的一般內容：

- 具 External linkage 的普通 Function definition。
- 每個 Translation unit都不應各自擁有的 Object definition。
- 私有 Structure layout與不必要的 Internal dependency。
- 依 Include順序才成立的未宣告型別。

## 4.3 Opaque type

Header 可只宣告：

```c
struct device;
const struct device *device_default(void);
```

Caller能保存 Pointer卻不能取 `sizeof(struct device)` 或存取 Member。Definition留在 `.c`，因此私有 Layout可改而不必讓所有 Caller重新依賴 Member細節。API仍須描述誰建立 / 銷毀 Object、Pointer是否可 Null、Const view、Thread / ISR contract與 Lifetime。

Opaque不等於安全沙箱；Caller仍可能保存 Dangling pointer或錯用 Cast。它主要縮小 Compile-time coupling與直接存取面。

## 4.4 不要 Include `.c`

`#include "module.c"` 是文字納入，不是連結已編譯模組。它可能造成多重 Definition、私有名稱衝突、Build dependency混亂，並讓同一 Implementation在不同 Macro環境被編成不同版本。

正常做法是 Include Header，分別編譯 `.c`，再由 Linker連接。若專案刻意做 Unity build，也應由 Build system建立清楚規則，不能把它當成一般模組契約。

## 4.5 一個 External definition

若具有 External linkage 的 Identifier在程式中以需要 Definition 的方式使用，整個 Program需要符合標準要求的 External definition。缺少通常產生 Undefined reference；重複通常產生 Multiple definition，但 C 標準並不要求所有跨 Translation unit違規都由 Linker診斷。

Chapter 10會精確處理 Linkage、`extern`、Internal linkage、`inline`與 Definition emission；本章先維持「Header宣告、單一 `.c` 定義」的穩健預設。

---

# 5. Compiler Perspective

Compiler對一個 Translation unit做 Syntax、Constraint、Type checking與 Optimization。它能比較同一 Unit內可見的 Prototype和 Call，卻通常看不到其他 Object file的完整 C Type。

Linker解析 Symbol name、Section與Relocation。C Symbol在常見 ABI不編碼完整 Parameter type，因此同名 Function即使兩端 Signature不同，也可能成功連結。Link-time optimization可能增加跨 Unit診斷與最佳化，但不是應依賴的正確性前提。

Stale object file是另一風險：Header改了，Build dependency卻沒讓所有 Consumer重編。可靠 Build應追蹤遞迴 Include dependency；Clean build能診斷問題，卻不是日常依賴追蹤的替代品。

---

# 6. CPU / Memory Perspective

跨 Translation unit的 Call最後仍遵守 Target ABI：Argument放入哪些 Register / Stack、Return value在哪裡、Aggregate如何傳遞。兩端 Type不一致時，CPU不會知道「Header錯了」，只會依各自生成碼解讀同一狀態。

External Object則由 Linker配置 Address，使用端透過Relocation或平台位置模型取得。`extern` Declaration本身不配置一份新的 Storage；真正 Definition及 Linker script決定所在 Section。

Firmware Image還可能分成 Bootloader / Application、Secure / Non-secure或不同Core各自編譯的Binary。此時普通C Header只描述Source contract，實際Boundary還需固定 ABI、Version、Alignment、Shared-memory ordering與Toolchain相容性。

---

# 7. Embedded Engineering Perspective

## 7.1 Public / Private boundary

Driver公開Header只暴露使用者需要的Handle、Configuration與Operation；Register layout、Workaround state與內部Helper留在Private區域。這降低Rebuild範圍，也避免Application依賴未承諾細節。

## 7.2 Generated header

Board pin、Memory map與Feature configuration常由工具產生Header。應記錄Generator版本、Input來源、可重現性與合法值，且不要手改會被覆寫的檔案。不同Translation unit必須看到一致Configuration fingerprint。

## 7.3 Cross-image interface

Bootloader與Application共享的Header不能直接假設相同Compiler ABI。Persistent / IPC / Mailbox layout應使用固定Width、Endian、Version與逐欄位Encoding，並用Target-specific assertion保護必要Offset。

## 7.4 Include dependency

Header過度Include會增加Build時間、循環Dependency與Coupling。可用Incomplete type減少只需要Pointer的依賴；但不要為了少一個Include而使用未宣告Type或手抄Definition。

---

# 8. Safety / Security Perspective

- 不相容Prototype可能讓Length、Pointer或Return value被錯誤解讀，形成Memory corruption。
- Conditional macro若改變Public Structure layout，所有Producer / Consumer必須一致。
- Header暴露Mutable global會擴大未授權寫入、Race與測試污染面。
- Opaque type可縮小直接修改面，但仍需Lifetime與Authority contract。
- Generated configuration要防止過期、來源不明或不同Unit版本漂移。
- Plugin / IPC / Boot boundary需驗證Version與Size，不能只信Symbol存在。
- Build log應保留Compiler options、Include path與Feature macro，支援重現與Supply-chain稽核。

安全推理鏈：

```text
one canonical declaration
    -> every definition includes it
    -> every caller includes it
    -> dependency-aware rebuild
    -> ABI / version validation at binary boundaries
```

---

# 9. Code Examples

除本節連結的完整檔案外，本章其他Code fence都是Conceptual fragment。

## 9.1 公開Object Declaration與唯一Definition

[Header：public_counter.h](../../../code/Volume02/Chapter09/public_counter.h)、[Definition：public_counter.c](../../../code/Volume02/Chapter09/public_counter.c)

Header以`extern`宣告，Source提供初始化Definition並Include同一Header。公開Mutable object只為示範語言模型；產品API通常優先封裝寫入。

## 9.2 另一個Translation unit使用契約

[完整範例：public_counter_demo.c](../../../code/Volume02/Chapter09/public_counter_demo.c)

Consumer只Include Header，不重寫Prototype或Include Implementation。

## 9.3 Opaque Structure

[Header：opaque_device.h](../../../code/Volume02/Chapter09/opaque_device.h)、[Definition：opaque_device.c](../../../code/Volume02/Chapter09/opaque_device.c)

Header只提供Incomplete tag與Function；Member layout只在Definition Unit可見。

## 9.4 Opaque Consumer

[完整範例：opaque_device_demo.c](../../../code/Volume02/Chapter09/opaque_device_demo.c)

Consumer可保存Const Pointer並呼叫Operation，但無法直接存取Member。

## 9.5 Header smoke test

[完整範例：header_smoke_test.c](../../../code/Volume02/Chapter09/header_smoke_test.c)

此Unit只Include公開Header，驗證它們不依賴隱藏Include順序。正式CI可為每個Public Header產生同類Smoke test。

---

# 10. Common Mistakes

1. 在不同`.c`手抄同一Function Prototype。
2. 用空Parameter list `f()` 表示無Parameter。
3. 把Tentative definition放在Header。
4. Header定義一般External object，造成多重Definition。
5. Definition檔不Include自己的Header。
6. Header依賴Caller先Include`stddef.h`或`stdint.h`。
7. Guard macro重名或使用保留Identifier。
8. `#include` `.c`來解決Undefined reference。
9. Public Header暴露不必要Private Structure member。
10. 用Feature macro讓不同Unit看到不同ABI。
11. Header變更後Build system未重編Consumer。
12. 認為Link成功就證明Function Type一致。

---

# 11. Undefined / Implementation-defined Behavior

| 類別 | 本章情境 | 工程含義 |
|---|---|---|
| Standard-defined | Declaration、Definition、Tentative definition與Translation unit模型 | 可建立Header宣告／Source定義規則 |
| Constraint requiring diagnostic | 同一Translation unit出現特定不相容Declaration | 讓Definition Include Header以提早抓錯 |
| Undefined behavior / no required cross-unit diagnostic | 跨Translation unit對同一Entity使用不相容型別 | Link成功不代表安全 |
| Standard-defined | Include是Preprocessing文字納入 | Header Guard只作用於各自Translation unit |
| Implementation-defined | External name顯著字元、ABI、Calling convention與Object format | 查Compiler / Linker文件 |
| Common implementation | Linker回報Undefined / Multiple definition | 常見診斷，不是完整C Type checker |
| Platform-specific | Linker script、Section、Cross-image ABI與Generated config | 必須由Build / Platform contract補充 |

---

# 12. Best Practices

- 每個公開Entity只有一份Canonical Header declaration。
- Definition `.c`先Include自己的Header。
- Public Header Self-contained且有唯一Guard。
- Header只Include其公開Declaration真正需要的Dependency。
- 普通External Object在Header用`extern`，在單一Source定義。
- 優先以Function封裝Mutable global。
- 只需Pointer時用Incomplete type縮小Coupling。
- 不Include `.c`；Unity build由Build system管理。
- CI執行Header smoke test與乾淨Build。
- Build system追蹤遞迴Header dependency、Compiler option與Feature macro。
- Binary / Persistent boundary另定固定Version與Encoding。
- 不把Linker能解析Symbol當成Type相容證明。

---

# 13. Interview Questions

## Q1：Declaration與Definition差在哪裡？

Declaration引入Name與Type；Definition還建立Function body、Object storage或完整Entity。每個Definition都是Declaration，反之不成立。

## Q2：`extern int x;`是否配置Storage？

這個Declaration通常只宣告在別處定義的Object，不在此處提供Object Definition。整個Program仍需要符合規則的Definition。

## Q3：File-scope `int x;`是什麼？

它可能是Tentative definition；若同一Translation unit沒有一般Definition，結尾會依規則成為Zero-initialized Definition。放在Header會產生跨Unit問題。

## Q4：Header為何要Self-contained？

任何Consumer都能先Include它，不依賴偶然Include順序；Header自行引入公開Declaration所需Type，讓Dependency明確且可測試。

## Q5：為何Definition檔也要Include自己的Header？

Compiler可在同一Translation unit直接比較Prototype與Definition，避免兩份手抄契約漂移。

## Q6：Linker為何抓不到所有Signature mismatch？

常見C Symbol只攜Name等連結資訊，不包含完整Parameter / Return type。兩端可能都各自編譯並以同名Symbol成功連結。

## Q7：Opaque type有何價值？

Caller只能持有Pointer與呼叫API，私有Member layout可隱藏，降低Coupling與未授權直接修改；Lifetime / Ownership仍須另定義。

## Q8：可以Include `.c`嗎？

文字上可以，但通常破壞模組與Definition模型。一般做法是Include Header、分別編譯Source再Link；Unity build必須是明確Build策略。

---

# 14. Exercises

## Easy

### E1

把含Object definition的Header改成`extern` Declaration加單一Source Definition，畫出三個Translation unit。

### E2

為一個Public Header建立Smoke-test `.c`，修正所有Include-order dependency。

## Medium

### M1

把公開Structure改成Opaque type，設計Create / Destroy或Borrowed singleton契約，記錄ABI與測試影響。

### M2

製造Caller / Callee Return type不相容案例，觀察普通Compile、Link與LTO診斷；說明不可依賴哪一層。

## Hard

### H1

設計Generated configuration fingerprint，讓所有Translation unit與Bootloader / Application可驗證Feature macro和Layout版本一致。

### H2

審查大型Include graph，找出循環Dependency、Private leakage與Stale rebuild風險；以Forward declaration和分層Header修正。

## Interview Challenge

### I1

某Firmware Debug版正常、Release版跨檔Call崩潰。從Prototype漂移、Stale object、Conditional macro、ABI option、LTO、Link script與Incremental build建立診斷順序。

---

# 15. Review Checklist

- [ ] 我能分辨Declaration、Definition與Tentative definition。
- [ ] 我知道`f()`在C17不表示無Parameter。
- [ ] 我能畫出Preprocessing、Translation unit、Object file與Link流程。
- [ ] 我讓Definition Include自己的Header。
- [ ] 我不在多個`.c`手抄Prototype。
- [ ] 我的Public Header Self-contained且Guard唯一。
- [ ] 我不把一般External definition放進Header。
- [ ] 我不用Include `.c`代替正常Link。
- [ ] 我能以Incomplete type建立Opaque interface。
- [ ] 我知道Opaque type仍需Lifetime / Ownership契約。
- [ ] 我不認為Link成功證明Type一致。
- [ ] 我能辨識Feature macro造成的跨Unit ABI漂移。
- [ ] Build會追蹤Header dependency並重編Consumer。
- [ ] Cross-image / Persistent boundary有固定Version與Encoding。
- [ ] Generated Header可重現且不手動修改。

---

# 16. Summary

本章Mental Model是：

> **每個Translation unit獨立理解程式；Header提供共同Type contract，Source提供Definition，Linker連接Symbol但通常不證明完整C型別一致。**

```text
canonical header declaration
    -> included by caller
    -> included by definition
    -> separately compiled translation units
    -> linked symbols
    -> validated ABI / version at binary boundaries
```

必須保留的結論：

- Declaration提供資訊，Definition建立實體；Tentative definition有特別的File-scope規則。
- Header要Self-contained、可重複Include，且不放不該重複的External definition。
- Definition Include自己的Header，能在Compiler仍看得到兩者時抓出漂移。
- 跨Translation unit不相容可能沒有Required diagnostic；Link成功不是Type proof。
- Opaque type降低Layout coupling，卻不取代Ownership與Lifetime。
- Build dependency、Feature macro與Generated config也是程式正確性的一部分。
- Cross-image與Persistent格式不能只依賴普通C ABI。

下一章將深入`static`、`extern`、`inline`、Linkage與Module boundary，精確說明名稱在Scope之外是否指向同一Entity，以及Header中的Inline Definition如何部署。

---

# Further Reading

- ISO/IEC 9899:2018：Scope、Linkage、Declaration、Definition、Tentative definition與Translation unit規則。
- 目標Compiler文件：Dependency generation、LTO、ABI、Diagnostic與Common-symbol option。
- 目標Linker文件：Symbol、Relocation、Section、Archive extraction與Linker script。
- CERT C：Declaration consistency、Header、External identifier與Build configuration相關規則。
- MISRA C：Declaration visibility、Prototype、Header organization與Translation unit相關指引。
- [Volume 02 Chapter 04 — Function prototype與API contract](../Part01-Language-Foundations/Chapter04-Functions-Parameters-Return-Values-and-API-Contracts.md)。
- [Volume 02 Chapter 07 — Incomplete Structure與Opaque model](../Part01-Language-Foundations/Chapter07-Structures-Unions-Enums-Typedef-and-Data-Modeling.md)。
