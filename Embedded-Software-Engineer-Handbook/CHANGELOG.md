# Changelog

## 2026-07-17

### Added

- Added Volume 02 Chapter 05, "陣列與多維陣列：Extent、Layout 與邊界", as `Draft for Review`.
- Added five standalone Chapter 05 C17 examples covering Array extent, bounds-checked access, partial and designated initialization, pointer-to-row matrix parameters, and Structures containing arrays.
- Added Volume 02 Chapter 06, "字元資料、C String 與 Null termination", as `Draft for Review`.
- Added five standalone Chapter 06 C17 examples covering bounded Terminator search, Length-delimited text copying, String literals versus modifiable arrays, Binary payloads, and checked `snprintf` results.
- Added Volume 02 Chapter 07, "Structure、Union、Enum、typedef 與資料建模", as `Draft for Review`.
- Added five standalone Chapter 07 C17 examples covering Designated aggregate initialization, Tagged unions, validated Enum decoding, portable Layout invariants, and Pointer-member Shallow copy.
- Added Volume 02 Chapter 08, "const、volatile、restrict 與 _Atomic：四種不同的型別承諾", as `Draft for Review`.
- Added five standalone Chapter 08 C17 examples covering Read-only API contracts, Volatile snapshots, Restricted Buffer transforms, Relaxed Atomic counters, and Compare-exchange state transitions.
- Added Volume 02 Chapter 09, "Declaration、Definition、Header 與 Translation unit", as `Draft for Review`.
- Added five Chapter 09 C17 translation units plus two public Headers covering External object declaration / definition, Header consumers, Opaque types, and Header self-containment smoke tests.
- Added Volume 02 Chapter 10, "static、extern、inline、Linkage 與模組邊界", as `Draft for Review`.
- Added five Chapter 10 C17 translation units plus two Headers covering Internal-linkage state, Public APIs with Private state, Block-scope Static lifetime, and Header `static inline` helpers.

### Changed

- Advanced the sole `WRITING` state from Volume 02 Chapter 05 to Chapter 06 after completing the Chapter 05 quality boundary.
- Added Chapter 05 to `SUMMARY.md` and synchronized the roadmap update date.
- Advanced the sole `WRITING` state from Volume 02 Chapter 06 to Chapter 07 after completing the Chapter 06 quality boundary.
- Added Chapter 06 to `SUMMARY.md` and refreshed the resolved-inventory note so it no longer names a stale current chapter.
- Advanced the sole `WRITING` state from Volume 02 Chapter 07 to Chapter 08 after completing the Chapter 07 quality boundary.
- Added Chapter 07 to `SUMMARY.md`.
- Advanced the sole `WRITING` state from Volume 02 Chapter 08 to Chapter 09 after completing the Chapter 08 quality boundary.
- Added Chapter 08 to `SUMMARY.md` and opened Volume 02 Part 02 in roadmap state.
- Advanced the sole `WRITING` state from Volume 02 Chapter 09 to Chapter 10 after completing the Chapter 09 quality boundary.
- Added Volume 02 Part 02 and Chapter 09 to `SUMMARY.md`.
- Advanced the sole `WRITING` state from Volume 02 Chapter 10 to Chapter 11 after completing the Chapter 10 quality boundary.
- Added Chapter 10 to `SUMMARY.md`.

### Fixed

- Distinguished Array objects from adjusted Pointer parameters, preserved inner multidimensional extents, and documented zero-length arrays, VLA capability, one-past boundaries, size multiplication, and `T **` layout limits without treating common platform behavior as a C17 guarantee.
- Distinguished Character arrays, valid C Strings, String literals, fixed-width fields, and Binary payloads; documented `strncpy`, `snprintf`, `<ctype.h>`, Encoding, Missing terminators, and Freestanding-library limits with explicit contracts.
- Distinguished Structure value copy from Pointer-member Shallow copy, and documented Padding, Tagged unions, Enum ABI, `typedef` aliases, Flexible array members, Bit-fields, serialization, and external-tag validation without fixing implementation-dependent Layout.
- Separated `const` access control, `volatile` observation, `restrict` Aliasing promises, and `_Atomic` synchronization; documented MMIO, Data-race, Memory-order, Lock-free, ISR, and compound-invariant limits without treating one qualifier as another.
- Distinguished Declaration, Definition, Tentative definition, Translation unit, Object file, and Link boundary; documented self-contained Headers, Opaque types, ABI drift, generated configuration, stale rebuilds, and cross-image contracts.
- Separated Scope, Linkage, and Storage duration; documented File- and Block-scope `static`, `extern` Definitions, Header-local state, C17 Inline Definition responsibility, Static local reentrancy, Weak-symbol extensions, and Linker retention.

### Validation

- Markdown checks: PASS — `check_book.py` inspected 17 Markdown files and 9 chapters before project-state synchronization.
- Link checks: PASS — `check_links.py` resolved 59 links across 17 Markdown files before project-state synchronization.
- Supplemental C syntax parser: PASS — all 15 standalone Chapter 03–05 `.c` files parsed after replacing standard headers and object-like constants with parser stubs; this is not a Compiler PASS.
- C examples: SKIP — 15 `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- `git diff --check`: PASS — no whitespace errors; Git only reported existing line-ending conversion notices for `README.md` and `SUMMARY.md`.

#### Volume 02 Chapter 06 boundary

- Markdown checks: PASS — `check_book.py` inspected 18 Markdown files and 10 chapters before project-state synchronization.
- Link checks: PASS — `check_links.py` resolved 72 links across 18 Markdown files before project-state synchronization.
- Supplemental C syntax parser: PASS — all 20 standalone Chapter 03–06 `.c` files parsed after replacing standard headers, format macros, and object-like constants with parser stubs; this is not a Compiler PASS.
- C examples: SKIP — 20 `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- `git diff --check`: PASS — no whitespace errors; Git only reported existing line-ending conversion notices for `README.md` and `SUMMARY.md`.

#### Volume 02 Chapter 07 boundary

- Markdown checks: PASS — `check_book.py` inspected 19 Markdown files and 11 chapters before project-state synchronization.
- Link checks: PASS — `check_links.py` resolved 86 links across 19 Markdown files before project-state synchronization.
- Supplemental C syntax parser: PASS — all 25 standalone Chapter 03–07 `.c` files parsed after replacing standard headers and macros with parser stubs; this is not a Compiler PASS.
- C examples: SKIP — 25 `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- `git diff --check`: PASS — no whitespace errors; Git only reported existing line-ending conversion notices for `README.md` and `SUMMARY.md`.
- Project-state recheck: PASS — Markdown remained 19 files / 11 chapters, links increased to 87 valid targets, Chapter 08 is the sole `WRITING` entry, and unavailable compilers / analyzers remained explicit SKIPs.

#### Volume 02 Chapter 08 boundary

- Markdown checks: PASS — `check_book.py` inspected 20 Markdown files and 12 chapters before project-state synchronization.
- Link checks: PASS — `check_links.py` resolved 101 links across 20 Markdown files before project-state synchronization.
- Supplemental C syntax parser: PASS — all 30 standalone Chapter 03–08 `.c` files parsed after replacing standard headers, Atomic aliases, and macros with parser stubs; this is not a Compiler PASS.
- C examples: SKIP — 30 `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- `git diff --check`: PASS — no whitespace errors; Git reported only a line-ending conversion notice for the new `restrict_transform.c` example.
- Project-state recheck: PASS — Markdown remained 20 files / 12 chapters, links increased to 102 valid targets, Chapter 09 is the sole `WRITING` entry, and unavailable compilers / analyzers remained explicit SKIPs.

#### Volume 02 Chapter 09 boundary

- Markdown checks: PASS — `check_book.py` inspected 21 Markdown files and 13 chapters before project-state synchronization.
- Link checks: PASS — `check_links.py` resolved 116 links across 21 Markdown files before project-state synchronization.
- Supplemental syntax parser: PASS — all 35 standalone Chapter 03–09 `.c` files and both Chapter 09 public Headers parsed after replacing standard headers, Atomic aliases, and macros with parser stubs; this is not a Compiler PASS or Link PASS.
- C examples: SKIP — 35 `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- `git diff --check`: PASS — no whitespace errors; Git reported line-ending conversion notices only.
- Project-state recheck: PASS — Markdown remained 21 files / 13 chapters, links increased to 117 valid targets, Chapter 10 is the sole `WRITING` entry, and unavailable compilers / analyzers remained explicit SKIPs.

#### Volume 02 Chapter 10 boundary

- Markdown checks: PASS — `check_book.py` inspected 22 Markdown files and 14 chapters before project-state synchronization.
- Link checks: PASS — `check_links.py` resolved 131 links across 22 Markdown files before project-state synchronization.
- Supplemental syntax parser: PASS — all 40 standalone Chapter 03–10 `.c` files and four Chapter 09–10 public Headers parsed after replacing standard headers, Atomic aliases, and macros with parser stubs; this is not a Compiler PASS or Link PASS.
- C examples: SKIP — 40 `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- `git diff --check`: PASS — no whitespace errors; Git reported line-ending conversion notices only.
- Project-state recheck: PASS — Markdown remained 22 files / 14 chapters, links increased to 132 valid targets, Chapter 11 is the sole `WRITING` entry, and unavailable compilers / analyzers remained explicit SKIPs.

## 2026-07-13

### Added

- Added the user-supplied `AGENTS.md` as the repository-level instruction source.
- Added the canonical roadmap and truthful chapter inventory in `BOOK_STATUS.md`.
- Added `docs/STYLE_GUIDE.md` and `docs/GLOSSARY.md`.
- Added `scripts/check_book.py`, `scripts/check_links.py`, and `scripts/check_examples.sh`.
- Added Volume 02 Chapter 04, "函式、參數、回傳值與 API 契約", as `Draft for Review`.
- Added five standalone Chapter 04 C17 examples covering value parameters, output parameters, Array + Count, Status + Output, Callback Context, and Caller-provided storage.
- Reconstructed the missing Volume 02 Chapter 03, "控制流程、分支、迴圈與錯誤路徑", as a complete `Draft for Review`.
- Added five standalone Chapter 03 C17 examples covering Guard clauses, reverse Cleanup, bounded Retry / Deadline, Enum state machines, and MC/DC decisions.

### Changed

- Renamed existing Volume directories to the canonical names without changing chapter content.
- Moved the reconstructed MediaTek practice file to `exercises/interview/` while preserving its disclaimer and contents.
- Rebuilt `SUMMARY.md` from files that actually exist and expanded `README.md` with project navigation and validation commands.
- Recorded the missing Volume 02 Chapter 03 source instead of falsely marking it complete, and followed the explicit Chapter 04 start before returning to repair that gap.
- Hardened validation for malformed chapter names, document H1 ordering, balanced Markdown destinations, Windows case-sensitive link portability, all available GCC / Clang families, `cppcheck`, `clang-tidy`, and safe temporary cleanup.
- Moved the sole `WRITING` state to the missing Volume 02 Chapter 03 after Chapter 04 reached a complete chapter boundary.
- Restored Chapter 03 to the canonical navigation order, added its Chapter 04 prerequisite cross-link, and advanced the sole `WRITING` state to Chapter 05.

### Fixed

- Corrected MMIO `|=` examples in Volume 01 Chapters 02 and 03 to describe volatile Read-Modify-Write and unsafe W1C / side-effect cases.
- Qualified `sum_to_n()` signed-overflow, endian, IEEE-754, byte-width, object-representation, and `memcpy()` assumptions in existing Volume 01 drafts.
- Corrected tentative-definition, Pointer subtraction, integer promotion, exact-width conversion, representation-copy, MMIO transaction, and `uintptr_t` explanations in Volume 02 Chapter 01.
- Corrected signed addition overflow / underflow guards, floating-to-integer NaN handling, narrowing rules, definite UB wording, 32-bit bit literals, format macros, and user-reconstructed question labels in Volume 02 Chapter 02.
- Updated the interview exercise location metadata after its non-destructive move.

### Validation

- Markdown checks: PASS — `check_book.py` inspected 14 Markdown files and 6 chapters after normalization.
- Link checks: PASS — `check_links.py` resolved 16 links across 14 Markdown files after the changelog was created.
- C examples: SKIP — no `.c` files existed under `code/` at normalization time.
- C++ examples: SKIP — no `.cpp` files existed under `code/` at normalization time.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.

#### Volume 02 Chapter 04 boundary

- Markdown checks: PASS — `check_book.py` inspected 15 Markdown files and 7 chapters.
- Link checks: PASS — `check_links.py` resolved 29 links across 15 Markdown files.
- C examples: SKIP — five `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- Project-state recheck: PASS — Markdown remained 15 files / 7 chapters, links increased to 30 valid targets, and example compilation remained an explicit tool-unavailable SKIP.

#### Volume 02 Chapter 03 boundary

- Markdown checks: PASS — `check_book.py` inspected 16 Markdown files and 8 chapters.
- Link checks: PASS — `check_links.py` resolved 45 links across 16 Markdown files before project-state synchronization.
- Supplemental C syntax parser: PASS — all 10 standalone Chapter 03 / 04 `.c` files parsed after replacing standard headers with parser stubs; this is not a Compiler PASS.
- C examples: SKIP — ten `.c` files were discovered, but neither GCC nor Clang is available.
- C++ examples: SKIP — no `.cpp` files exist under `code/`.
- `cppcheck`: SKIP — tool unavailable.
- `clang-tidy`: SKIP — tool unavailable.
- Project-state recheck: PASS — Markdown remained 16 files / 8 chapters, links increased to 47 valid targets, and compilation / analyzers remained explicit tool-unavailable SKIPs.
