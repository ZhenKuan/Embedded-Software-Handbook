---
title: "聯發科 C/C++ 線上測驗練習題整理"
subtitle: "2026-07-11 Practice Set"
book: "Embedded Software Engineer Handbook"
location: "exercises/interview/"
status: "Draft for Review"
language: "zh-TW"
---

# 聯發科 C/C++ 線上測驗練習題整理

> 本文件依照 2026-07-11 實際練習時提供的截圖與口述題目重建。  
> 部分題目原始畫面不完整，因此程式碼已做格式正規化；它不是聯發科官方題庫，也不應被視為官方答案。

---

## 使用方式

建議先只做「題目區」，完成後再看「答案與解析」。

題目涵蓋：

- Undefined Behavior
- Operator Precedence
- Pointer / Array
- String / Memory API
- Macro
- Bit Manipulation
- Static Variable
- Struct / Union / Endianness
- C++ Template / Inheritance / Virtual Function
- STL
- Basic Algorithm

---

# Part A — C 語言基礎與陷阱

## Q1. 未定義行為：同一個完整運算式中多次修改

```c
#include <stdio.h>

int main(void)
{
    int x = 5;

    printf("%d %d\n", x++, ++x);
    return 0;
}
```

請問輸出為何？

A. `5 7`  
B. `6 6`  
C. `7 7`  
D. Undefined Behavior

---

## Q2. Preprocessor 條件編譯

```c
#define N 1

#if N
int enabled = 1;
#else
int enabled = 0;
#endif
```

請問 `enabled` 的值為何？

延伸題：以下寫法是否可行？

```c
int n = 1;

#if n
int enabled = 1;
#endif
```

---

## Q3. `strlen()` 與 `sizeof()`

```c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char str[20] = "acder";

    printf("%zu\n", strlen(str));
    printf("%zu\n", sizeof(str));
    printf("%zu\n", sizeof(str[0]));

    return 0;
}
```

請寫出三行輸出。

---

## Q4. `argv` 的型別

```c
int main(int argc, char *argv[])
{
    f(argv);
}
```

請回答：

1. `argv` 在 `main()` 參數中等價於什麼型別？
2. `argv[0]`、`argv[1]`、`argv[1][0]` 分別是什麼型別？
3. `f()` 的參數至少可以如何宣告？

---

## Q5. 真值與 Macro

假設：

```c
#define NULL_VALUE 0
#define TRUE_VALUE 1
#define FALSE_VALUE (-1)
```

判斷：

```c
if (NULL_VALUE)
    puts("null");
else if (FALSE_VALUE)
    puts("false");
else
    puts("true");
```

請問輸出為何？為什麼？

延伸題：若原題真的寫成：

```c
puts(FALSE_VALUE);
```

會有什麼問題？

---

## Q6. Assignment 與 Logical OR 的優先順序

```c
#include <stdio.h>

int main(void)
{
    int c = 0;

    if (c = 0 || c == 0)
        printf("1\n");

    printf("%d\n", c);
    return 0;
}
```

請問輸出為何？最後 `c` 的值是多少？

---

## Q7. 階乘函式

請補完：

```c
int factorial(int n)
{
    int ret = 1;

    while (n > 1)
        ret *= ______;

    return ret;
}
```

要求把乘法與遞減合併成一句。

---

## Q8. Assignment Chaining 與型別轉換

假設：

```c
int i;
double d;
```

分別執行：

```c
d = i = 3.5;
```

以及：

```c
i = d = 3.5;
```

請問每一種情況下 `i` 與 `d` 的值。

---

# Part B — Pointer、Array 與 Memory

## Q9. 多維陣列與 Pointer Arithmetic

請將：

```c
a[i][j][k]
```

改寫成純 pointer arithmetic。

延伸題：若宣告為：

```c
int a[5][2][1];
```

以下存取是否合法？

```c
a[5][2][1]
```

---

## Q10. Bit Toggle Macro

請寫出一個 macro，將變數 `x` 的第 `n` 個 bit 反轉。

範例：

```c
unsigned int x = 0x0AU;
TOGGLE_BIT(x, 1);
```

---

## Q11. 交換所有奇偶位元

請寫一個 32-bit macro，交換：

```text
bit0 ↔ bit1
bit2 ↔ bit3
bit4 ↔ bit5
...
bit30 ↔ bit31
```

例如：

```text
0b00001010 → 0b00000101
```

---

## Q12. `strncpy()`、`memcpy()`、`strlen()`

```c
#include <stdio.h>
#include <string.h>

char src[] = "Hello World";
char dst[20];

int main(void)
{
    strncpy(dst, src, sizeof(dst));
    printf("%zu\n", strlen(dst));

    memcpy(dst, src, 5);
    printf("%zu\n", strlen(dst));

    strncpy(dst, src, 5);
    printf("%zu\n", strlen(dst));

    return 0;
}
```

請問三次輸出各是多少？

並說明：

- `strncpy()` 何時會補 `'\0'`？
- `memcpy()` 是否會自動補 `'\0'`？
- 為什麼本題後兩次仍可得到相同長度？

---

## Q13. Static Local Variable

```c
int func(int a, int *b)
{
    static int c = 0;

    a += *b;
    *b += a;
    c += a + *b;

    return c;
}

int main(void)
{
    int x = 5;
    int y = 7;
    int z;
    int sum;

    x = func(x, &y);
    z = func(x, &y);

    sum = x + y + z;

    return 0;
}
```

請問最後：

```text
x = ?
y = ?
z = ?
sum = ?
```

---

## Q14. 多行 Macro 與 `for`

```c
#include <stdio.h>

#define INC(x) x *= 2; x += 1

int main(void)
{
    int i;
    int j;

    for (i = 0, j = 1; i < 5; ++i)
        INC(j);

    printf("%d\n", j);
    return 0;
}
```

請問輸出為何？

> 注意：請先做純文字 Macro 展開，不要自行補 `{}`。

延伸題：應如何安全地重寫這個多行 Macro？

---

## Q15. Non-void Function 未回傳值

```c
#include <stdio.h>

int var;

int bar(int var)
{
    var += 1;
    return var * var;
}

int foo(void)
{
    var += bar(++var);
}

int main(void)
{
    printf("Result %d\n", foo());
    return 0;
}
```

請問是否有固定輸出？

請至少指出一個語言層級問題。

---

## Q16. Struct / Union / Little Endian

假設：

```c
#include <stdint.h>

struct Pair {
    uint32_t a;
    uint32_t b;
};

union Name {
    struct Pair x;
    char y[8];
};
```

若：

```c
union Name name = { .y = "12345678" };
```

在 Little Endian、`uint32_t` 為 4 bytes 的系統中：

```text
name.x.a = ?
name.x.b = ?
```

請用十六進位表示。

---

## Q17. Array of Structs 與反向 Byte Copy

假設 `struct A` 的大小是 16 bytes：

```c
struct A s[2] = {
    {
        .name.y = "12345678",
        .no = 11
    }
};
```

第二個元素 `s[1]` 因 aggregate initialization 被初始化為 0。

接著：

```c
for (int i = 0; i < sizeof(struct A); ++i)
    *(((char *)&s[0]) + i) =
        *(((char *)&s[2]) - i - 1);
```

請問完成後，`s[0]` 中的資料為何？

---

# Part C — C++ 基礎

## Q18. Template Type Deduction

```cpp
template <typename T1, typename T2>
T1 my_add(const T1& a, const T2& b)
{
    return a + b;
}

double result = my_add(1.0, 2);
```

哪一個實例化最接近實際結果？

A.

```cpp
int my_add(const int&, const int&);
```

B.

```cpp
double my_add(const double&, const double&);
```

C.

```cpp
int my_add(const int&, const double&);
```

D.

```cpp
double my_add(const double&, const int&);
```

---

## Q19. `std::vector` 與 `std::list`

判斷正誤：

> `std::vector` 的元素位於連續記憶體，而 `std::list` 的節點通常不在連續記憶體。

A. True  
B. False

延伸題：Random Access 與中間插入／刪除的時間複雜度各為何？

---

## Q20. Downcast

```cpp
class Person {
public:
    virtual ~Person() = default;
};

class Student : public Person {
public:
    int No;
};

void setNo(Person *pp)
{
    __________________ = 1;
}
```

若可以確定 `pp` 實際上指向 `Student`，請填入一個 C++ 寫法。

並說明：

- `static_cast`
- `dynamic_cast`

各適合什麼情況。

---

## Q21. Virtual Function 與 Default Argument

```cpp
#include <cstdio>

class A
{
public:
    virtual void func(int val = 1)
    {
        std::printf("A: %d\n", val);
    }

    virtual void test()
    {
        func();
    }
};

class B : public A
{
public:
    void func(int val = 0) override
    {
        std::printf("B: %d\n", val);
    }
};

int main()
{
    B *p = new B;
    p->test();
    delete p;
}
```

請問輸出為何？

請分別說明：

- Default argument 何時決定？
- Virtual dispatch 何時決定？

---

# Part D — Coding Problems

## Q22. Prefix Filter

第一個輸入字串為 prefix，後續每個字串讀到 EOF。

請刪除所有「以 prefix 開頭」的字串，只輸出其餘字串。

範例輸入：

```text
aa
aaaabbbbbb
aabcdddddd
zabcd
aaghhh
abcdefg
xyzabc
```

預期輸出：

```text
zabcd
abcdefg
xyzabc
```

要求：

- C 語言
- 可使用 `strncmp()`
- 注意輸入長度
- 時間複雜度說明

---

## Q23. Maximum Subarray Sum

輸入：

```text
6
2 3 -8 1 2 3
```

請找出最大連續子陣列和。

預期輸出：

```text
6
```

要求：

- C 語言
- 時間複雜度 `O(n)`
- 空間複雜度 `O(1)`

---

# 答案與解析

---

## A1. Undefined Behavior

答案：

```text
D. Undefined Behavior
```

原因是：

```c
x++
++x
```

在同一個完整運算式中對 `x` 進行多次未明確排序的修改。

不能把它固定推導為：

```text
5 7
```

即使某次編譯看起來輸出 `5 7`，也不代表程式正確。

安全寫法：

```c
printf("%d ", x++);
printf("%d\n", ++x);
```

---

## A2. Preprocessor

```c
#define N 1
```

所以：

```c
#if N
```

等同：

```c
#if 1
```

`enabled == 1`。

以下寫法不能用 runtime variable 控制：

```c
int n = 1;

#if n
```

Preprocessor 發生在編譯前；一般變數在程式執行時才存在。

未定義的 identifier 出現在 `#if` 中時，前處理器會把它視為 0，因此這段通常不會如使用者直覺運作。

---

## A3. `strlen()` 與 `sizeof()`

輸出：

```text
5
20
1
```

原因：

- `strlen(str)`：計算第一個 `'\0'` 前的字元數。
- `sizeof(str)`：整個 array 的容量。
- `sizeof(str[0])`：一個 `char` 的大小，定義為 1 byte。

---

## A4. `argv`

在 function parameter 中：

```c
char *argv[]
```

調整為：

```c
char **argv
```

型別：

```text
argv       → char **
argv[0]    → char *
argv[1]    → char *
argv[1][0] → char
```

可宣告：

```c
void f(char **argv);
```

或：

```c
void f(char *argv[]);
```

兩者在 function parameter context 中等價。

---

## A5. 真值

輸出：

```text
false
```

因為 C 中：

```text
0     → false
非 0  → true
```

`-1` 仍然是真。

如果寫：

```c
puts(FALSE_VALUE);
```

Macro 展開後：

```c
puts(-1);
```

但 `puts()` 需要：

```c
const char *
```

傳入無效 pointer value，至少會有型別診斷；若仍執行並嘗試解參考，行為未定義，常見結果是 crash。

---

## A6. Assignment 與 `||`

運算子優先順序使其解析為：

```c
c = (0 || (c == 0));
```

初始：

```text
c = 0
```

所以：

```text
c == 0 → 1
0 || 1 → 1
c = 1
```

輸出：

```text
1
1
```

實務上不要在條件中寫難讀的 assignment。

---

## A7. Factorial

答案：

```c
ret *= n--;
```

完整版本：

```c
int factorial(int n)
{
    int ret = 1;

    while (n > 1)
        ret *= n--;

    return ret;
}
```

`n--` 先提供舊值，再遞減。

若寫成：

```c
ret *= --n;
```

則會先遞減，造成少乘原始 `n`。

---

## A8. Assignment Chaining

Assignment 由右向左結合。

### `d = i = 3.5;`

```text
i = 3       // double → int，截去小數
d = 3.0     // i 再轉成 double
```

### `i = d = 3.5;`

```text
d = 3.5
i = 3
```

---

## A9. 多維陣列

```c
a[i][j][k]
```

等價於：

```c
*(*(*(a + i) + j) + k)
```

對：

```c
int a[5][2][1];
```

合法索引：

```text
第一維：0..4
第二維：0..1
第三維：0
```

所以：

```c
a[5][2][1]
```

三維都越界，屬於 Undefined Behavior。

---

## A10. Toggle Bit Macro

```c
#define TOGGLE_BIT(x, n) \
    ((x) ^= (1U << (n)))
```

XOR 規則：

```text
bit XOR 1 → 反轉
bit XOR 0 → 保持
```

注意：若 `n` 超過型別寬度，Shift 可能產生 Undefined Behavior。

---

## A11. Swap Odd and Even Bits

```c
#define SWAP_ODD_EVEN_BITS32(x) \
    ((((x) & 0xAAAAAAAAU) >> 1) | \
     (((x) & 0x55555555U) << 1))
```

- `0xAAAAAAAA` 選出奇數編號 bit。
- 右移一格。
- `0x55555555` 選出偶數編號 bit。
- 左移一格。
- 最後 OR 合併。

---

## A12. `strncpy()` / `memcpy()` / `strlen()`

輸出：

```text
11
11
11
```

第一次：

```c
strncpy(dst, src, 20);
```

來源長度 11，且包含 `'\0'` 後仍有空間，因此 `dst` 後續被補 0。

第二次：

```c
memcpy(dst, src, 5);
```

只覆蓋前五個 byte `"Hello"`，後方原本仍是：

```text
" World\0"
```

所以長度仍為 11。

第三次：

```c
strncpy(dst, src, 5);
```

來源長度大於 `n`，不會補 `'\0'`；但本題 `dst[5]` 之後仍保留前面的內容，所以仍遇到原有的 `'\0'`，得到 11。

一般規則：

- `memcpy()` 永遠不負責字串結尾。
- `strncpy()` 在來源長度小於 `n` 時才會以 0 補滿剩餘空間。
- 若來源長度大於或等於 `n`，目的區不保證有 `'\0'`。

---

## A13. Static Local Variable

第一次：

```text
a = 5 + 7 = 12
y = 7 + 12 = 19
c = 0 + 12 + 19 = 31
x = 31
```

第二次：

```text
a = 31 + 19 = 50
y = 19 + 50 = 69
c = 31 + 50 + 69 = 150
z = 150
```

最後：

```text
x   = 31
y   = 69
z   = 150
sum = 250
```

`static int c` 只初始化一次，會保留前一次呼叫後的值。

---

## A14. 多行 Macro

原始 Macro：

```c
#define INC(x) x *= 2; x += 1
```

展開：

```c
for (i = 0, j = 1; i < 5; ++i)
    j *= 2;

j += 1;
```

只有第一個 statement 屬於 `for` body。

計算：

```text
1 → 2 → 4 → 8 → 16 → 32
最後再 +1
```

正確輸出：

```text
33
```

安全寫法：

```c
#define INC(x)              \
    do {                    \
        (x) *= 2;           \
        (x) += 1;           \
    } while (0)
```

> 這題先前練習時很容易被錯算成 63；正確答案是 33。

---

## A15. Non-void Function

沒有固定輸出。

最明顯的問題：

```c
int foo(void)
```

卻沒有 `return`，而 caller 還使用它的回傳值：

```c
printf("%d", foo());
```

這會造成 Undefined Behavior。

此外，在 C 語言中：

```c
var += bar(++var);
```

同一個 full expression 對 `var` 的讀取／修改順序也存在嚴重 sequencing 問題，不能以直覺固定算成 5。

安全改寫應拆開：

```c
int foo(void)
{
    int rhs;

    ++var;
    rhs = bar(var);
    var += rhs;

    return var;
}
```

---

## A16. Union 與 Little Endian

ASCII：

```text
'1' = 0x31
'2' = 0x32
'3' = 0x33
'4' = 0x34
'5' = 0x35
'6' = 0x36
'7' = 0x37
'8' = 0x38
```

Little Endian：

```text
name.x.a = 0x34333231
name.x.b = 0x38373635
```

注意：透過 union 讀取非最後寫入 member 的語言細節在 C 與 C++ 有差異；面試題通常是在考 storage overlap 與 byte order。

---

## A17. 反向 Byte Copy

`s[1]` 全部為 0。

`&s[2]` 是 one-past-the-end pointer；減去 1 byte 後開始指向 `s[1]` 最後一個 byte。

Loop 會把 `s[1]` 的 16 個 0 反向複製到 `s[0]`。

完成後：

```text
s[0] 的 16 bytes 全為 0
```

因此其中的整數欄位也都是 0。

---

## A18. Template Type Deduction

答案：

```text
D
```

因為：

```text
T1 = double
T2 = int
Return type = T1 = double
```

實例化接近：

```cpp
double my_add(const double&, const int&);
```

---

## A19. `vector` 與 `list`

答案：

```text
A. True
```

典型複雜度：

| 操作 | `vector` | `list` |
|---|---:|---:|
| Random access | O(1) | O(n) |
| 已知 iterator 的插入／刪除 | 中間通常 O(n) | O(1) |
| 記憶體 | 連續 | 節點分散 |

`list` 的 O(1) 插入／刪除前提是已經持有正確 iterator；尋找位置仍可能是 O(n)。

---

## A20. Downcast

若 invariant 保證 `pp` 指向 `Student`：

```cpp
static_cast<Student *>(pp)->No = 1;
```

若 base class 是 polymorphic，且需要 runtime 檢查：

```cpp
if (Student *student = dynamic_cast<Student *>(pp)) {
    student->No = 1;
}
```

差異：

- `static_cast`：無 runtime type check；使用者必須保證型別正確。
- `dynamic_cast`：需要 polymorphic base，執行期檢查；pointer 失敗回傳 `nullptr`。

---

## A21. Virtual Function 與 Default Argument

輸出：

```text
B: 1
```

流程：

1. `p->test()` 呼叫 `A::test()`，因為 `B` 沒 override `test()`。
2. `A::test()` 中的 `func()` 在編譯時使用 `A::func` 宣告的 default argument `1`。
3. `func` 是 virtual，runtime dispatch 到 `B::func`。
4. 因此實際呼叫是概念上的：

```cpp
B::func(1);
```

核心口訣：

```text
Default argument → compile time
Virtual dispatch → runtime
```

---

## A22. Prefix Filter

```c
#include <stdio.h>
#include <string.h>

int main(void)
{
    char prefix[101];
    char text[101];
    size_t prefix_len;

    if (scanf("%100s", prefix) != 1)
        return 1;

    prefix_len = strlen(prefix);

    while (scanf("%100s", text) == 1) {
        if (strncmp(text, prefix, prefix_len) != 0)
            printf("%s\n", text);
    }

    return 0;
}
```

若有 `N` 個字串、prefix 長度為 `M`：

```text
時間複雜度：O(N × M)
額外空間：O(1)，不含輸入 buffer
```

---

## A23. Maximum Subarray Sum

Kadane's Algorithm：

```c
#include <stdio.h>

int main(void)
{
    int n;
    int value;
    int current;
    int best;

    if (scanf("%d", &n) != 1 || n <= 0)
        return 1;

    if (scanf("%d", &value) != 1)
        return 1;

    current = value;
    best = value;

    for (int i = 1; i < n; ++i) {
        if (scanf("%d", &value) != 1)
            return 1;

        if (current < 0)
            current = value;
        else
            current += value;

        if (current > best)
            best = current;
    }

    printf("%d\n", best);
    return 0;
}
```

核心轉移：

```text
current = max(value, current + value)
best    = max(best, current)
```

複雜度：

```text
時間：O(n)
空間：O(1)
```

---

# Concepts Mapping

| 題目 | 主要概念 | 建議放入後續章節 |
|---|---|---|
| Q1 | Sequencing / UB | Volume 02 / Undefined Behavior |
| Q2 | Preprocessor | Volume 02 / Preprocessor |
| Q3 | Array / String | Volume 02 / Array and String |
| Q4 | Pointer Decay | Volume 03 / Pointer |
| Q5-Q6 | Truth / Precedence | Volume 02 / Operators |
| Q7-Q8 | Operator / Conversion | Volume 02 |
| Q9 | Multi-dimensional Array | Volume 03 |
| Q10-Q11 | Bit Manipulation / Macro | Volume 02 / Volume 04 |
| Q12 | String / Memory API | Volume 02 / Volume 03 |
| Q13 | Static Storage Duration | Volume 02 |
| Q14 | Macro Expansion | Volume 02 |
| Q15 | Return / UB / Sequencing | Volume 02 |
| Q16-Q17 | Union / Endian / Layout | Volume 03 |
| Q18-Q21 | C++ | Volume 05 |
| Q22-Q23 | Coding / Algorithm | Volume 07 |

---

# Self-review Checklist

- [ ] 我能區分 `=` 與 `==`。
- [ ] 我知道 C 中只有 0 是 false。
- [ ] 我能辨識同一 expression 多次修改變數的 UB。
- [ ] 我理解 array-to-pointer decay。
- [ ] 我能把 `a[i][j][k]` 改寫成 pointer arithmetic。
- [ ] 我理解 `strlen()`、`sizeof()`、`memcpy()`、`strncpy()`。
- [ ] 我會安全撰寫多行 Macro。
- [ ] 我理解 static local variable 的 lifetime。
- [ ] 我能分析 Little Endian byte layout。
- [ ] 我理解 C++ template deduction。
- [ ] 我知道 default argument 與 virtual dispatch 的決定時機。
- [ ] 我能寫 Prefix Filter 與 Kadane Algorithm。
