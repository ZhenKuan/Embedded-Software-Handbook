# Embedded Software Engineer Handbook

本專案的目標，是建立一套能讓讀者從基礎一路成長為 Embedded Software Engineer 的長期教材。重點不是背誦 API，而是把語言語意、Compiler、ISA、CPU、Memory、Peripheral、工程實務與安全觀點連成可推導的 Mental Model。

## 閱讀與專案狀態

- [全書目錄](SUMMARY.md)
- [Roadmap 與章節狀態](BOOK_STATUS.md)
- [寫作規則](AGENTS.md)
- [寫作風格指南](docs/STYLE_GUIDE.md)
- [術語表](docs/GLOSSARY.md)
- [變更紀錄](CHANGELOG.md)

## Volumes

1. Computer Fundamentals
2. Modern C Language
3. Memory and Pointer Mastery
4. Embedded Programming
5. Modern C++
6. Operating Systems and Linux
7. Algorithms for Embedded Interviews
8. Embedded Security
9. Firmware Architecture
10. Interview Handbook

## 驗證

在 Repository root 執行：

```text
python scripts/check_book.py
python scripts/check_links.py
bash scripts/check_examples.sh
```

工具不存在時，範例檢查會明確回報 `SKIP`；只有實際完成的檢查才會回報 `PASS`。
