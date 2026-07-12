---
title: "Chapter 02 — Integer、Operator、Promotion 與 Conversion：為什麼簡單運算也會出錯？"
book: "Embedded Software Engineer Handbook"
volume: "Volume 02 — Modern C Language"
part: "Part 01 — Language Foundations"
status: "Draft for Review"
language: "zh-TW"
---

# Chapter 02 — Integer、Operator、Promotion 與 Conversion：為什麼簡單運算也會出錯？

> C 語言的整數運算，看起來像數學；實際上卻同時受到型別寬度、signedness、promotion、conversion、precedence、sequencing 與 overflow 規則影響。

---

## Learning Objectives

完成本章後，你應該能夠：

- 理解整數型別的 rank、range 與 signedness。
- 分辨 signed overflow、unsigned wraparound、narrowing conversion。
- 理解 integer promotion 與 usual arithmetic conversions。
- 分析 mixed signed/unsigned expression。
- 理解 shift、bitwise、logical、comparison、assignment operator。
- 正確解讀 operator precedence 與 associativity。
- 區分 precedence、associativity、evaluation order、sequencing。
- 判斷常見 Undefined Behavior。
- 正確撰寫 bit mask、bit set、clear、toggle、extract、swap。
- 理解 compound assignment 與一般 assignment 的差異。
- 分析 pre-increment 與 post-increment。
- 讀懂使用者依聯發科練習畫面重建的運算子陷阱題，並與官方題庫聲明清楚區隔。
- 從 Compiler、CPU 與 Embedded 實務角度分析 C expression。
- 避免 Firmware 中常見的整數截斷、長度驗證與位元操作錯誤。

---

## Prerequisites

建議先閱讀：

- Volume 02 Chapter 01：Variable、Object、Type、Storage Duration。
- Volume 01：Register、Memory、ALU、Load / Store。

---

# 1. C 的整數不是「無限精度數學整數」

數學中的整數：

```text
... -3, -2, -1, 0, 1, 2, 3 ...
```

沒有固定上限。

C 的整數型別有固定範圍。

例如常見 32-bit `int`：

```text
-2147483648 ~ 2147483647
```

常見 32-bit `unsigned int`：

```text
0 ~ 4294967295
```

所以：

```c
int x = 2147483647;
x++;
```

不是單純的「變成 2147483648」。

如果 `int` 無法表示結果，signed overflow 發生。

---

# 2. Integer Type Rank

C 對整數型別定義 conversion rank。

典型順序：

```text
signed char
< short
< int
< long
< long long
```

對應 unsigned 型別具有相同 rank。

Rank 影響：

- Integer promotion
- Mixed-type arithmetic
- Comparison
- Conditional operator
- Function argument conversion

---

# 3. Integer Promotion

小於 `int` rank 的整數型別，在許多運算中會先 promotion。

常見型別：

```c
char
signed char
unsigned char
short
unsigned short
_Bool
```

---

## 3.1 Promotion 規則

若 `int` 能表示原型別所有值：

```text
promotion → int
```

否則：

```text
promotion → unsigned int
```

---

## 3.2 範例：`uint8_t + uint8_t`

```c
uint8_t a = 200U;
uint8_t b = 100U;

uint8_t c = a + b;
```

步驟：

```text
a → int 200
b → int 100
200 + 100 = int 300
300 轉回 uint8_t
```

`uint8_t` 若存在，依定義就是無 padding 的 8-bit unsigned integer type：

```text
300 mod 256 = 44
```

所以：

```text
c == 44
```

---

## 3.3 為什麼不是 8-bit 加法？

因為語言規則先 promotion。

CPU 最後用幾 bit 指令，是 Compiler 決定。

在此 `uint8_t + uint8_t` 範例中，C 語言層的 expression type 是 `int`。

---

# 4. Usual Arithmetic Conversions

當 binary operator 的兩個 operand 型別不同，C 會找共同型別。

常見於：

```c
+
-
*
/
%
<
>
==
&
|
^
```

簡化思考流程：

1. 先做 integer promotion。
2. 若型別相同，直接使用。
3. 若 signedness 相同，轉成 rank 較高者。
4. 若 signed/unsigned 混合，依 rank 與可表示範圍決定。

---

# 5. Signed / Unsigned 混用

```c
int a = -1;
unsigned int b = 1U;

if (a < b) {
    puts("a < b");
}
```

很多人直覺：

```text
-1 < 1 → true
```

`int` 與 `unsigned int` rank 相同，而 `int` 無法表示 `unsigned int` 的完整值域，因此 `a` 會轉為 `unsigned int`。在常見 32-bit 平台上：

```text
a 轉為 unsigned int
-1 → 4294967295
```

比較變成：

```text
4294967295 < 1
```

結果必定為 false；`4294967295` 只是 32-bit `unsigned int` 平台上的具體表示值。

---

## 5.1 為什麼危險？

因為程式表面看起來像數學比較，但實際先轉型。

---

## 5.2 Firmware 常見案例

```c
int received = driver_read(buffer, size);

if (received < sizeof(buffer)) {
    ...
}
```

若 `driver_read()` 回傳 `-1` 表示錯誤：

```text
-1 轉為 size_t
→ 巨大 unsigned value
```

結果與預期不同。

正確：

```c
if (received < 0) {
    return ERROR_IO;
}

if ((size_t)received < sizeof(buffer)) {
    ...
}
```

---

# 6. Unsigned Wraparound

Unsigned arithmetic 使用 modulo `2^N`。

例如 8-bit：

```c
uint8_t x = 255U;
x++;
```

結果：

```text
0
```

這是定義良好的。

---

## 6.1 Unsigned Underflow

```c
uint8_t x = 0U;
x--;
```

結果：

```text
255
```

也是定義良好的。

---

## 6.2 定義良好不代表安全

例如：

```c
size_t len = 0U;
len--;
memcpy(dst, src, len);
```

`len` 變成巨大值，可能造成嚴重 memory corruption。

---

# 7. Signed Overflow

```c
int x = INT_MAX;
x++;
```

屬於 Undefined Behavior。

Compiler 可以假設：

```text
合法程式不會發生 signed overflow
```

並據此最佳化。

---

## 7.1 為什麼不是保證 two's complement wrap？

硬體可能會 wrap，但 C 語言標準不保證。

即使目標 CPU 使用 two's complement，Compiler 仍可利用 UB 規則最佳化。

---

## 7.2 安全檢查

加法前：

```c
if ((b > 0 && a > INT_MAX - b) ||
    (b < 0 && a < INT_MIN - b)) {
    return ERROR_OVERFLOW;
}

result = a + b;
```

乘法也要檢查範圍。

---

# 8. Narrowing Conversion

較寬型別轉為較窄型別：

```c
uint32_t x = 300U;
uint8_t y = x;
```

`y` 變成：

```text
44
```

轉成 unsigned integer type 的結果由標準定義：反覆加上或減去「目標型別最大值加 1」，直到落入其值域。對 `uint8_t`，這就是 modulo 256。

---

## 8.1 Signed Narrowing

```c
int32_t x = 1000;
int8_t y = x;
```

若 value 無法由目標 signed integer type 表示，結果是 implementation-defined，或 implementation-defined signal 可能被 raised；portable code 不應依賴特定結果。

---

## 8.2 Best Practice

轉型前先做 range check：

```c
if (x > UINT8_MAX) {
    return ERROR_RANGE;
}

uint8_t y = (uint8_t)x;
```

---

# 9. Floating-to-Integer Conversion

```c
double d = 3.5;
int i = d;
```

結果：

```text
3
```

小數部分朝零截去。

---

## 9.1 超出範圍

轉換會先捨去小數部分；若剩下的 integral part 無法由目標整數型別表示，行為是 Undefined Behavior。NaN 與 infinity 也不能轉為一般整數值。

所以外部輸入轉型前要檢查：

```c
#include <math.h>

if (!isfinite(d) ||
    d < (double)INT_MIN || d > (double)INT_MAX) {
    return ERROR_RANGE;
}
```

此檢查採保守邊界，適合常見 `int` 邊界能由 `double` 精確表示的平台；特殊 data model 應使用平台已驗證的 checked conversion。

---

# 10. Assignment Expression

```c
a = b = 3;
```

Assignment operator 右結合：

```c
a = (b = 3);
```

Assignment expression 本身也有 value。

所以：

```text
b 先變 3
(b = 3) 的 expression value 是 3
a 再變 3
```

---

# 11. Assignment Chaining 與型別轉換

```c
int i;
double d;
```

---

## 11.1 `d = i = 3.5;`

解析：

```c
d = (i = 3.5);
```

步驟：

```text
3.5 → int 3
i = 3
assignment expression value = 3
3 → double 3.0
d = 3.0
```

結果：

```text
i = 3
d = 3.0
```

---

## 11.2 `i = d = 3.5;`

解析：

```c
i = (d = 3.5);
```

結果：

```text
d = 3.5
i = 3
```

---

# 12. Compound Assignment

```c
x += y;
```

不是單純文字替換成：

```c
x = x + y;
```

語意接近，但左 operand 通常只求值一次。

---

## 12.1 範例

```c
a[i++] += 1;
```

Compound assignment 只會讓 `i++` 對左 operand address 計算一次。

若手動寫：

```c
a[i++] = a[i++] + 1;
```

不只結果不同，還可能 Undefined Behavior。

---

## 12.2 隱含轉型差異

```c
uint8_t x = 250U;

x += 10;
```

語意概念上：

```c
x = (uint8_t)(x + 10);
```

結果 wrap 成 4。

---

# 13. Pre-increment 與 Post-increment

---

## 13.1 Pre-increment

```c
++x
```

先遞增，再產生新 value。

---

## 13.2 Post-increment

```c
x++
```

expression 先產生舊 value，再完成遞增 side effect。

---

## 13.3 範例

```c
int x = 5;
int a = ++x;
```

結果：

```text
x = 6
a = 6
```

```c
int x = 5;
int a = x++;
```

結果：

```text
a = 5
x = 6
```

---

# 14. Factorial 合併寫法

```c
while (n > 1)
    ret *= n--;
```

因為 `n--` 先提供舊值，再遞減。

若寫：

```c
ret *= --n;
```

會先遞減，少乘一次原始 `n`。

---

# 15. Operator Precedence

Precedence 決定 expression 如何分組。

例如：

```c
a + b * c
```

解析：

```c
a + (b * c)
```

不是：

```c
(a + b) * c
```

---

## 15.1 常見優先順序

由高到低，簡化版：

```text
postfix:      x++ x-- () [] -> .
unary:        ++x --x ! ~ * & sizeof cast
multiplicative: * / %
additive:       + -
shift:          << >>
relational:     < <= > >=
equality:       == !=
bitwise AND:    &
bitwise XOR:    ^
bitwise OR:     |
logical AND:    &&
logical OR:     ||
conditional:    ?:
assignment:     = += -= *= ...
comma:          ,
```

---

# 16. Associativity

Associativity 決定同一 precedence operator 如何分組。

---

## 16.1 Left Associative

```c
a - b - c
```

解析：

```c
(a - b) - c
```

---

## 16.2 Right Associative

Assignment：

```c
a = b = c
```

解析：

```c
a = (b = c)
```

---

# 17. Precedence 不等於 Evaluation Order

這是非常重要的觀念。

```c
f(a(), b());
```

即使逗號在語法中分隔 argument，C 不保證先執行 `a()` 還是 `b()`。

Precedence 只決定 parse tree，不決定實際求值順序。

---

# 18. Sequencing

Sequencing 描述一個 side effect 是否確定發生在另一個操作之前。

若對同一 scalar object 的兩個修改彼此 unsequenced，或修改與使用其值的另一個 value computation 彼此 unsequenced，行為就是 Undefined Behavior。

---

# 19. 經典 UB：多次修改同一變數

```c
printf("%d %d\n", x++, ++x);
```

對 `x` 的修改未被明確排序。

結果是 Undefined Behavior。

不能回答固定輸出。

---

## 19.1 另一個經典

```c
i = i++;
```

這不是合法的「先 assign 再 increment」技巧。

它涉及未排序的修改，屬於 UB。

---

## 19.2 Array Index

```c
a[i] = i++;
```

`i` 同時用於 index read 與 modification，若彼此未排序，屬於 UB。

---

# 20. Short-circuit Evaluation

Logical AND 與 OR 有明確 short-circuit。

---

## 20.1 `&&`

```c
left && right
```

先算 `left`。

若 `left == 0`，不算 `right`。

---

## 20.2 `||`

```c
left || right
```

先算 `left`。

若 `left != 0`，不算 `right`。

---

## 20.3 安全 Null Check

```c
if (p != NULL && p->ready) {
    ...
}
```

若 `p == NULL`，右側不求值。

---

# 21. Logical Operator 的結果

```c
!
&&
||
```

結果是 `int` 0 或 1。

例如：

```c
int x = 5;
int y = !x;
```

結果：

```text
y = 0
```

---

# 22. C 的 Truth Value

條件中：

```text
0 → false
非 0 → true
```

所以：

```c
if (-1)
```

為 true。

---

## 22.1 錯誤 Macro

```c
#define FALSE_VALUE (-1)
```

這在 C condition 中其實是真。

應使用：

```c
#include <stdbool.h>
bool ready = false;
```

---

# 23. Assignment 與 Comparison

```c
if (x = 0)
```

是 assignment。

結果：

```text
x 被設為 0
assignment expression value = 0
condition false
```

比較應寫：

```c
if (x == 0)
```

---

## 23.1 Compiler Warning

建議開啟：

```text
-Wall
-Wextra
-Wparentheses
```

---

# 24. 使用者重建題：Assignment + Logical OR

```c
int c = 0;

if (c = 0 || c == 0)
    printf("1");
```

因 precedence：

```c
c = (0 || (c == 0));
```

初始 `c == 0`：

```text
0 || 1 → 1
c = 1
```

所以：

```text
印 1
最後 c = 1
```

---

# 25. Bitwise Operators

```text
&   bitwise AND
|   bitwise OR
^   bitwise XOR
~   bitwise NOT
<<  left shift
>>  right shift
```

---

# 26. AND

```text
0 & 0 = 0
0 & 1 = 0
1 & 0 = 0
1 & 1 = 1
```

用途：

- Mask
- Clear bit
- Test bit

---

# 27. OR

```text
0 | 0 = 0
0 | 1 = 1
1 | 0 = 1
1 | 1 = 1
```

用途：

- Set bit
- 合併 flags

---

# 28. XOR

```text
0 ^ 0 = 0
0 ^ 1 = 1
1 ^ 0 = 1
1 ^ 1 = 0
```

用途：

- Toggle bit
- 比較差異
- parity

---

# 29. NOT

```c
~x
```

逐 bit 反轉。

注意 integer promotion。

例如：

```c
uint8_t x = 0x0FU;
uint8_t y = ~x;
```

`x` 先 promotion 成 `int`，`~x` 也是 `int`，最後再截斷給 `uint8_t`。

結果是：

```text
0xF0
```

但要理解中間型別。

---

# 30. Set Bit

```c
x |= (1U << n);
```

Macro：

```c
#define SET_BIT(x, n) \
    ((x) |= (1U << (n)))
```

---

# 31. Clear Bit

```c
x &= ~(1U << n);
```

Macro：

```c
#define CLEAR_BIT(x, n) \
    ((x) &= ~(1U << (n)))
```

---

# 32. Toggle Bit

```c
x ^= (1U << n);
```

Macro：

```c
#define TOGGLE_BIT(x, n) \
    ((x) ^= (1U << (n)))
```

---

# 33. Read Bit

```c
((x >> n) & 1U)
```

Macro：

```c
#define READ_BIT(x, n) \
    (((x) >> (n)) & 1U)
```

---

# 34. Update Bit

```c
x = (x & ~mask) | (value & mask);
```

適合更新欄位。

---

# 35. Extract Bit Field

假設欄位位於 bit 8~11：

```c
field = (reg >> 8U) & 0xFU;
```

一般化：

```c
#define FIELD_GET(reg, mask, shift) \
    (((reg) & (mask)) >> (shift))
```

---

# 36. Insert Bit Field

```c
reg = (reg & ~mask) |
      ((value << shift) & mask);
```

需檢查 `value` 是否超出欄位。

---

# 37. Swap Odd and Even Bits

32-bit：

```c
#define SWAP_ODD_EVEN_BITS32(x) \
    ((((x) & 0xAAAAAAAAU) >> 1U) | \
     (((x) & 0x55555555U) << 1U))
```

原理：

- `0xAAAAAAAA` 取奇數位置 bit。
- 右移一位。
- `0x55555555` 取偶數位置 bit。
- 左移一位。
- OR 合併。

---

# 38. Left Shift

```c
x << n
```

概念上乘以 `2^n`，但只有在結果可表示且規則允許時成立。

---

## 38.1 Shift Count UB

若：

```text
n < 0
或
n >= operand bit width
```

屬於 Undefined Behavior。

---

## 38.2 Signed Left Shift 風險

對 signed 值左移可能 UB。

Embedded bit operation 建議使用 unsigned。

---

# 39. Right Shift

---

## 39.1 Unsigned Right Shift

補 0：

```text
logical shift
```

---

## 39.2 Signed Negative Right Shift

結果 implementation-defined。

不要用 signed negative right shift 假設 arithmetic shift。

---

# 40. Rotate 不等於 Shift

Rotate 會把移出的 bit 放回另一端。

C 標準早期沒有通用 rotate operator。

手動實作要避免 shift count 等於 width。

安全概念：

```c
uint32_t rotl32(uint32_t x, unsigned int n)
{
    n &= 31U;
    return (x << n) | (x >> ((32U - n) & 31U));
}
```

---

# 41. Bit Mask 與 Literal Width

錯誤風險：

```c
1 << 31
```

`1` 是 signed `int`。

更好：

```c
UINT32_C(1) << 31
```

`UINT32_C` 由 `<stdint.h>` 提供，避免假設 `unsigned int` 至少有 32 bits。

若需要 64-bit：

```c
UINT64_C(1) << 40
```

---

# 42. Operator 與 MMIO

```c
REG |= MASK;
```

是 Read-Modify-Write：

```text
Read REG
OR MASK
Write REG
```

對 peripheral register 可能危險。

---

## 42.1 W1C Register

若某些 bit 是 Write-One-to-Clear：

```c
REG |= MASK;
```

可能意外清除其他 status bit。

應依 datasheet 使用：

```c
REG = MASK;
```

或專用 clear register。

---

# 43. Logical 與 Bitwise 不可混淆

```c
if (flags & READY_MASK)
```

檢查 bit。

```c
if (flags && READY_MASK)
```

只檢查兩者是否非零。

---

## 43.1 範例

```c
flags = 0x02;
READY_MASK = 0x01;
```

```c
flags & READY_MASK
```

結果 0。

```c
flags && READY_MASK
```

結果 1。

---

# 44. Equality 與 Bit Test

```c
if ((status & MASK) == MASK)
```

表示所有 mask bit 都設置。

```c
if ((status & MASK) != 0U)
```

表示至少一個 mask bit 設置。

---

# 45. `%` Operator

Modulo 只適用 integer。

```c
a % b
```

若 `b == 0`，Undefined Behavior。

---

## 45.1 Negative Operand

C99 之後 integer division toward zero。

Remainder 符號與 dividend 相關。

不要把 `%` 無條件當數學模數。

---

# 46. Division

```c
5 / 2
```

若 operand 都是 integer：

```text
結果 2
```

不是 2.5。

---

## 46.1 Division by Zero

```c
x / 0
```

Undefined Behavior。

---

## 46.2 `INT_MIN / -1`

若結果不可表示，也可能 UB。

---

# 47. Conditional Operator

```c
condition ? a : b
```

只會求值被選中的 operand。

---

## 47.1 型別轉換

`a`、`b` 仍需依規則決定共同型別。

例如：

```c
int x = condition ? -1 : 1U;
```

此例的結果型別是 `unsigned int`。

---

# 48. Comma Operator

```c
a = 1, b = 2;
```

真正的 comma operator 會先求值左側，再求值右側。

但 function argument 分隔符不是 comma operator。

---

# 49. `sizeof` 與 Side Effect

```c
int x = 5;
size_t n = sizeof(x++);
```

一般情況：

```text
x 仍是 5
```

因為 operand 不求值。

VLA 相關例外需另外理解。

---

# 50. Cast

```c
(uint8_t)value
```

Cast 只改變 expression type / conversion。

它不會自動保證：

- Range 安全
- Alignment 正確
- Pointer 合法
- Aliasing 合法

---

# 51. Cast 不是修 Bug 的工具

錯誤：

```c
memcpy(dst, src, (size_t)length);
```

若 `length` 可能是 -1，cast 只是把 bug 隱藏成巨大 size。

正確：

```c
if (length < 0) {
    return ERROR;
}
```

再 cast。

---

# 52. Constant Expression

某些語境需要 compile-time integer constant expression：

- Array size in certain contexts
- Case label
- Enum value
- Bit-field width

C 的 `const int` 不一定等價於 C++ compile-time constant。

---

# 53. Sequence Point 舊術語

舊版 C 常用 sequence point 描述順序。

C11 之後更精確地使用：

- Sequenced before
- Sequenced after
- Unsequenced
- Indeterminately sequenced

面試若提 sequence point，要能對應到 sequencing 概念。

---

# 54. Function Argument Evaluation Order

```c
foo(i++, i++);
```

C 不保證 argument 誰先求值。

若同一 object 多次未排序修改，可能 UB。

不要依賴左到右。

---

# 55. `printf()` Evaluation Trap

```c
printf("%d %d\n", x++, ++x);
```

不是固定的 `5 7`。

正確答案：

```text
Undefined Behavior
```

---

# 56. Macro 與 Operator Precedence

錯誤：

```c
#define SQUARE(x) x * x
```

```c
SQUARE(a + b)
```

展開：

```c
a + b * a + b
```

正確：

```c
#define SQUARE(x) ((x) * (x))
```

---

# 57. Macro Multiple Evaluation

即使加括號：

```c
#define SQUARE(x) ((x) * (x))
```

呼叫：

```c
SQUARE(i++)
```

會展開：

```c
((i++) * (i++))
```

在 C17 中，兩個 `i++` 彼此 unsequenced，因此行為是 Undefined Behavior。

Macro 參數若可能有 side effect，不應多次求值。

---

# 58. Inline Function

更安全：

```c
static inline int square_int(int x)
{
    return x * x;
}
```

參數只求值一次。

---

# 59. Multi-statement Macro

錯誤：

```c
#define INC(x) x *= 2; x += 1
```

搭配：

```c
for (...)
    INC(j);
```

展開後只有第一句在 loop 中。

---

## 59.1 安全形式

```c
#define INC(x)          \
    do {                \
        (x) *= 2;       \
        (x) += 1;       \
    } while (0)
```

---

# 60. 使用者重建題：Multi-line Macro

```c
#define INC(x) x *= 2; x += 1

for (i = 0, j = 1; i < 5; ++i)
    INC(j);
```

展開：

```c
for (i = 0, j = 1; i < 5; ++i)
    j *= 2;

j += 1;
```

`j`：

```text
1 → 2 → 4 → 8 → 16 → 32
最後 +1
```

答案：

```text
33
```

---

# 61. `do { } while (0)` 為什麼有效？

它讓 Macro 在語法上像單一 statement。

可安全使用：

```c
if (condition)
    INC(x);
else
    handle();
```

結尾 semicolon 由 caller 提供。

---

# 62. Expression 到 CPU

```c
x += y * 2U;
```

Compiler 可能生成：

```text
Load y
Shift left 1 或 Multiply 2
Load x
Add
Store x
```

但實際 instruction 取決於：

- Optimization
- Register allocation
- Constant folding
- Target ISA

---

# 63. Compiler Optimization 與 UB

```c
if (x + 1 > x) {
    ...
}
```

對 signed `int`，Compiler 可基於「overflow 不發生」假設條件永遠真。

若你希望 modulo wrap，應使用 unsigned。

---

# 64. Embedded Timeout Counter

錯誤：

```c
if (now > start + timeout)
```

`start + timeout` 可能 wrap。

常見 unsigned wrap-safe pattern：

```c
if ((uint32_t)(now - start) >= timeout) {
    ...
}
```

前提：

- Counter 使用 unsigned。
- Timeout 小於 counter modulus 的適當範圍。
- 整體設計符合平台 timer 規則。

---

# 65. Security Case：Length Overflow

```c
uint32_t total = header_len + payload_len;
if (total <= buffer_size) {
    memcpy(buffer, input, total);
}
```

若加法 wrap：

```text
total 變小
check 通過
實際資料更大
```

安全：

```c
if (payload_len > UINT32_MAX - header_len) {
    return ERROR_OVERFLOW;
}

total = header_len + payload_len;
```

---

# 66. Security Case：Multiplication Overflow

```c
size_t bytes = count * element_size;
void *p = malloc(bytes);
```

若乘法 overflow，配置過小 buffer。

安全：

```c
if (count != 0U &&
    element_size > SIZE_MAX / count) {
    return ERROR_OVERFLOW;
}

bytes = count * element_size;
```

---

# 67. Bit Field 與 Protocol

不要直接把 C bit-field 當 wire format：

```c
struct Header {
    unsigned type : 3;
    unsigned flags : 5;
};
```

原因：

- Bit ordering implementation-defined。
- Padding 可能不同。
- ABI 不同。
- Endian 問題。

Protocol 應用 mask / shift 明確序列化。

---

# 68. Integer Constant Macro

使用 `<stdint.h>` 提供：

```c
UINT32_C(1)
UINT64_C(1)
INT32_C(100)
```

避免 literal type 在不同 data model 上不一致。

---

# 69. 常見誤解

## 誤解 1：Unsigned 不會 overflow

會 wrap，只是定義良好。

## 誤解 2：Precedence 決定 execution order

錯。

## 誤解 3：`x += y` 永遠等於 `x = x + y`

大致語意接近，但左 operand 求值次數不同。

## 誤解 4：`i = i++` 結果可預測

錯，UB。

## 誤解 5：`volatile` 讓 `counter++` atomic

錯。

## 誤解 6：`1 << 31` 一定得到最高 bit mask

對 signed `int` 有風險。

## 誤解 7：Bitwise `&` 與 Logical `&&` 差不多

完全不同。

## 誤解 8：Cast 可以修正 signed/unsigned bug

Cast 可能只是掩蓋問題。

---

# 70. Embedded Best Practices

- 所有 bit operation 使用 unsigned type。
- 使用固定寬度 mask。
- Shift count 先檢查。
- 不依賴 signed overflow。
- External length 先做負值檢查。
- Addition / multiplication 先做 overflow check。
- 避免 signed / unsigned 隱式比較。
- Macro 參數加括號。
- Multi-statement Macro 使用 `do { } while (0)`。
- Side-effect argument 不傳入會多次求值的 Macro。
- MMIO register 不隨意使用 RMW。
- W1C / RC / WO bit 必須依 datasheet 操作。
- 開啟 `-Wconversion`、`-Wsign-conversion`、`-Wparentheses`。
- 對 timeout wraparound 使用明確 unsigned 差值模式。
- Protocol bit field 使用 mask / shift，而不是直接傳 C bit-field layout。

---

# 71. Interview Questions

## Q1：Integer Promotion 是什麼？

小於 `int` rank 的整數型別，在許多 expression 中先轉為 `int` 或 `unsigned int`。

## Q2：Signed Overflow 與 Unsigned Overflow 差異？

Unsigned 依 modulo wrap；signed overflow 是 UB。

## Q3：為什麼 `-1 < 1U` 是 false？

`-1` 被轉成 unsigned，變成極大值。

## Q4：Precedence 與 Evaluation Order 差異？

Precedence 決定 expression grouping；evaluation order 決定實際求值順序，兩者不同。

## Q5：`x++` 與 `++x` 差異？

Post-increment 產生舊 value 後遞增；pre-increment 先遞增再產生新 value。

## Q6：`i = i++` 為什麼錯？

同一 scalar object 的修改未被正確排序，屬於 UB。

## Q7：`&` 與 `&&` 差異？

`&` 是 bitwise AND；`&&` 是 logical AND 且 short-circuit。

## Q8：為什麼 `1U << n` 比 `1 << n` 安全？

避免 signed `int` 的 sign bit 與 overflow 語意風險。

## Q9：Compound Assignment 有什麼特別？

左 operand 通常只求值一次，並包含對左型別的轉換。

## Q10：Multi-statement Macro 為什麼用 `do { } while (0)`？

讓它在語法上像單一 statement，可安全搭配 `if/else`。

---

# 72. Exercises

## Easy

### E1

計算：

```c
uint8_t a = 250U;
uint8_t b = 10U;
uint8_t c = a + b;
```

### E2

判斷：

```c
if (-1)
```

是否進入 branch。

### E3

寫出：

- Set bit
- Clear bit
- Toggle bit
- Read bit

Macro。

---

## Medium

### M1

分析：

```c
int a = -2;
unsigned int b = 1U;

printf("%d\n", a < b);
```

### M2

分析：

```c
#include <inttypes.h>

uint32_t x = 0x80000000U;
printf("%" PRIu32 "\n", (uint32_t)(x >> 31U));
```

### M3

為以下 code 加入 overflow check：

```c
size_t bytes = count * element_size;
```

---

## Hard

### H1

分析：

```c
uint32_t now;
uint32_t start;
uint32_t timeout;
```

設計可處理 timer wraparound 的 timeout 判斷。

### H2

某 peripheral status register 為 W1C。

分析：

```c
STATUS |= ERROR_MASK;
```

可能造成什麼問題？

### H3

重寫以下 Macro，避免 multiple evaluation：

```c
#define MAX(a, b) ((a) > (b) ? (a) : (b))
```

討論 `_Generic`、inline function 或 GCC extension 的取捨。

---

## Interview Challenge

### I1

> `printf("%d %d", i++, ++i);` 為什麼不能回答 `5 7`？

### I2

> `uint8_t` 相加為什麼會先變成 `int`？

### I3

> 為什麼 signed integer overflow 可能造成安全漏洞？

### I4

> `volatile uint32_t counter; counter++;` 是否 thread-safe？

---

# 73. Review Checklist

- [ ] 我理解 integer rank。
- [ ] 我理解 integer promotion。
- [ ] 我能分析 usual arithmetic conversions。
- [ ] 我知道 signed overflow 是 UB。
- [ ] 我知道 unsigned wrap 定義良好但不一定安全。
- [ ] 我能辨識 narrowing conversion。
- [ ] 我能區分 precedence 與 evaluation order。
- [ ] 我理解 sequencing。
- [ ] 我能辨識 `i = i++` 類 UB。
- [ ] 我會使用 short-circuit。
- [ ] 我能安全撰寫 bit mask。
- [ ] 我知道 shift count 與 signed shift 風險。
- [ ] 我能正確處理 timeout wrap。
- [ ] 我會檢查 addition / multiplication overflow。
- [ ] 我知道 MMIO RMW 與 W1C 風險。
- [ ] 我能安全設計 Macro。

---

# 74. Summary

本章最重要的觀念是：

> **C expression 的結果，不只取決於數學公式，也取決於型別轉換、求值規則與 Undefined Behavior。**

一個簡單 expression：

```c
a + b
```

背後可能包含：

```text
Integer Promotion
→ Signed / Unsigned Conversion
→ Common Type Selection
→ Arithmetic
→ Overflow Rule
→ Narrowing Assignment
```

一個簡單條件：

```c
if (a < b)
```

也可能因型別轉換與直覺不同。

一個簡單 bit operation：

```c
reg |= mask;
```

在 MMIO 上可能變成危險的 Read-Modify-Write。

因此 Tier-1 Embedded Engineer 必須同時思考：

```text
Language semantics
Compiler transformation
CPU instruction
Hardware register behavior
Concurrency
Security
```

下一章將進入：

> **Control Flow：`if`、`switch`、loop、function return 與 error path，如何影響程式正確性與可維護性？**

---

# Further Reading

- Integer conversion rank
- Usual arithmetic conversions
- Sequence and side effects
- Bitwise operation
- Signed overflow
- Compiler optimization and UB
- MISRA essential type model
- Secure integer coding
- MMIO register semantics
- Timer wraparound arithmetic
