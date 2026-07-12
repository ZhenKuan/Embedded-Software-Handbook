# 術語表

本表維持全書用語一致。第一次使用術語時，建議同時寫出英文；後續可依上下文使用中文或常見英文縮寫。

| English | 慣用繁體中文 | 說明 |
|---|---|---|
| Address | 位址 | 可定位儲存位置或裝置資源的值；其寬度與語意由平台及型別決定。 |
| Memory | 記憶體 | 保存指令或資料的儲存系統。 |
| Object | 物件 / Object | C object model 中用來表示值的一塊資料儲存區域。 |
| Identifier | 識別字 | 程式碼中命名 entity 的符號。 |
| Type | 型別 | 決定值集合、表示方式、合法操作與轉換規則。 |
| Value | 值 | Object 或 expression 所代表的抽象值。 |
| Storage Duration | 儲存期 | Object 的儲存空間存在多久。 |
| Scope | 作用域 | Identifier 在原始碼中可見的範圍。 |
| Linkage | 連結性 | 不同宣告是否指向同一 entity 的規則。 |
| Lifetime | 生命週期 | Object 在程式執行期間存在的區段。 |
| Undefined Behavior (UB) | 未定義行為 | 標準不對該程式行為施加要求。 |
| Implementation-defined | 實作定義 | 實作必須選擇並記錄其行為。 |
| Unspecified | 未指定 | 標準允許多個選擇，實作不必記錄每次選哪一個。 |
| Standard-defined | 標準定義 | 語言標準明確保證的語意。 |
| Common implementation | 常見實作 | 常見但不是語言標準保證的行為。 |
| Platform-specific | 平台特定 | 由 ISA、ABI、SoC、Compiler 或作業環境決定的行為。 |
| Alignment | 對齊 | Object 位址需滿足的倍數限制。 |
| Padding | 填充 | 為對齊或表示需求加入、但不直接表示 member value 的空間或 bits。 |
| Endianness | 位元組序 | 多位元組值在記憶體中排列 byte 的順序。 |
| Stack Frame | 堆疊框架 / Stack Frame | 一次函式呼叫可能使用的參數、區域狀態與保存資訊。 |
| Translation Unit | 翻譯單元 | 預處理完成後交給 Compiler 的 C 原始碼單位。 |
| Qualifier | 型別限定詞 | `const`、`volatile`、`restrict`、`_Atomic` 等型別語意。 |
| Sequence / Sequencing | 求值順序關係 / Sequencing | Expression 內 value computation 與 side effect 的先後關係。 |
| Calling Convention | 呼叫慣例 | 規定參數、回傳值、Register 保存與 Stack 使用方式的 ABI 規則。 |
| Reentrancy | 可重入性 | 函式在前一次呼叫未完成時再次進入，仍能維持正確行為的性質。 |
| Precondition | 前置條件 | Caller 在呼叫 API 前必須滿足的契約。 |
| Postcondition | 後置條件 | API 正常或失敗返回後保證成立的契約。 |
| Ownership | 所有權 | 誰負責資源生命週期、修改與釋放的契約。 |
