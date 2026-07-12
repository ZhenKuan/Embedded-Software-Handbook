# 寫作風格指南

本文件將 [AGENTS.md](../AGENTS.md) 的規則整理為日常編寫與審查清單；若兩者衝突，以 `AGENTS.md` 為準。

## 語言與術語

- 主體使用繁體中文（zh-TW），技術名詞首次出現時保留英文。
- 使用台灣慣用語，例如「位址」「記憶體」「型別」「未定義行為」。
- 英文術語已廣泛使用時不勉強翻譯，例如 Pointer、Stack、Compiler、Linker。
- 區分標準保證、實作定義、未指定、未定義行為、常見實作與平台特定行為。
- 不猜測標準條文編號，也不把常見 ABI 或 32-bit MCU 行為寫成 C 語言保證。

## 章節結構

新章 front matter 至少包含：

```yaml
---
title: "Chapter NN — 中文標題"
book: "Embedded Software Engineer Handbook"
volume: "Volume XX — ..."
part: "Part XX — ..."
status: "Draft for Review"
language: "zh-TW"
---
```

正文先建立 Mental Model，再連結 Language、Compiler、CPU / Memory、Embedded Engineering；Safety、Security、Assembly 或 MMIO 只在確實有助於主題時加入。每章應包含 Learning Objectives、Prerequisites、實質範例、常見錯誤、最佳實務、面試題、分級練習、Review Checklist、Summary 與 Further Reading。

## 深度與重複控制

- 每個知識點回答「為什麼」，避免只列語法或名詞。
- 前章已完整說明的內容只做簡短 recap，並使用相對連結。
- 不用大量一兩句的小節灌水，不以篇幅或小節數代替技術深度。
- Volume 02 聚焦 C 語言規則與安全寫法；Pointer 深度留給 Volume 03；硬體控制與並行 driver pattern 留給 Volume 04；安全機制與威脅模型留給 Volume 08。

## 程式碼與圖

- C 以 C17 為基準；可編譯範例使用專案警告旗標驗證。
- 完整 C 程式使用 `int main(void)`，control body 一律加大括號。
- Size 使用 `size_t`；硬體與 Protocol 欄位使用合適固定寬度型別。
- 不假設 `int` 寬度、plain `char` signedness 或 signed overflow 行為。
- 危險範例必須明確標為錯誤；概念程式碼標為 conceptual 或改用 `text` fence。
- Memory 圖需標示位址方向、object boundary、單位、位元組序假設與 conceptual 性質。

## 引用與題目可信度

- 公司題目只有具可靠來源時才可聲稱為官方題目。
- 風格化練習標為 `Company-style practice` 或對應 `-style`，並保留來源與重建聲明。
- 相對連結必須能由 `scripts/check_links.py` 解析且目標存在。

## 完成前檢查

```text
python scripts/check_book.py
python scripts/check_links.py
bash scripts/check_examples.sh
```

只有實際執行過的工具才能在 `CHANGELOG.md` 記為 PASS。章節完成後將 front matter 保持為 `Draft for Review`，並同步更新 `BOOK_STATUS.md`、`SUMMARY.md` 與 `CHANGELOG.md`。
