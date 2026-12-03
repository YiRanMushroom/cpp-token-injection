> Frozen Chinese original (up to 2026-12-03). The maintained version is the English file of the same name without .zh.
# GCC Token Injection 实验项目说明

状态：M0 完成，M1 进行中
日期：2026-11-30

> **目标变更（2026-11-30）**：规范目标从 P3294R2 改为 P4380R1 "Token Sequence Injection"。

## 1. 这个项目是什么

在 GCC trunk 的 fork 上实现 P4380R1 "Token Sequence Injection"：token sequence 的直接注入（字面量、`token` / `token_sequence` 类型、插值、库 API、`queue_injection`、注解 hook、声明克隆）和 token sequence 宏（原始 token 宏 `name!(...)`、`expr.name!(...)`，以及 `macro_expr` 表达式宏；宏的设计偏离论文，见第 3.2 节），并在其上保留两个本项目自己的扩展：token 反射和 `class(metafn)` 类变换。

这是高度实验性的项目。优先级从高到低：

1. 尽快开工，尽快看到功能跑起来。
2. 验证设计是否可行，积累"论文哪里没说清"的记录。
3. 实现的严谨性。不严谨、甚至少量内存问题在早期可以接受，记录下来，之后由 subagent 专门修复。

不以合入 GCC 上游为目标。

## 2. 规范来源与现状

- 论文：P3294R2，2024-10-15，作者 Andrei Alexandrescu、Barry Revzin、Daveed Vandevoorde。
  https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2024/p3294r2.html
- WG21 tracker：https://github.com/cplusplus/papers/issues/1946
  目标 C++29，停留在 SG7，2026 年 5 月被标为 needs-revision。R2 之后 tracker 上没有新修订。
- 论文原文的引入符是 `^{`。P2996 把反射运算符改为 `^^` 之后，本项目统一用 `^^{`。
- 参考实现：EDG（Compiler Explorer 上可用，interpolator 拼写与论文不同）；bloomberg/clang-p2996 PR #359（第三方，未合并，Apache 2.0 with LLVM exception，只可对照思路，不可拷贝代码）。

- 后继论文：P4380R1 "Token Sequence Injection"，2026-10-22，同一批作者，受众 EWG，自称是 P3294R2 的 follow-up。
  https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p4380r1.html
  论文称全部例子已在 Clang 中实现，Compiler Explorer 上的 "barry prototypes" 编译器可用，可作为行为对照。
- 相邻但不相关：P4395R0 "Reflecting Function Bodies"（2026-10-23，Bloomberg，SG7）走语义路线，`body_of` 返回语句的反射而非 token，不影响本项目。

规范仍会变。本项目以 P4380R1 为固定目标，P3294R2 只作为动机和背景参考。

### 2.1 P4380R1 相对旧计划的变化

以下来自对 P4380R1 引言、§2 开头、§2.2、§2.5、§2.6、§3 开头和 §4 的直接阅读。

| 项目 | 旧计划（按 R2） | P4380R1 |
|---|---|---|
| 字面量 | `^^{ ... }` | 相同 |
| 类型 | `std::meta::info` | 类 `std::meta::token_sequence`，是标量类型 `std::meta::token` 的随机访问 range |
| 插值 | `\(e)`、`\id(...)`、`\tokens(e)` | 只有 `\(e)`，按 `e` 的类型分派；另一种拼写 `${e}`，`e` 是单个标识符时可写 `$e`。论文没有在两种拼写之间定案 |
| `\(e)` 的分派 | 无 | token sequence：原地展开。其他 `info`：一个含义为该反射所指实体的人造 token。`token` / `operators` / `punctuator`：对应的 token。其余：一个含义为该值的 token |
| pack | 无 | `\(e...)` 以逗号分隔展开，`\(e...; sep)` 指定分隔符 |
| 标识符与字符串 | `\id(...)` | `std::meta::id(...)`、`std::meta::str_lit(...)` 返回 token；`tokenize(...)` 把文本 lex 成 sequence；`stringize` 反向 |
| 拼接 | 只能靠 `\tokens` | `+`、`+=`、`list_builder` |
| 遍历 | 不做 | 下标、`subseq`、`size`、`token_kind_of`、`identifier_of`、`operator_of`、`punctuator_of` |
| 注入 | `queue_injection(e)`、`namespace_inject(ns, e)` | `queue_injection(ts)`、`queue_injection(ns, ts)` |
| 隐式注入 | 无 | 注解对象上的 hook：`on_complete(r)`、`on_template_defined(r)`、`inject_members(r)`，写法 `struct [[=Eq]] P { ... };` |
| 宏声明 | 普通 consteval 函数 | `__macro name(params) { ... }`，关键字是论文的占位 |
| 宏调用 | `name!(...)` | `name!(...)`，另可写 `name![...]`、`name!{...}`；运算符宏在调用处不写 `!` |
| 宏参数 | 单个 token sequence | 带类型的参数（实参按表达式解析，宏内是该表达式的反射，表达式身份保留）或 `token_sequence` 参数（原样取 token）；可多参数 |
| 带接收者 | `expr.func!(...)` | 成员宏，显式对象参数 `__macro operator[](this Self&& self, size_t idx)` |
| 表达式查询 | 无 | `type_of`、`source_text_of`、`operands_of`、`macro_expansion_context` 等 |
| 声明克隆 | 无 | `declaration_of(fn, clone_naming)`、`argument_list_for`、`forwarding_call_for` 等 |

本项目自己的扩展在新目标下的位置：

- `__immediately_inject`：作为语法不保留。同一机制用于实现宏，并对用户开放为库函数 `std::meta::immediate_injection(ts)`（第 3.1 节）。
- `expr.func!(...)`：保留。接收者的 token 作为 `receiver` 传给按普通名字查找到的宏（第 3.2 节）。
- 第 3.3 节的四个 `*_of` 函数：论文没有对应物，保留为本项目扩展。
- 第 3.4 节的 `class(metafn) Name { }`：保留，与论文的注解 hook 并存。两者模型不同，hook 是往用户写的类体里追加成员，`class(metafn)` 是由函数重新生成整个类体。

本项目有意与 P4380R1 不一致的地方（用户 2026-11-30 定案，细节和汇总表在第 3.2 节）：

- 论文的整套宏设计不做：`__macro` 声明、带类型的形参、宏模板、显式对象参数的成员宏、运算符宏、对表达式的查询函数。用户的理由：宏应当准确拿到编译器在源码里看到的东西，也就是 token。
- 宏是普通的 consteval 函数，签名固定：`(std::meta::token_sequence receiver, std::meta::token_sequence args) -> std::meta::token_sequence`。
- `name!(...)`：`receiver` 为空，`args` 是括号里的全部 token。编译器不切分实参。
- `expr.name!(...)`、`expr->name!(...)`：`receiver` 是左边的 token。宏按普通名字查找，不看接收者的类型。
- 本项目另加 `std::meta::immediate_injection(ts)`：立刻在触发求值的位置解析 token，调用返回前生效。论文只有排队的 `queue_injection`。
- 需要按类型选择时用表达式宏：在普通函数声明上加 `[[=std::meta::macro_expr(^^impl)]]`，返回类型写 `decltype(auto)`，由普通的函数调用规则选出声明，再求值 `impl(receiver, args)`。

## 3. 语法

本节的 § 号指 P4380R1 的章节，"第 N 节"指本文。

开关：

| 开关 | 内容 | 依赖 |
|---|---|---|
| `-ftoken-injection` | 论文的直接注入部分（3.1） | `-freflection` |
| `-fproc-macro` | 宏：原始 token 宏 `name!(...)`、`expr.name!(...)`，以及 `macro_expr` 表达式宏（3.2） | `-ftoken-injection` |
| `-ftoken-reflections` | 本项目扩展：token 反射（3.3） | `-ftoken-injection` |
| `-fmetaclass` | 本项目扩展：`class(metafn) Name { }`（3.4） | `-freflection` |

P4380R1 是例子论文，没有规范措辞。每条规则后面标出依据：

| 标记 | 含义 |
|---|---|
| 明文 | 论文正文写明 |
| API | 只出现在 §4.1 的 API 列表里（签名加注释） |
| 示例 | 论文没有写成规则，只能从例子看出 |
| 未说明 | 论文没有说。后面跟本项目的默认做法 |
| 偏离 | 本项目有意与论文不同的设计 |

标为"未说明"的默认做法都待用 "barry prototypes" 编译器核对，核对结果记入 `IMPLEMENTATION_NOTES.md`。

### 3.1 直接注入（开关 `-ftoken-injection`，依赖 `-freflection`）

**字面量**

```cpp
#include <meta>
constexpr std::meta::token_sequence t = ^^{ int x = 1; };
```

| 规则 | 依据 |
|---|---|
| 引入符是 `^^{ ... }`，类型是 `std::meta::token_sequence` | 明文 §2 |
| 必须先包含 `<meta>` 才能写字面量 | 明文 §2 |
| 只有花括号必须配对，圆括号和方括号可以不配对 | 明文 §2 |
| 内容只做 lex。写下时不解析、不检查，解析和语义分析全部在注入点进行 | 明文 §2 |
| token 取自预处理之后，不能用 `##` 粘贴 | 明文 §2 |
| 空序列写 `^^{ }` 或 `token_sequence()` | API |
| 相邻的字符串字面量是否在捕获时拼接 | 未说明。默认：捕获时不拼接，各自是一个 token；注入后被解析时按普通规则拼接 |
| 直接注入是否卫生 | 未说明。默认：不卫生，名字在注入点查找 |
| 序列里出现 `#pragma` 产生的 token | 未说明。默认：报错 |

**类型**

| 规则 | 依据 |
|---|---|
| `std::meta::token` 是新的标量类型 | 明文 §2、§4 |
| `std::meta::token_sequence` 是类类型，是 `token` 的随机访问 range，可下标 | 明文 §2、§4 |
| 值语义，每个拷贝互相独立。存储由编译器持有，拷贝、`subseq`、下标、拼接都便宜 | 明文 §2 |
| `data()`、`begin()`、`end()` 返回 `token const*`，即从常量求值看是连续存储 | API；§3.12 用了 `lb[-1]`、`item.end() - 1` |
| 两个 sequence 可用 `==` 比较，sequence 也可与单个 token 比较：`poem[0] == ^^{ if }` | 明文 §2、API |
| 两个 token 何时相等 | 未说明。默认：种类相同且内容相同（标识符比名字，字面量比值，人造 token 比所指实体或值），不比位置和空白。后果：`0x10` 与 `16` 相等，因为 GCC 的数字 token 不保留拼写 |
| token sequence 作模板实参 | 未说明。默认：不支持，报 sorry |

**插值**

只有一个插值符 `\(e)`，括号必需（否则 `\u` 可能开始一个 UCN）。含义按 `e` 的类型依次判断（明文 §2）：

| 顺序 | `e` 的类型 | 结果 |
|---|---|---|
| 1 | 是或可转换为 `token_sequence` | `e` 的 token 原地插入。`list_builder` 靠转换走这一条（示例 §2.1） |
| 2 | 否则，是或可转换为 `info` | 一个人造 token，含义是该反射所指的实体。`\(^^int)` 是类型 `int`，不是关键字 `int`；`\(^^std::vector<int>)` 是一个 token，不是六个 |
| 3 | 否则，是 `token`、`std::meta::operators` 或 `std::meta::punctuator` | 对应的那个 token |
| 4 | 其余 | 一个 token，含义是 `e` 的值。它不是字面量 token |

| 规则 | 依据 |
|---|---|
| 第 2 条的实体 token 可直接出现在这些位置：类型（`\(r) (*f)(...)`）、`.` 之后的成员名（`__lhs.\(s)`）、模板名（`\(tmpl)<Ts...>`）、嵌套名限定的开头（`\(CT)::should_continue`）、表达式、克隆声明的声明符位置（`\(d) { ... }`）。论文从不写 `[:\(r):]` | 示例 §2.1、§2.5、§2.6、§2.7、§3.5 |
| pack：`\(e...)` 逐个插值，以逗号分隔；`\(e...; sep)` 以 `sep` 分隔，`sep` 是任何可插值的值 | 明文 §2；示例 §3.9 |
| 字面量嵌套时，插值属于包含它的最内层字面量，在那个内层字面量被求值时求值 | 明文 §3.10 |
| 非嵌套情形下插值表达式何时解析、何时求值 | 未说明。默认：在字面量处解析，在字面量表达式被求值时求值 |
| 第 4 条接受哪些类型 | 未说明。例子里有整数、`string_view`（§2.2）、`char const*`（§2.3）、`source_location`（§3.2）。默认：先支持整数、`bool`、`string_view`、`char const*`，其余类型用到时再加 |
| 等价拼写 `${e}`，`e` 是任意表达式 | 明文 §4.2 |
| `$e` 只在 `e` 是单个标识符表达式时可用 | 明文 §4.2 |
| `\$e` 表示一个以 `$` 开头的普通标识符，不是插值 | 明文 §4.2 |
| 论文两种拼写都实现了，没有在二者之间定案 | 明文 §4、§4.2。本项目两种都做，`$` 这一组在 M2 的最后 |

**库 API**（按 §4.1 的分组，全部是 `consteval`，在 `<meta>` 的 `std::meta` 内）

Token sequence：

| 名字 | 内容 | 依据 |
|---|---|---|
| `token` | 未指明的标量类型 | API |
| `token_sequence` 构造 | 默认构造；`initializer_list<token>`；`explicit` 的从 `token` 的 range 构造 | API |
| 访问 | `data`、`begin`、`end`、`size`、`empty`、`operator[]`、`front`、`back` | API |
| 切片 | `subseq(pos, n = npos)` | 明文 §2、API |
| 拼接 | `+`、`+=`，右操作数是 sequence 或单个 token；另有 `token + token_sequence`。拼接不发生 token 粘贴 | 明文 §2、API |
| 相等 | `==`，对 sequence 和对单个 token | 明文 §2、API |
| `id(args...) -> token` | 把任意个整数或字符串拼成一个标识符 token，`id("p", 0)` 是 `p0` | 明文 §2.1 |
| `str_lit(args...) -> token` | 把参数拼成一个字符串字面量 token。§2.2 的正文说返回 sequence，签名是 `token`，以签名为准 | 明文 §2.2、API |
| `tokenize(args...) -> token_sequence` | 把参数拼成文本后 lex，`tokenize(v, "ull")` 得到带后缀的字面量 | 明文 §2.3 |
| `stringize(ts) -> char const*`、`stringize(tok)` | 反向转换 | 明文 §2.3 |
| `list_builder` | 构造时给分隔符序列；`+=` 一个 sequence 或 token，空片段跳过；可转换为 `token_sequence` | 明文 §2.1 |

| 规则 | 依据 |
|---|---|
| `id` 的结果不是合法标识符，或与关键字同拼写 | 未说明。默认：报错 |

Token 分类：

| 名字 | 内容 | 依据 |
|---|---|---|
| `token_kind` | `identifier`、`keyword`、`literal`、`punctuator`、`annotation`、`unknown` | API |
| `token_kind_of(tok)` | | API；示例 §3.4、§3.6、§3.12 |
| `identifier_of(tok) -> string_view` | token 必须是标识符 | API |
| `operator_of(tok) -> operators` | token 必须是运算符 | API |
| `punctuator`、`punctuator_of(tok)`、`symbol_of(p) -> string_view` | 枚举项在 §4.1 里省略。§3.12 用到 `left_paren`、`left_square`、`left_brace`、三个 `right_`、`comma`、`colon_colon` | API、示例 |

调试打印：`std::constexpr_print_str(stringize(ts))`，来自 P2758（示例 §2.11）。M1 阶段类型模型还没有落地，用内部内建 `__report_tokens(ts)` 代替，它不属于论文。

**注入**

| 名字 | 内容 | 依据 |
|---|---|---|
| `queue_injection(ts) -> void` | 注入到"当前上下文" | API |
| `queue_injection(ns, ts) -> void` | 注入到 `ns` 指定的 namespace。例子里用 `^^std` 和 `parent_of(tmpl)` | API；示例 §2.2、§2.5 |

| 规则 | 依据 |
|---|---|
| 排队的 token 何时注入 | 未说明。默认：发出调用的那次最外层常量求值（consteval block 或 hook 调用）结束后立即注入，按排队顺序；求值结果不是常量时丢弃队列。两个重载同一时刻生效 |
| 在 consteval block 和 hook 之外调用 | 未说明。默认：报错 |
| 没有返回值，拿不到被注入实体的反射 | API |
| 一个序列可以含多个成员声明，可以含 `public:` 这样的访问说明符 | 示例 §2.4、§2.5、§2.7、§2.10 |
| 可注入成员模板、变量模板、friend 定义、构造函数；向 `std` 注入显式特化和偏特化；在 `main` 里的 consteval block 注入语句；注入宏声明 | 示例 §2.1、§2.2、§2.3、§2.4、§2.5、§3.10 |
| 一次注入能否留下未闭合的构造 | 未说明。默认：不能，每次注入必须是完整的声明序列或语句序列 |
| 注入的访问说明符在注入结束后是否继续生效 | 未说明。默认：继续生效，与把 token 原样写在该处一致 |
| 类模板里的 consteval block 在实例化时才执行，注入的成员只出现在特化里 | 明文 §2.1（顺带提到） |
| 模板定义处的非依赖代码看不到之后才注入的名字 | 明文 §2.1，论文记为未解决问题。本项目不处理，照论文的做法把相关代码也写成注入的 token |
| 注入的 token 里按名字使用外围模板参数 | 未说明，例子都用 `\(info)` 带入类型。默认：不保证可见 |
| 函数模板内的 block scope 注入 | 未说明，没有例子。默认：报 sorry，M6 评估 |
| 诊断指向字面量源文本里的那个 token；`id(...)` 造出的标识符指向 `id` 调用处 | 示例 §2.11 |

本项目另加一条诊断注记 "in token sequence injected here"，指向发出注入的位置。

**立即注入（本项目扩展，偏离）**

`std::meta::immediate_injection(ts) -> void`，用户 2026-11-30 定名。论文没有这个函数。开关 `-ftoken-injection`，在 M4 实现，与宏展开是同一个机制。

| | `queue_injection(ts)` | `immediate_injection(ts)` |
|---|---|---|
| token 何时解析 | 发出调用的那次求值结束之后 | 调用时立刻解析，位置是触发这次求值的地方 |
| 同一次求值里后面的代码 | 看不到注入的声明 | 看得到。调用返回前生效；这一点是按名字定的默认，待用户确认 |

可用的位置与 `queue_injection(ts)` 相同。

```cpp
namespace config {
    consteval {
        std::meta::immediate_injection(^^{ int answer = 42; });
        // 到这里 config::answer 已经声明，members_of(^^config, ...) 里有它。
        // 换成 queue_injection，要到这个 consteval block 求值结束后才有。
    }
}
```

成员注入的例子（本项目写的，用 P4380R1 的拼写）：

```cpp
consteval auto make_getter(std::string_view name, std::meta::info type)
    -> std::meta::token_sequence {
    return ^^{
        auto \(std::meta::id("get_", name))() const -> \(type) const& {
            return \(std::meta::id("m_", name));
        }
    };
}

struct S {
    int m_x;
    consteval { queue_injection(make_getter("x", ^^int)); }
};
// S 现在有 int const& get_x() const;
```

**注解 hook**

hook 是注解值的类型上的成员函数，由编译器调用（明文 §2、§2.5）：

| hook | 调用时机 | 作用 |
|---|---|---|
| `on_complete(info r) -> void` | `r` 表示的类变完整时。也用于 enum（示例 §2.10） | 在类外做事：用 `queue_injection` 往某个 namespace 注入，或做检查 |
| `on_template_defined(info r) -> void` | `r` 表示的类模板定义时，早于任何特化 | 同上 |
| `inject_members(info r) -> token_sequence` | 紧挨着类的 `}` 之前，特殊成员定义之前 | 返回的 token 注入到这个类里 |

| 规则 | 依据 |
|---|---|
| 写法是普通注解：`struct [[=Eq]] P { ... };`，也可用于类模板和 enum | 示例 §2.6、§2.10 |
| hook 可以是 `const` 成员函数，也可以是静态成员函数 | 示例 §2.6、§2.10 |
| hook 里的单参数 `queue_injection(ts)` 注入到哪里 | 未说明。§2.10 里 enum 的 `on_complete` 产生了 namespace 作用域的运算符。默认：被注解实体所在的作用域 |
| 同一实体上多个带 hook 的注解的调用顺序 | 未说明。默认：按注解书写顺序 |

`Eq` 的简化写法（§2.6 去掉了"有成员不可比较时定义为 deleted"的分支和 `operator!=`）：

```cpp
struct Eq_t {
    consteval auto inject_members(std::meta::info r) const -> std::meta::token_sequence {
        std::meta::token_sequence cmp = ^^{ true };
        for (std::meta::info s : subobjects_of(r, std::meta::access_context::unchecked()))
            cmp += ^^{ and (__lhs.\(s) == __rhs.\(s)) };
        return ^^{
            friend constexpr bool operator==(\(r) const& __lhs, \(r) const& __rhs) {
                return \(cmp);
            }
        };
    }
};
inline constexpr Eq_t Eq{};

struct [[=Eq]] P { int x; int y; };
static_assert(P{1, 2} == P{1, 2});
```

**声明克隆**

论文的理由（明文 §2.7）：逐个遍历形参的低层接口做不对（新模板形参的命名冲突、源类的私有名字、默认实参、转发调用时哪些模板实参要显式给出），所以由编译器整体克隆。

| 名字 | 内容 | 依据 |
|---|---|---|
| `declaration_of(info fn, clone_naming = {}) -> info` | 返回一个描述克隆声明的反射。结果是 `info`，不是 token。在声明符位置插值：`\(d) { 函数体 }`。也接受类模板，克隆其模板头（§2.9） | 明文 §2.7、API |
| `clone_naming` | `name`（token sequence，空表示沿用原名）、`template_parameter_prefix`（默认 `"T"`，得到 `T0, T1, ...`）、`parameter_prefix`（默认 `"p"`，得到 `p0, p1, ...`） | 明文 §2.7 |
| `is_declaration_spec(info)` | 判断是否是这种反射 | API |
| `make_override(d)`、`make_noexcept(d)` | 得到加了 `override` / `noexcept` 的克隆。克隆默认去掉 `noexcept`，论文把 `noexcept` 的正确处理列为未解决问题 | 明文 §2.8 |
| `template_parameter_list_for(d, opts)` | token sequence，如 `class T0, size_t T1, class... T2` | API |
| `template_argument_list_for(d)` | 如 `T0, T1, T2...`；非末尾的 pack 被拒绝 | API |
| `argument_list_for(d, opts)` | 对克隆的形参名的转发实参列表；`{.forward = false}` 时只列名字 | API |
| `forwarding_call_for(d, receiver, opts)` | 完整的调用 `(receiver).name<T0...>(args...)`，`receiver` 按成员的 cv/ref 限定转换 | 明文 §2.7、API |

| 规则 | 依据 |
|---|---|
| 克隆保留默认实参 | 示例 §2.8 |
| 克隆的对象可以来自别的翻译单元或标准库，`std::vector<T>` 的成员可以克隆 | 示例 §2.7 |

用法（§2.7 的核心几行，`m` 是 `std::vector<T>` 的一个成员函数的反射）：

```cpp
auto d = std::meta::declaration_of(m);
auto call = std::meta::forwarding_call_for(d, ^^{ impl });
queue_injection(^^{
public:
    \(d) {
        ::log_call(\(std::meta::str_lit(identifier_of(m))));
        return \(call);
    }
});
```

另有一处对现有反射的要求：`members_of` 要能作用于正在定义的类，看到已经声明的成员（明文 §2.4）。friend 声明看不到。

### 3.2 宏（开关 `-fproc-macro`，依赖 `-ftoken-injection`）

本项目的宏偏离论文，用户 2026-11-30 定案。先列论文的形式（本项目不做），再列本项目的形式，末尾是两者差别的汇总表。

#### 论文的形式

```cpp
__macro id(int x) {
    return ^^{ \(x) };
}

static_assert(id!(1 + 2) * 3 == 9);
static_assert(std::same_as<decltype(id!(2L)), int>);
```

| 规则 | 依据 |
|---|---|
| 关键字 `__macro`，论文称它只是占位。声明的形状与函数或函数模板相同，不写返回类型 | 明文 §3；示例 |
| 宏体返回一个 token sequence，宏调用被它替换 | 明文 §3 |
| 带类型的形参（`int x`、`T&& t`、`Args&&... args`）：实参在调用处按表达式解析，并转换到形参类型。宏体内形参不是该类型的值，而是反映实参表达式的 `std::meta::info` | 明文 §3 |
| `std::meta::token_sequence` 形参：调用处不解析，原样取 token | 明文 §3 |
| 两种形参可以混用：`__macro maybe(bool cond, std::meta::token_sequence decl)` | 示例 §3.13 |
| 调用写 `name!(...)`、`name![...]`、`name!{...}`。只有花括号形式允许末尾多一个逗号 | 明文 §3.9 |
| 多个 `token_sequence` 形参在逗号处切分：`define_op!(left_shift, x << y)` | 明文 §3.6 |
| 括号内部的逗号不切分 | 示例 §3.4、§3.12 |
| 插值一个带类型的形参得到的是那个实参表达式，不是它的 token：`id!(1 + 2) * 3` 是 9。转换在进入宏时完成：`decltype(id!(2L))` 是 `int` | 明文 §3 |
| 展开会使同一个实参表达式求值多于一次时报错 | 明文 §3.3 |
| 带类型的宏"部分卫生"：展开引入的局部名字不会与实参里的名字冲突。`token_sequence` 形参的宏不卫生 | 明文 §3.2、§3.4 |
| 展开结果里还可以有宏调用 | 示例 §3.2、§3.6 |
| 成员宏必须有显式对象参数（`__macro debug(this Logger& self, ...)`），调用写 `log.debug!(...)` | 明文 §3.7；示例 §3.10 |
| 运算符可以是宏（`operator[]`、`operator or` / `operator and`、`operator()`），调用处不写 `!`，`or` / `and` 有真正的短路 | 明文 §3.7；示例 §3.8 |
| 宏声明可以出现在被注入的 token 里 | 示例 §3.10 |
| 宏用 `std::constexpr_error_str(tag, message)`（P2758）或抛异常报告失败 | 示例 §3.4、§3.5、§3.8、§3.12 |
| 宏的查找、重载、限定名、ADL，宏与普通函数之间怎样选择，模板里何时展开 | 未说明 |

论文里可以出现宏调用的位置：

| 位置 | 例子 | 依据 |
|---|---|---|
| 表达式 | `id!(1 + 2) * 3`、`check!(f() == g())` | 明文 §3 |
| 语句 | `defer!{ ... };`，展开是一条以 `;` 结尾的声明语句 | 明文 §3.11 |
| namespace 作用域的声明 | `define_op!(negate, -x);`、`using_!(lib::{a, b});`。论文指出这里只允许宏调用，不是允许任意表达式 | 明文 §3.6 |
| 成员声明 | `maybe!(B, int sometimes);` | 示例 §3.13 |
| mem-initializer-list | `, init_if_member!(sometimes(y))`，这个位置的展开只能产生 mem-initializer-list | 明文 §3.13 |

论文的查询函数（§4.1），参数是带类型形参得到的表达式反射：`type_of`、`source_text_of`、`source_location_of`、`is_binary_operation`、`operator_of`、`operands_of`、`is_constant_expression`、`as_lvalue`；另有只能在宏体里用的 `macro_expansion_context()`，返回展开落入的函数、类或 namespace。

#### 本项目的形式

没有 `__macro` 声明。两种宏并存，都是普通的 consteval 函数，签名相同：

```cpp
consteval auto name(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence;
```

| | 原始 token 宏（M4、M7） | 表达式宏（M8） |
|---|---|---|
| 用途 | 一般的宏 | 需要按实参类型重载、做成成员、走 ADL 或模板推导时 |
| 写什么 | 上面那个签名的 consteval 函数 | 一个带 `[[=std::meta::macro_expr(^^impl)]]` 注解的普通函数声明，加上面那个签名的 `impl` |
| 怎样找到宏 | 普通名字查找，不看接收者的类型 | 按普通函数调用做查找和重载决议，选出声明 |
| 宏拿到什么 | 源码里写的 token | 同左（默认，待用户确认） |
| 展开结果 | 语句、声明或表达式 | 只能是一个表达式 |
| 模板里 | 解析模板时展开 | 调用依赖模板参数时，实例化时展开 |

用户的理由：宏应当准确拿到编译器在源码里看到的东西，也就是 token。

**原始 token 宏**

```cpp
consteval auto debug(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence {
    return ^^{ (\(receiver)).do_log(\(args)) };
}

consteval auto defer(std::meta::token_sequence, std::meta::token_sequence body)
    -> std::meta::token_sequence {
    return ^^{ auto _ = scope_guard([&]{ \(body); }); };
}

log.debug!("hi");                      // receiver 是 log，args 是 "hi"
defer!{ std::println("deferred"); };   // receiver 是空 sequence
```

不带接收者的调用（M4）：

| 规则 | 说明 |
|---|---|
| 宏是普通的 consteval 函数，签名固定为上面那一个 | |
| `name!(...)`，也可用 `name![...]`、`name!{...}` | 括号只要求自身配对 |
| `receiver` 是空 sequence；`args` 是括号内的全部 token | 原样，不切分，不解析 |
| 编译器按普通名字查找找到 `name`，可以是限定名 | |
| 求值后把返回的 token 当场解析 | 语句、声明、表达式三种位置 |
| 实参的切分和解析由宏自己做 | 库提供 `split_commas`（M5） |
| 不保证只求值一次 | 同一段 token 可以插值多次 |
| 在模板里，实参是 token，不依赖模板参数，解析模板时展开 | 展开结果是普通的模板代码 |

带接收者的调用（M7）：

| 规则 | 说明 |
|---|---|
| `expr.name!(...)` 和 `expr->name!(...)` | |
| `receiver` 是点号或箭头左边那个后缀表达式的 token，原样传入 | `a + b.f!()` 的接收者是 `b`，`a.b.f!()` 的是 `a.b`，要整个 `a + b` 需写括号 |
| 为了确定接收者的范围，编译器先把它当普通表达式解析一遍，然后取这段 token 的拷贝传给宏，已建好的表达式树丢弃 | 这一遍解析的副作用保留 |
| `->` 形式时 `receiver` 仍是箭头左边的 token，是否解引用由宏自己决定 | 是否要让宏能区分 `.` 和 `->`，未定 |
| `name` 按普通名字查找，不看接收者的类型，不是成员查找 | 接收者类型依赖模板参数时，也是解析模板时直接展开 |
| 宏名限定为简单标识符 | |
| 成员函数内没有隐式的 `*this` | 写 `this->name!(...)` |

定案没有规定的细节，本项目的默认做法：

| 问题 | 默认 |
|---|---|
| `name !(x)`（中间有空白）和 `name!=(x)` | 不看空白，`标识符 !` 后跟开括号就是宏调用；`!=` 是另一个 token，不是宏调用 |
| 各位置对展开结果形式的要求 | 表达式位置必须恰好是一个完整表达式；语句位置必须是完整的语句序列；声明位置必须是完整的声明序列 |
| 声明和语句位置的调用后面的 `;` | 不属于调用，按空声明或空语句解析 |
| 展开结果里的宏调用 | 照常展开，因为展开结果按普通代码解析 |

**表达式宏**

```cpp
consteval auto debug_text(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence {
    return ^^{ (\(receiver)).log_text(\(args)) };
}
consteval auto debug_number(std::meta::token_sequence receiver, std::meta::token_sequence args)
    -> std::meta::token_sequence {
    return ^^{ (\(receiver)).log_number(\(args)) };
}

struct Logger {
    void log_text(std::string_view);
    void log_number(long);

    [[=std::meta::macro_expr(^^debug_text)]]   decltype(auto) debug(std::string_view);
    [[=std::meta::macro_expr(^^debug_number)]] decltype(auto) debug(long);
};

log.debug!("hi");   // 重载决议选中第一个声明，展开为 (log).log_text("hi")
log.debug!(42);     // 选中第二个声明，展开为 (log).log_number(42)
```

| 规则 | 说明 |
|---|---|
| 在一个普通函数声明上加注解 `[[=std::meta::macro_expr(^^impl)]]` | 可以是成员函数、函数模板，可以声明在类外。不需要函数体 |
| 返回类型必须写 `decltype(auto)` | |
| 调用写作 `f!(a, b)` 或 `obj.f!(a, b)` | |
| 实参按普通表达式解析，按普通函数调用做查找和重载决议 | 成员查找、ADL、模板推导都照常。这一步只用来选出声明，不做实参转换 |
| 选中的声明带注解时，求值 `impl(receiver, args)` | `receiver` 是点号左边的 token，没有就是空；`args` 是括号里的全部 token，不切分 |
| `impl` 返回的 token 当场解析成一个表达式，它的类型就是调用的类型 | 输入和输出都只能是表达式 |
| 调用依赖模板参数时，推迟到实例化再选声明和展开 | 依赖 M6 的实例化期间解析 |
| 与原始 token 宏之间的选择：`name!(...)` 的实参都能解析成表达式，并且查找到带注解的声明时，走表达式宏；否则走原始 token 宏 | |
| `impl` 收到的是 token，不是已解析的表达式 | 未经用户逐条确认。这是按"宏拿到源码里写的东西"的原则选的默认，待用户确认 |
| 运算符形式：注解加在 `operator` 声明上，调用处照常写运算符，不写 `!`。重载决议选中带注解的声明时展开 | 要做（用户 2026-11-30：暂时按此做，想法还需打磨）。`receiver` 为空，`args` 是各操作数的 token 以逗号连接；这种传法是默认，待用户确认 |

**配套设施（M5）**

| 函数 | 内容 |
|---|---|
| `macro_expansion_context() -> info` | 展开落入的函数、类或 namespace。与论文相同 |
| `source_text_of(ts) -> string_view` | 一段 token 的源码拼写 |
| `source_location_of(ts) -> source_location` | |
| `split_commas(ts) -> std::vector<token_sequence>` | 在顶层逗号处切分，`()`、`[]`、`{}` 内的逗号不算。论文 §3.12 给出了用 token API 写的实现 |

**实现约定**

- 宏展开与 `std::meta::immediate_injection`（第 3.1 节）共用一个内部机制：解析器走到宏调用处，当场求值宏，把返回的 token 拷到一块独立的缓冲区，从那里继续解析，不回退，也不重新解析之前的内容。
- 论文例子里多语句的表达式展开用 P2806 的 `do { ... }` 表达式。GCC 没有 P2806，测试改写为 GNU 语句表达式 `({ ... })`。

#### 与论文不一致之处（汇总）

| 项目 | 论文 | 本项目 |
|---|---|---|
| 宏的声明 | `__macro name(params) { ... }` | 没有 `__macro`。签名固定的 consteval 函数 |
| 形参 | 带类型的形参（宏体内是表达式的反射）和 `token_sequence` 形参，可混用 | 固定两个 `token_sequence`：`receiver` 和 `args` |
| 实参切分 | 编译器在逗号处切给多个 `token_sequence` 形参 | 编译器不切，宏自己切，库提供 `split_commas` |
| 表达式身份、只求值一次、进入时转换 | 带类型的形参有这些保证 | 没有。宏拿到的是 token |
| 宏模板 | 有 | 没有 |
| 成员宏 | 显式对象参数的 `__macro`，在类里声明 | `expr.name!(...)` 把左边的 token 作为 `receiver`，宏按普通名字查找；要按类型选择用 `macro_expr` |
| 按类型重载 | 带类型的形参 | `macro_expr` 注解的函数声明，由普通重载决议选出 |
| 运算符宏 | `__macro operator[](this Self&& self, size_t idx)` | `macro_expr` 注解加在 `operator` 声明上 |
| 对表达式的查询函数（`type_of`、`operands_of` 等） | 有 | 不做。只有 `macro_expansion_context`、`source_text_of`、`source_location_of` |
| 多语句的表达式展开 | P2806 的 `do { ... }` 表达式 | 测试改写为 `({ ... })` |
| `try_`（§3.5）、conditional data members（§3.13），以及成员声明和 mem-initializer-list 位置的宏调用 | 有 | 不做，见第 4 节 |

### 3.3 Token 反射（本项目扩展，开关 `-ftoken-reflections`，依赖 `-ftoken-injection`）

本项目自行设计。把已经写下的源码片段作为 token sequence 取回，四个函数都返回 `std::meta::token_sequence`：

| 函数 | 参数 | 返回 |
|---|---|---|
| `std::meta::default_argument_of(p)` | 函数形参的反射 | 默认实参 `=` 之后的 token，不含 `=` |
| `std::meta::default_initializer_of(m)` | 非静态数据成员的反射 | 默认成员初始化器。`= e` 形式返回 `e`；`{ ... }` 形式返回含花括号的整体 |
| `std::meta::member_initializers_of(c)` | 构造函数的反射 | `:` 之后的 mem-initializer-list，不含 `:` 和函数体 |
| `std::meta::function_body_of(f)` | 任意函数的反射 | 函数体，含最外层花括号 |

与论文的声明克隆的区别：`declaration_of` 返回整个声明的不透明克隆（一个 `info`，形参名规范化为 `T0`、`p0`，不带函数体），本节的函数返回声明里某一部分的原样 token。论文没有取回函数体、默认实参或初始化器 token 的函数。

暂定规则（实现时可调，调了记入 `IMPLEMENTATION_NOTES.md`）：

- 没有对应内容时抛 `std::meta::exception`：形参没有默认实参、成员没有初始化器、函数只有声明没有定义、`= default`、`= delete`、隐式生成的函数。配套谓词沿用 P2996 已有的 `has_default_argument`、`has_default_member_initializer`。
- 构造函数没有 mem-initializer-list 时 `member_initializers_of` 返回空 sequence，不抛异常。
- function-try-block 的 `function_body_of` 返回从 `try` 到最后一个 handler 结束的全部 token，这时 mem-initializer-list 在返回值内部。
- 对模板的特化取反射时，返回的是模板定义处的原始 token，不做替换。和注入一样是不卫生的，模板参数名在注入点不一定在作用域内。
- 返回的 token 是预处理之后的，宏已展开。
- 只对当前翻译单元内写下的实体有效。来自 module 或 PCH 的实体抛异常。

实现上的含义：打开开关时，parser 要在解析之前为每个默认实参、成员初始化器、mem-initializer-list、函数体拷贝一份 token，挂在对应声明上。只记范围不够，主缓冲区里的 token 会被解析原地改写，并且在翻译单元解析结束时释放（见第 7 节）。

### 3.4 类变换：`class(metafn) Name { ... };`（本项目扩展，开关 `-fmetaclass`，依赖 `-freflection`）

本项目自行设计，写法来自 P0707 metaclasses。用户 2026-11-30 定案。

```cpp
consteval auto interface(std::meta::info proto) -> std::meta::token_sequence {
    std::meta::token_sequence body = ^^{ public: virtual ~\(id(identifier_of(proto)))() = default; };
    for (std::meta::info m : members_of(proto, std::meta::access_context::unchecked())) {
        if (!is_function(m) || is_special_member_function(m))
            continue;
        // params：由 parameters_of(m) 拼出的形参列表，拼接过程从略
        body += ^^{ virtual \(return_type_of(m)) \(id(identifier_of(m)))(\(params)) = 0; };
    }
    return body;
}

struct(interface) Shape {
    int area() const;
    void scale_by(double factor);
};
// Shape 的类体是 interface 返回的 token：虚析构函数加两个纯虚函数
```

| 规则 | 说明 |
|---|---|
| `class` 或 `struct` 关键字后紧跟括号，括号内是一个 consteval 函数的名字 | |
| 签名 `consteval auto metafn(std::meta::info proto) -> std::meta::token_sequence` | |
| 编译器把写出的 `{ ... }` 先解析成一个隐藏的原型类 | 原型类是完整类型，名字对用户不可见 |
| 把原型类的反射传给 `metafn` | |
| 返回的 token 当作真正的 `Name` 的类体解析 | `Name` 始终是同一个真实的类，不是别名 |

不采用"`metafn` 返回一个新类的反射"：排队注入在 `metafn` 返回时还没生效，`define_aggregate` 只能定义数据成员。

与论文的 `inject_members` hook 的比较：

| | `inject_members` hook | `class(metafn)` |
|---|---|---|
| 写法 | 注解 `struct [[=Eq]] P { ... };` | 类关键字后的括号 |
| 模型 | 追加：token 加进用户写的类体 | 替换：`Name` 的类体完全由函数返回的 token 决定，用户写的类体只作为输入 |
| 调用时机 | `}` 之前，类还不完整 | 原型类的类体结束后，原型类已完整 |
| 能否改动或删除用户写下的成员 | 论文没有展示这样的手段 | 能，类体由函数重新生成 |
| 类模板 | 支持 | 第一版不支持 |

两者都会存在：hook 在 M9，`class(metafn)` 在 X2。P0707 的 `interface`（把每个成员函数变成纯虚函数）要改动已有成员，用 hook 写不出来。

定案没有规定的细节，本项目的默认做法：

- 要原样保留原型类的成员，`metafn` 得自己把它们重新生成成 token（X1 的 token 反射可用；M10 的声明克隆也可用，但克隆出的声明里提到原型类的类型仍指原型类，见下表）。
- 括号内的每一项是一个可以是限定名的函数名，不接受实参。

细则（2026-11-30）：

| 规则 | 说明 |
|---|---|
| 原型类是独立的类型。指向它的反射插入返回的类体后仍指原型类，编译器不做替换 | 用户定 |
| 要得到最终的 `Name` 须按名字写：`\(id(identifier_of(proto)))` | 原型类的 `identifier_of` 是 `Name` |
| X1 按 token 取出的内容按名字重新解析 | 指向最终的类 |
| M10 的 `declaration_of` 返回的是按语义克隆的声明描述（`info`，不是 token） | 其中的类型仍指原型类。例如克隆原型类的成员 `Shape* clone()`，返回类型是原型类的指针 |
| `class(a, b) Name { ... }` 从左到右串联 | `a` 的输出解析成一个新的隐藏原型类，它的反射传给 `b`；最后一个的输出才是 `Name` 的类体。用户定 |
| `class(metafn) Name;` 报错 | 普通的前向声明 `class Name;` 照常可用 |
| 类模板推迟，不在 X2 第一版内 | 用户定。将来的做法：每次实例化时实例化原型类，运行 `metafn`，在实例化期间解析返回的 token，依赖 M6 |

## 4. 里程碑

每个里程碑的出口标准是"列出的例子能编译并运行出正确结果"。严谨性问题记入 `KNOWN_ISSUES.md`，不阻塞进入下一个里程碑。章节号指 P4380R1。论文例子里的 `do { ... }` 表达式改写为 `({ ... })`。

| 编号 | 内容 | 开关 | 依赖 | 状态 |
|---|---|---|---|---|
| M0 | 环境与基线 | | | 完成 |
| M1 | token sequence 作为值，内部表示 | `-ftoken-injection` | M0 | 进行中 |
| M2 | 类型模型与库 | `-ftoken-injection` | M1 | |
| M3 | 排队注入 | `-ftoken-injection` | M1 | |
| M4 | 宏（偏离论文） | `-fproc-macro` | M3 | |
| M5 | 宏的配套设施 | `-fproc-macro` | M4 | |
| M6 | 模板 | `-ftoken-injection` | M3、M5 | |
| M7 | 带接收者的宏调用（偏离论文） | `-fproc-macro` | M4 | |
| M8 | 表达式宏（偏离论文） | `-fproc-macro` | M6、M7 | |
| M9 | 注解 hook | `-ftoken-injection` | M3、M6 | |
| M10 | 声明克隆 | `-ftoken-injection` | M6 | |
| X1 | token 反射（本项目扩展） | `-ftoken-reflections` | M2 | |
| X2 | `class(metafn) Name { }`（本项目扩展） | `-fmetaclass` | M3 | |

### M0 环境与基线（完成）

- WSL 内克隆、打补丁、配置、构建，跑通现有反射测试。环境见第 6 节。
- 首次完整构建 730 秒。
- `g++.dg/reflect` 基线：4962 个通过，6 个非预期失败。6 个都在 `diag2.C`，由预先打上的 metalib 补丁引起，不是要追的回归。

### M1 token sequence 作为值，内部表示（进行中）

论文 §2 开头。

- `^^{ ... }` 的捕获与花括号配对检查。token 拷贝到序列自己的存储里，不指向主缓冲区。
- 让 `\` 在 `-ftoken-injection` 下通过 `c-lex.cc` 到达 parser。
- 按类型分派的 `\(e)`。
- `id`。
- 相等比较。
- 调试打印 `__report_tokens`。
- 值暂时是 `std::meta::info` 的一个种类，类型模型到 M2 再换。

出口：能构造、插值、比较、打印 token sequence。此阶段没有注入。

```cpp
static_assert(^^{ a b } == ^^{ a b });
static_assert(^^{ a b } != ^^{ a c });
consteval { __report_tokens(^^{ int \(std::meta::id("x", 1)) = \(42); }); }
```

### M2 类型模型与库

论文 §2 开头、§2.11、§4.1。

- 标量类型 `std::meta::token`，类 `std::meta::token_sequence`。字面量的类型换成 `token_sequence`。
- 下标、`size`、`subseq`、迭代、`+`、`+=`、`==`。常量求值要把一个序列呈现为可以用 `token const*` 寻址的连续 `token` 对象。
- `id`、`str_lit`、`tokenize`、`stringize`、`list_builder`。
- `token_kind_of`、`identifier_of`、`operator_of`、`punctuator_of`、`symbol_of`。
- `\(e...)` 与 `\(e...; sep)`。
- `constexpr_print_str(stringize(ts))`。基线的 libstdc++ 是否已有 P2758 的库接口未核对，开工时核对；前端已有 `__builtin_constexpr_diag`。
- 最后做等价的插值拼写（§4.2）：`${e}` 用于任意表达式，`$e` 只用于单个标识符表达式，`\$e` 表示以 `$` 开头的普通标识符。GCC 默认接受标识符里的 `$`，所以 `$e` 作为一个标识符 token 到达 parser，在捕获字面量时识别。

出口：§2 开头的 `poem` 断言。

```cpp
constexpr auto poem = ^^{
    if volatile or bitor
    try short break
    goto this private void, float
    and return new
};
static_assert(poem[0] == ^^{ if });
static_assert(poem.subseq(0, 1) == ^^{ if });
static_assert(poem.size() == 16);
```

### M3 排队注入

论文 §2.1、§2.3、§2.4。

- `queue_injection(ts)` 注入当前上下文：类体、namespace、函数体。只覆盖词法上不在任何模板内的 consteval block；模板内的先报 sorry，留给 M6。
- `queue_injection(ns, ts)` 注入指定 namespace。
- 队列挂在当前 consteval block 的求值上下文上，不是全局的。求值结束后由 parser 在 block 之后消费：把 token 拷进一块永久保留的缓冲区，压入 lexer，运行一个嵌套的声明循环或语句循环。
- 注入位置诊断链（"in token sequence injected here"）。
- §2.4 的例子需要 `members_of` 作用于正在定义的类。
- 先用 3.1 的 getter 例子冒烟。

出口：§2.3 literal testing；§2.4 iterator interface 的非模板部分。

### M4 宏（偏离论文，用户 2026-11-30 定案）

论文 §3、§3.1 无类型版、§3.4、§3.6、§3.11、§3.12。设计见第 3.2 节"原始 token 宏"。

- 宏是普通的 consteval 函数，签名固定为 `consteval auto name(std::meta::token_sequence receiver, std::meta::token_sequence args) -> std::meta::token_sequence`。没有 `__macro` 声明。
- `name!(...)`，也可用 `[]`、`{}`。`receiver` 是空 sequence，`args` 是括号内的全部 token，原样、不切分、不解析。括号只要求自身配对。
- 编译器按普通名字查找找到 `name`（可以是限定名），求值，把返回的 token 当场解析。
- 语句、声明、表达式三种位置。语句和声明位置在进入任何试探性解析之前识别；表达式位置用 firewall 加 `CPP_PREPARSED_EXPR`（见第 8 节第 1 条）。
- 实参的切分和解析由宏自己做，库以后提供工具。
- 不保证只求值一次。
- 在模板里实参是 token，不依赖模板参数，解析模板时展开，展开结果是普通的模板代码。
- 同一机制对用户开放为 `std::meta::immediate_injection(ts)`（本项目扩展，用户 2026-11-30 定名，开关 `-ftoken-injection`）：调用时立刻把 token 在触发这次求值的位置解析，调用返回前生效，同一次求值里后面的代码看得到注入的声明。可用位置与 `queue_injection(ts)` 相同。"返回前生效"是按名字定的默认，待用户确认。

出口：`fwd`、`assert_eq`、`λ`、`defer`、`using_`、`define_op`、`vec`。

### M5 宏的配套设施

论文 §3.2、§3.3、§3.12。

- `macro_expansion_context()`。
- `source_text_of`、`source_location_of`，作用于 `token_sequence`。
- 库函数 `split_commas(token_sequence) -> std::vector<token_sequence>`，在顶层逗号处切分，`()`、`[]`、`{}` 内的不算。论文 §3.12 给出了用 token API 写的实现。

出口：断言宏，失败时打印 `source_text_of` 得到的原文。

### M6 模板

论文 §2.1、§2.7、§3.1。

- 模板内的字面量与插值，插值里的表达式参与模板替换。
- 类模板实例化时的 consteval block 注入，需要在实例化期间解析 token。可行性已验证，见 `recon/spike-late-parse.md`。实现上的要点见第 8 节第 7 条。
- 原始 token 宏本身不依赖这一项；M8 的表达式宏依赖它。
- 函数模板内的 block scope 注入在这里评估，做不了就保留 sorry。

出口：`fwd` 在模板内使用；§2.1 type erasure。

### M7 带接收者的宏调用（偏离论文，用户 2026-11-30 定案）

论文 §3.10。设计见第 3.2 节"原始 token 宏"。

- `expr.name!(...)` 和 `expr->name!(...)`。`receiver` 是点号（或箭头）左边那个后缀表达式的 token，原样传入。`a + b.f!()` 的接收者是 `b`，`a.b.f!()` 的是 `a.b`。
- 为了确定接收者的范围，编译器先把它当普通表达式解析一遍，然后取这段 token 的拷贝传给宏，已建好的表达式树丢弃。这一遍解析的副作用保留。
- `->` 形式时 `receiver` 仍是箭头左边的 token，由宏自己决定是否解引用。是否需要让宏区分 `.` 和 `->` 未定。
- `name` 按普通名字查找，不看接收者的类型，不是成员查找。因此在模板里接收者类型依赖模板参数时，也是解析模板时直接展开。
- 宏名限定为简单标识符。

出口：`Logger` 的 `log.debug!(...)`，按本项目写法改写；模板内对依赖类型对象调用。

### M8 表达式宏（偏离论文，用户 2026-11-30 定案）

论文 §3.1 带类型版、§3.7、§3.10。设计见第 3.2 节"表达式宏"。用于按类型重载。

- 在一个普通函数声明（可以是成员函数、函数模板，可以声明在类外）上加注解 `[[=std::meta::macro_expr(^^impl)]]`。返回类型必须写 `decltype(auto)`，不需要函数体。
- 调用写作 `f!(a, b)` 或 `obj.f!(a, b)`。实参按普通表达式解析，按普通函数调用做查找和重载决议（成员查找、ADL、模板推导都照常），只用来选出声明，不做实参转换。
- 选中的声明带注解时，求值 `impl(receiver, args)`。`impl` 的签名和 M4 的宏相同：`receiver` 是点号左边的 token，没有就是空；`args` 是括号里的全部 token，不切分。
- 返回的 token 当场解析成一个表达式，它的类型就是调用的类型。输入输出都只能是表达式。
- 调用依赖模板参数时推迟到实例化再选声明和展开，依赖 M6 的实例化期间解析。
- 查找顺序：`name!(...)` 的实参都能解析成表达式且查找到带注解的声明时走本项，否则走 M4 / M7 的原始 token 宏。
- `impl` 收到的是 token 而不是已解析的表达式，是按"宏拿到源码里写的东西"这条原则选的默认，用户未逐条确认。
- 运算符形式也做（用户 2026-11-30：暂时按此做，想法还需打磨）：注解加在 `operator` 声明上，调用处照常写运算符、不写 `!`，重载决议选中带注解的声明时展开。`receiver` 为空，`args` 是各操作数的 token 以逗号连接；这种传法是默认，待用户确认。

出口：同名 `debug` 按实参类型选不同实现；`Logger` 的成员 `debug` 声明在类外。

### M9 注解 hook

论文 §2.2、§2.5、§2.6、§2.10。

- `on_complete(r)`、`on_template_defined(r)`、`inject_members(r)`。

出口：§2.6 `Eq`；§2.10 bitmask。

### M10 声明克隆

论文 §2.7、§2.8、§2.9、§4.1。

- `declaration_of`、`clone_naming`、`make_override`、`make_noexcept`。`declaration_of` 返回 `info`，是按语义克隆的不透明声明描述，不是 token。
- `template_parameter_list_for`、`template_argument_list_for`、`argument_list_for`、`forwarding_call_for`。只有这四个片段函数返回 `token_sequence`。
- 克隆声明的反射可以在声明符位置插值。

出口：§2.7 logging vector；§2.8 mocking。

### X1 Token 反射（`-ftoken-reflections`）

- 第 3.3 节的四个函数，返回 `token_sequence`。
- parser 在解析前拷贝四类 token，挂在声明上。

出口：把一个函数的函数体用 `function_body_of` 取出，包一层日志后用 `queue_injection` 注入成另一个函数；把一个类的成员初始化器和构造函数初始化列表搬到另一个类。

### X2 类变换 `class(metafn) Name { ... }`（`-fmetaclass`）

用户 2026-11-30 定案。设计见第 3.4 节。

- 签名 `consteval auto metafn(std::meta::info proto) -> std::meta::token_sequence`。
- 解析 `class (` / `struct (`，把写出的 `{ ... }` 先解析成一个隐藏的原型类。
- 原型类的类体结束后求值 `metafn(^^原型类)`。
- 把返回的 token 当作真正的 `Name` 的类体解析。`Name` 始终是同一个真实的类。
- 不采用"返回新类的反射"：排队注入在 `metafn` 返回时还没生效，`define_aggregate` 只能定义数据成员。
- 原型类是独立的类型，指向它的反射插入返回的类体后仍指原型类，编译器不做替换（用户定）。要得到最终的 `Name` 须按名字写，原型类的 `identifier_of` 是 `Name`。X1 按 token 取出的内容按名字重新解析，指向最终的类；M10 的 `declaration_of` 返回的是按语义克隆的声明描述（`info`，不是 token），其中的类型仍指原型类。
- `class(a, b) Name` 从左到右串联，前一个的输出解析成新的隐藏原型类传给后一个（用户定）。
- `class(metafn) Name;` 报错，普通前向声明照常。
- 类模板推迟，不在 X2 第一版内（用户定）。将来的做法是每次实例化时实例化原型类、运行 `metafn`、在实例化期间解析返回的 token，依赖 M6。

出口：P0707 的 `interface` 例子，所有成员函数变成纯虚函数并加上虚析构函数。

### 不做

- modules / PCH 的流式化，mangling。token sequence 因此不能作模板实参。
- 论文的整套宏设计：`__macro` 声明、带类型的形参（实参按表达式解析并转换、保留表达式身份、只求值一次）、宏模板、显式对象参数的成员宏、运算符宏、对表达式的查询函数（`type_of`、`operands_of` 等）。用户的理由：宏应当准确拿到编译器在源码里看到的东西，也就是 token。
- 编译器替宏切分实参。括号里的全部内容作为一个 `token_sequence` 传入，由宏自己切。
- 原始 token 宏按接收者的类型查找（成员宏、ADL）。原始 token 宏只按名字查找；要按类型选择用 M8 的 `macro_expr`。
- 2026-11-30 讨论中提出后放弃的方案，列在第 9 节，未经用户同意不要恢复。
- §3.5 `try_`（依赖 do expressions）。
- §3.13 conditional data members，连同成员声明位置和 mem-initializer-list 位置的宏调用，留到全部里程碑之后评估。

### 并行安排

- M1 落地后：M2 在主工作树（`/opt/p3294/gcc`），M3 在第二工作树（`/opt/p3294/gcc-b`）。M2 主要改 `reflect.cc`、`constexpr.cc`、`<meta>`，M3 主要改 `parser.cc`、`semantics.cc`，冲突面小。
- M2、M3 合并后：M4 在主工作树，X1 在第二工作树。
- 之后 M5、M7、M8 串行，都在 `parser.cc` 的宏路径上；M6、M9、M10、X2 可以和它们并行。

### 与 2026-11-30 之前的里程碑编号的对应

`recon/` 下的侦察报告和 `tests-draft/` 下的测试草稿用的是旧编号，对照时查这张表。

| 旧 | 新 |
|---|---|
| 旧 M1 | M1 加 M2 |
| 旧 M2 排队注入、旧 M6 的 `namespace_inject` | M3 |
| 旧 M3 `__immediately_inject` | 并入 M4，对外名为 `std::meta::immediate_injection` |
| 旧 M4 `name!(...)` | M4 加 M5 |
| 旧 M5 模板、旧 M6 的函数模板 block scope 注入 | M6 |
| 旧 M7 `expr.func!(...)` | M7，接收者作为第一个实参，括号内容整体作为第二个实参 |
| 旧 M8 token 反射 | X1 |
| 旧 M9 `class(metafn)` | X2 |

## 5. 工作方式

### 5.1 两个阶段

**快速阶段（各里程碑的首次实现）**

- 代码几乎全部由 AI 编写。
- 两个工作树，各有自己的构建目录：`/opt/p3294/gcc` 配 `/opt/p3294/build`，`/opt/p3294/gcc-b` 配 `/opt/p3294/build-b`。并行的两个里程碑各占一个。
- `gcc/cp/parser.cc` 在每个工作树里同一时间只有一个写入者。
- 开发构建用 `-O0 -g1`，不构建用不到的运行时库（配置见第 6 节）。改动后重新构建 `cc1plus` 需要 14 到 19 秒。
- 每次改动只跑新功能的测试加 `g++.dg/reflect` 子集，不跑全量回归。
- 运行编译器时把 GC 阈值调到很大，使垃圾回收基本不触发：
  `--param ggc-min-expand=10000 --param ggc-min-heapsize=8388608`
  理由：GCC 内部用垃圾回收管理内存，这个项目最可能出的内存问题不是泄露，而是对象被提前回收导致随机崩溃，那会干扰功能验证。关掉回收可以把这类问题整体推迟到加固阶段。
  关掉回收挡不住显式释放。主 token 缓冲区在翻译单元解析结束时被直接释放，所以 token sequence 的值和注入用的缓冲区从一开始就必须持有自己的拷贝（见第 8 节第 4、5 条）。
- 发现但不修的问题写入 `KNOWN_ISSUES.md`，每条注明里程碑和复现方法。

**加固阶段（每两到三个里程碑之后，或全部完成之后）**

由 subagent 执行，与功能开发分开：

- 全量 `make check-c++`，与基线对比，修复回归。
- GC 压力测试：`--param ggc-min-expand=0 --param ggc-min-heapsize=0`，强制每个可回收点都回收，把偶发问题变成必现。
- 专项审查：GTY 标注、注入缓冲区的生命周期、`processing_template_decl` 相关路径、试探性解析期间的展开。
- 清理 `KNOWN_ISSUES.md`。

### 5.2 代码审查

没有熟悉 GCC 内部的人。审查由独立的 AI 会话完成，该会话不参与编写被审查的代码。人工审查只针对语言设计层面的决定（第 3 节里标为"未说明"的默认做法，以及第 3.3、3.4 节的内容），不针对 GCC 内部实现。

### 5.3 测试

- 放在 `gcc/testsuite/g++.dg/token-injection/`，dejagnu 格式。`g++.dg/dg.exp` 会自动递归进没有自己 `.exp` 的子目录，不需要新的 `.exp`。
- 文件头：`// { dg-do compile { target c++26 } }` 和 `// { dg-additional-options "-freflection -ftoken-injection" }`。默认带 `-pedantic-errors`，新语法触发的 pedwarn 会变成错误。
- 来源：论文例子改写；每条语法规则的正例和反例。草稿在 `tests-draft/`。
- 每个里程碑的出口例子必须有对应测试。

### 5.4 实现笔记

维护 `IMPLEMENTATION_NOTES.md`，记录：

- 论文没说清或互相矛盾的地方，以及本项目的处理。
- 与论文不一致的地方及原因。
- 第 3.3、3.4 节自行设计部分的理由。
- 与 "barry prototypes" 编译器对照出的行为差异。

这是项目对外最有价值的产出。

## 6. 环境

- WSL2，发行版 `Ubuntu-24.04`。从 Windows 侧调用：`MSYS_NO_PATHCONV=1 wsl.exe -d Ubuntu-24.04 -e bash -lc '...'`。
- 全部内容在 `/opt/p3294` 下，位于 Linux 文件系统内：`gcc`、`gcc-b`（两个工作树），`build`、`build-b`（对应的构建目录），`install`，`ccache`，`logs`，`scratch`。路径固定，ccache 拷到另一台机器上才能命中。
- 基线：commit `871ec62eab32d9d079279b95aa308c837b3a3c95`，即快照 gcc-17-20261122，与 metalib 项目共用。基线固定，不持续追 trunk。选 trunk 而非 `releases/gcc-16` 的理由：反射修复先进 trunk；constexpr `std::format` 在 16.1 之后才进 trunk，论文例子用它在编译期生成名字。
- 分支 `token-injection`，最前面的两个 commit 是 metalib 的两个反射补丁，打完补丁后的 HEAD 是 `11bd34f69fc`。第二工作树的分支 `wt-b` 从这个 HEAD 建出。
- 还没有 GitHub fork，没有推送过任何东西。分支只在本地。
- ccache，每次构建都带这组环境变量：
  `CCACHE_DIR=/opt/p3294/ccache CCACHE_BASEDIR=/opt/p3294 CCACHE_NOHASHDIR=1`
- `gperf` 用于从 `metafns.gperf` 重新生成 `gcc/cp/metafns.h`。M1 侦察时发行版里没有装，加第一个 metafunction 之前装上。
- 同一时间只跑一个重的构建或测试。

完整配置（基线验证用，首次完整构建 730 秒，`-j28`，构建目录 5.6G）：

```sh
../gcc/configure --prefix=/opt/p3294/install \
    --enable-languages=c++ --disable-bootstrap --disable-multilib \
    --enable-checking=yes,extra --disable-nls \
    CC="ccache gcc" CXX="ccache g++"
```

开发配置（完整构建 516 秒，`-j14`，构建目录 1.8G）在上面的基础上加：

```sh
    --disable-libsanitizer --disable-libgomp --disable-libitm --disable-libvtv \
    --disable-libquadmath --disable-libssp --disable-lto \
    CFLAGS="-O0 -g1" CXXFLAGS="-O0 -g1"
```

日常命令：

```sh
make -C /opt/p3294/build/gcc -j28 cc1plus                 # 改了 gcc/cp 或 gcc/c-family 之后
make check-c++ RUNTESTFLAGS="dg.exp=reflect/*"            # 反射测试子集
```

`--disable-bootstrap` 使增量构建降到秒级，代价是编译器不自举验证，实验项目可以接受。开发配置下重新构建 `cc1plus`：改 `cp-tree.h` 后 14 秒，改 `parser.cc` 后 19 秒（`-j28`，不用 ccache）。

`g++.dg/reflect` 基线结果保存在 `/opt/p3294/logs/reflect-baseline.sum`：4962 个通过，38 个预期失败，6 个非预期失败（全在 `diag2.C`）。

## 7. GCC 代码定位

以下在打完补丁的基线（HEAD `11bd34f69fc`）上核对过，行号对应这个 HEAD，带 `≈` 的可能差一两行。出处是 `recon/m1-tokens-and-reflection.md` 和 `recon/m2-m3-injection-points.md`，更细的行号和编辑清单在那两份报告里。

| 位置 | 内容 |
|---|---|
| `gcc/cp/parser.h:42-73` | `cp_token`。`u.value` 是树，或 `u.tree_check_value` |
| `gcc/cp/parser.h:84-128` | `cp_lexer`。`buffer` 是 `vec<cp_token, va_gc> *`，`next_token`、`last_token`、`saved_tokens` 是不被 GC 追踪的裸指针 |
| `gcc/cp/parser.h:137-143` | `cp_token_cache`。只有 `first`、`last` 两个裸指针，GC 不通过它标记 token |
| `gcc/cp/parser.cc:766` | `cp_lexer_new_main`，解析开始前把整个翻译单元 lex 进缓冲区 |
| `gcc/cp/parser.cc:5710-5712` | `cp_parser_translation_unit` 末尾释放主 token 缓冲区 |
| `gcc/cp/parser.cc:10265` | `cp_parser_reflect_expression`。`^^{` 的分支点在 10275（消费 `^^` 之后）与 10281（第一次试探性解析之前）之间。现在 `^^{` 走到 10374 的硬错误，语法是空闲的 |
| `gcc/cp/parser.cc:4889`、`4903` | `cp_parser_push_lexer_for_tokens`、`cp_parser_pop_lexer`，把一段缓存的 token 重新推给 parser。成员函数体（`37073`、`37331`）和默认实参（`39233`、`37443`）的延迟解析在用 |
| `gcc/cp/parser.cc:14155-14194` | OpenMP 属性代码：自己分配 lexer、拷入 token、追加 `CPP_EOF` 再压入。注入缓冲区的先例 |
| `gcc/cp/parser.cc:17950-17968` | `cp_parser_consteval_block`。consteval block 被解析成一个立即调用的 `static consteval` lambda，放在 `static_assert` 里。排队注入的消费点在 `finish_static_assert` 返回之后 |
| `gcc/cp/parser.cc:31152`、`17603`、`15129` | 类成员、namespace 声明、语句的三个循环：`cp_parser_member_specification_opt`、`cp_parser_declaration_seq_opt`、`cp_parser_statement_seq_opt`。都在 `CPP_EOF` 处退出 |
| `gcc/cp/parser.cc:14337`、`17662`、`31235`、`8505` | 宏调用的识别点：`cp_parser_statement`、`cp_parser_declaration`、`cp_parser_member_declaration`、`cp_parser_postfix_expression` 的入口，都在各自开始试探性解析之前 |
| `gcc/cp/parser.cc:39443`、`39521`、`39458` | 试探性解析：`cp_parser_parse_tentatively`、`cp_parser_parse_definitely`、`cp_parser_commit_to_tentative_parse` |
| `gcc/cp/parser.cc:5739`、`5753` | `cp_parser_start_tentative_firewall`、`cp_parser_end_tentative_firewall`。后者把已解析的一段折叠成一个 `CPP_PREPARSED_EXPR` token。lambda 和语句表达式在用 |
| `gcc/cp/parser.cc:39177` | `cp_parser_cache_group`，按括号配对预扫描。不能直接用来捕获 `^^{ }`：它对 `(` 也计数，深度为 0 时遇到 `;` 会中止 |
| `gcc/c-family/c-lex.cc:728-743` | `c_lex_with_flags` 的 `case CPP_OTHER`：对 `\` 报 "stray" 错误并丢弃这个 token，parser 看不到它。插值必须改这里。libcpp 不用改 |
| `gcc/c-family/c-common.h:414-433` | C++ 专有的 token 种类：`CPP_TEMPLATE_ID`、`CPP_NESTED_NAME_SPECIFIER`、`CPP_DECLTYPE`、`CPP_PREPARSED_EXPR`。新种类加在这里 |
| `gcc/cp/cp-tree.def:600`、`gcc/cp/cp-tree.h:1934`、`1952-1978` | `REFLECT_EXPR` 只有一个操作数（句柄）。种类不是操作数，存在 `address_space` 的 8 个位里，枚举是 `reflect_kind` |
| `gcc/cp/reflect.cc:99`、`141` | `get_reflection_raw`（static）和 `get_reflection`。token 用前者，后者带着只对实体有意义的检查 |
| `gcc/cp/reflect.cc:9150` | `compare_reflections`，`==` 的实现。由 `constexpr.cc:5848-5852` 和 `tree.cc:4546` 调用 |
| `gcc/cp/reflect.cc:8057` | `process_metafunction`，metafunction 的分发 |
| `gcc/cp/reflect.cc:6336` | `eval_define_aggregate`，现有的有副作用的 metafunction，`queue_injection` 的样板。"不在 consteval block 里"的拒绝在 6421-6429 |
| `gcc/cp/reflect.cc:9583` | `reflection_mangle_prefix`，遇到不认识的反射走到 `gcc_unreachable`（9728）。要显式加 sorry |
| `gcc/cp/metafns.gperf`、`gcc/cp/metafns.h` | metafunction 名字到实现的分发表，以及由它生成、已入库的头文件。重新生成的规则在 `gcc/cp/Make-lang.in:192-204`，需要 `gperf`。现在没有 `void` 返回种类，也没有按值的 `string_view` 实参种类 |
| `gcc/cp/constexpr.cc:4602-4628` | `cxx_eval_call_expression` 里的 metafunction 分支 |
| `gcc/cp/constexpr.cc:≈1182`、`1211`、`1413` | `constexpr_global_ctx`、其中的 `consteval_block` 字段、访问函数 `cxx_constexpr_consteval_block`。注入队列放在这里 |
| `gcc/cp/semantics.cc:13750` | `finish_static_assert`。consteval block 在 13793-13797 由 `cxx_constant_value` 求值，只求值一次 |
| `gcc/cp/pt.cc:30461-30465` | 模板上下文里的 `LAMBDA_EXPR` 一律是类型依赖的，所以模板内的 consteval block 一律推迟 |
| `gcc/cp/pt.cc:20484-20503`、`12908`、`13183-13184` | 推迟的 consteval block 在 `tsubst_stmt` 里求值；`instantiate_class_template` 的成员循环调用它。类模板实例化时的注入点在 13184 之后 |
| `gcc/cp/pt.cc:23677`、`1968`、`30371`；`gcc/cp/decl2.cc:3123` | 会往 `REFLECT_EXPR` 句柄里看的地方，要为 token sequence 加提前返回 |
| `gcc/cp/error.cc:4004`、`4470` | `cp_diagnostic_text_starter` 和 `maybe_print_constexpr_context`。注入位置诊断链照后者写 |
| `gcc/cp/decl.cc:5734-5741`、`gcc/cp/cp-tree.h:7260-7270`、`gcc/cp/constexpr.cc:2984`、`gcc/cp/tree.cc:561`、`gcc/cp/cp-gimplify.cc:1053` | 前端内建函数。`__builtin_constexpr_diag` 是"常量求值期间打印"的样板 |
| `gcc/cp/module.cc:6411`、`6586-6596` | 模块流式化。没有为新节点写的分支时会无声丢掉内容，要显式加 sorry |
| `gcc/c-family/c.opt:2372-2374` | `-freflection` 的定义，新开关加在它后面 |
| `gcc/c-family/c-opts.cc:1284-1286` | 开关之间的依赖检查放在这里 |
| `libstdc++-v3/include/std/meta` | `<meta>` 头文件 |
| `libstdc++-v3/src/c++23/std.cc.in`、`libstdc++-v3/include/bits/version.def:2443-2451` | `import std;` 的导出列表和特性测试宏。库里新增名字时要一起改 |
| `gcc/testsuite/g++.dg/reflect/` | 现有反射测试，665 个 `.C`，没有 `.exp` |

核对出的事实，实现时不能想当然：

- 主 token 缓冲区只活到解析结束。`cp_parser_translation_unit` 末尾把它释放，`the_parser` 在 `parser.cc:58237` 清空，都早于翻译单元末尾的模板实例化。token sequence 必须拷贝自己的 token。
- 缓冲区里的 token 会被解析原地改写：改成 `CPP_TEMPLATE_ID`、`CPP_NESTED_NAME_SPECIFIER`、`CPP_DECLTYPE`、`CPP_PREPARSED_EXPR`，或标记 `purged_p`；`cp_lexer_new_from_tokens` 还会把范围后一个 token 暂时覆写成 `CPP_EOF`（`parser.cc:962-967`）。已经解析过的一段不再是原来的 token。
- 字符串字面量在 lex 时不拼接。C++ 前端传了 `C_LEX_STRING_NO_JOIN`（`parser.cc:773`），每个字符串 token 保留原始拼写，拼接和字符集转换发生在解析字符串字面量时（`parser.cc:4955`）。
- 数字和字符字面量在 lex 时已经转成常量，源码拼写没有了。
- 关键字在 lex 时确定（`parser.cc:1151-1160`）。事后造出来的标识符不会自动变成关键字 token。
- GCC 默认接受标识符里的 `$`，所以字面量里的 `$e` 是一个标识符 token，`${e}` 以标识符 `$` 开头。`$` 这组插值在捕获字面量时识别，不用改 lexer。这一条没有在侦察报告里核对行号。
- `^^` 在任何 C++26 模式下都会被 lex 成 `CPP_REFLECT_OP`，与 `-freflection` 无关（`libcpp/lex.cc:4378-4385`）。
- `CPP_PREPARSED_EXPR` 的 `u.value` 直接是一棵已建好的表达式树，`cp_parser_primary_expression` 在接受字面量的地方接受它（`parser.cc:6686`）。`\(e)` 的值 token 和实体 token 仿照它。
- 现有代码里没有在模板实例化期间解析 token 的先例。`DEFERRED_PARSE` 只在 `parser.cc` 内部解析，所有 `cp_parser_late_*` 都是 static。

## 8. 已知风险

1. **试探性解析期间的展开**。GCC 的 parser 会先按一种文法试着解析，失败则回滚 token 位置。回滚只恢复 token 位置，不撤销语义副作用，也不撤销对 token 的改写。对策：语句和声明位置的宏调用在进入试探性解析之前识别；表达式位置用 firewall，展开并解析一次后把整个调用折叠成一个 `CPP_PREPARSED_EXPR` token，回滚后重扫看到的是这一个 token。代价：展开不能只提供表达式的一部分；被放弃的试探分支里的宏调用照样求值并报硬错误。block scope 的 consteval block 本身就在 `cp_parser_statement` 的试探性声明解析里（`parser.cc:14637`），消费注入队列之前要先提交那次试探。影响 M3、M4、M7、M8。
2. **模板内的 consteval block 一律推迟**。只要词法上在任何模板里，包括不依赖模板参数的 block 和类模板的非模板成员函数里的 block，都不在解析时求值（`pt.cc:30464`）。M3 的目标上下文因此只含模板之外的代码，其余归 M6。
3. **注入需要嵌套的循环实例**。三个声明循环都在 `CPP_EOF` 处退出，压入的 lexer 喂不了同一个循环实例。消费队列时要在压入 lexer 之后另起一个循环实例，要求它停在 `CPP_EOF`，再弹出。嵌套实例会留下状态：`current_access_specifier`，以及 linkage 和 export 的标志。
4. **注入缓冲区必须永久保留，并且每次注入拷贝一份**。类内被注入的成员函数体、默认实参、NSDMI 只留下指向缓冲区的裸指针，要到最外层类结束时才解析，那时注入用的 lexer 早已弹出。缓冲区不能归压入的 lexer 所有，必须挂在 GC 根上，末尾留一个给 `CPP_EOF` 覆写的空位。解析会改写 token，所以同一个 token sequence 值注入两次要两份拷贝，值本身的存储不能直接交给 lexer。
5. **主 token 缓冲区在解析结束时释放**，实例化轮次之间还会运行 `ggc_collect`（`decl2.cc:5890`）。把 GC 阈值调大挡不住这次显式释放。
6. **括号扫描先于 parser 看到 `^^{` 和 `name!(`**。`cp_parser_cache_group`（类内成员函数体）、`cp_parser_cache_defarg`、`cp_parser_skip_to_closing_parenthesis_1` 等按括号配对预扫描 token，`()`、`[]`、`{}` 都计数。字面量里不配对的圆括号或方括号，只要出现在类内成员函数体或默认实参里，就会在 parser 看到之前被错误地切开。对策二选一：要求这些位置里三种括号都配对，或者教这些扫描函数把 `^^{ ... }` 和 `name!( ... )` 当作一个整体跳过。
7. **在实例化期间解析没有先例**。很多实例化发生在翻译单元解析完之后，那时全局 parser 已经销毁；解析中途触发的实例化则碰上一个状态任意的 parser。要为注入新建一个 parser，并把 `cp_parser_class_specifier` 尾部的延迟解析（默认实参、noexcept、NSDMI、函数体）抽出来，在 `finish_struct_1` 之后对被注入的成员再跑一遍，新 parser 要活到那时。实例化时模板参数不在作用域内，类型要通过 `\(info)` 带入。实例化时注入的成员没有模板信息，显式实例化、遍历成员的代码可能出问题（推断）。`the_parser` 是全局变量，pragma 处理会用它，所以序列里的 pragma token 直接拒绝。影响 M6、M9。
8. **接收者和表达式宏实参的 token 要在解析之前留底**。带接收者的调用和表达式宏都是先把一段 token 按表达式解析，再把同一段 token 的拷贝交给宏。主缓冲区里的 token 会被解析原地改写（`CPP_TEMPLATE_ID`、`CPP_NESTED_NAME_SPECIFIER`、`CPP_DECLTYPE`、`CPP_PREPARSED_EXPR`、`purged_p`），解析之后再去拷，拿到的不是源码里的 token。而解析一个后缀表达式之前并不知道后面有没有 `.name!`。要么在解析前就留底，要么先向前扫描找到 `!`。影响 M7、M8。
9. **同一段 token 被解析两遍**。接收者（以及表达式宏的实参）先为定范围或选声明解析一遍，树丢弃，副作用保留；展开结果里再解析一遍。lambda 的闭包类型、触发的模板实例化、警告都会出现两次。影响 M7、M8。
10. **表达式宏与原始 token 宏之间的选择要试探**。规则是"实参都能解析成表达式并且查找到带注解的声明"才走表达式宏，这要求先试着把实参按表达式解析，失败再退回原始 token。这次试探落在第 1 条的范围里，失败的那次解析的副作用撤不掉。影响 M8。
11. **表达式宏在重载决议之后展开**。选出声明时 parser 正停在调用表达式中间，可能还在试探性解析里；展开要在这个位置把一段新的 token 解析成表达式。调用依赖模板参数时，选声明和展开都推迟到实例化，这时要解析的不只是宏写的 token，还有用户写的实参 token，它们里面的名字要在实例化时的作用域里重新查找（第 7 条、第 16 条）。影响 M8。
12. **带 `macro_expr` 注解的函数只有声明、没有函数体**。它是一个真实的函数声明，可以被取地址、绑定到函数指针、不带 `!` 被调用。这些用法若不拦住，会留下一个链接时才报的未定义引用。影响 M8。
13. **`queue_injection` 在嵌套的常量求值里会被拒绝**，如果照搬 `define_aggregate` 的检查。block 体内局部 `constexpr` 变量的初始化器是另一次最外层求值，那里看不到所在的 consteval block。
14. **规范**。P4380R1 没有规范措辞，行为是从例子推断的，可以用 Compiler Explorer 上的 "barry prototypes" Clang 对照。`__macro` 关键字和插值拼写都是论文明说的占位，本项目的宏不用 `__macro`（第 3.2 节）。论文自己列了三个未解决问题：提前声明之后才注入的名字（§2.1）、克隆声明的 `noexcept`（§2.8）、常量宏实参的传递方式（§3.13）。
15. **对其他提案的依赖**。论文的宏例子大量使用 P2806 的 do 表达式，调试和报错用 P2758。前者 GCC 没有，测试要改写。
16. **函数模板实例化中的 block scope 注入**没有先例，论文也没有例子。实例化出的局部变量通过 `local_specializations` 查找，不通过绑定层，被注入的 token 按名字找不到它们（推断）。
17. **延迟解析的注入内容丢失诊断注记**。被注入的类内函数体在注入帧弹出之后才解析。"injected here" 的位置要绑在缓冲区上，不能绑在消费队列的动态范围上。
18. **`cp_parser_statement` 的 `saved_token_sentinel` 绑在 lexer 对象上**（`parser.cc:≈14355`）。在这个函数里处理宏调用，返回时 `parser->lexer` 必须还是同一个对象。

## 9. 设计上已经讨论并否决的方案

- **注入后回退 parser 重新解析**：否决。能回退的只有 token 位置，已生效的声明无法撤销，重新解析会得到重定义。排队方案利用的是"consteval block 求值时 parser 恰好停在 block 之后"这一事实，不需要回退。
- **整个翻译单元多遍编译**：否决。遍与遍之间只能传文本，反射值传不过去；第一遍在缺少注入内容时本身就可能编译失败。
- **把展开结果插进主 token 缓冲区**：否决。缓冲区是一个连续数组，大量裸指针指向它（lexer 的当前位置和保存的位置、各处的 `cp_token_cache`、parser 栈帧里的局部变量），插入会使它们失效。用独立缓冲区加压入的 lexer。
- **论文的整套宏设计**（`__macro` 声明、带类型的形参、宏模板、显式对象参数的成员宏、运算符宏、对表达式的查询函数）：不做。用户的理由：宏应当准确拿到编译器在源码里看到的东西，也就是 token。
- **原始 token 宏按接收者的类型查找**（成员宏、ADL）：否决。原始 token 宏只按名字查找，要按类型选择用 `macro_expr`。
- 2026-11-30 的讨论中提出后放弃的方案，未经用户同意不要恢复：
  - 编译器按顶层逗号把实参切成多个 `token_sequence`，连同花括号剥离、形参包、"最后一个形参取走剩余"。
  - 用 `std::meta::token` 形参表示已解析的表达式。
  - 接收者作为类的 `static consteval` 成员宏的第一个形参，按"成员、普通查找、类型所在 namespace"查找。
  - `[[=callable_by(op)]]` 加按 namespace 关联。
  - 调用处写 `t![0]`。
  - `macro_expr` 的 `impl` 按实参个数收多个 `std::meta::token` 或 `info` 形参。
- **`expr.!func(...)` 前缀标记**：讨论过把 `!` 放在成员名之前，好处是宏名可以是限定名或 template-id。否决：论文带接收者的调用写作 `obj.name!(...)`，与 `name!(...)` 一致，调用处的拼写以论文为准。
- **跟随 EDG 的 interpolator 拼写**（`\[...]`、`\[: :]`、`\{ }`、`\val( )`、`\str( )`）：否决。以目标论文的插值符为准：`\(e)` 按类型分派，覆盖了这些拼写各自的用途；论文的等价拼写 `${e}` / `$e` 也做。

## 10. 协议

- `gcc/` 下的代码是 GPLv3-or-later，修改必须以同样的协议发布。
- libstdc++ 和 libgcc 是 GPLv3 加 GCC Runtime Library Exception，`<meta>` 的修改沿用带例外的文件头。
- 保留原有版权声明和 COPYING 文件，README 写明这是 GCC 的修改版。
- 只发源码时，公开托管即满足义务。
- 发布二进制时适用 GPLv3 第 6 条：在同一处提供构建该二进制所用确切版本的对应源码（打 tag），附 COPYING 和 COPYING.RUNTIME；若静态链接了 GMP、MPFR、MPC，其 LGPL 要求同时适用。

## 11. 待定

未定：

- 排队的注入何时生效。论文没有说。默认做法见第 3.1 节（发出调用的那次最外层常量求值结束后立即注入），待用 "barry prototypes" 核对。
- 表达式宏的 `impl` 收到 token 而不是已解析的表达式，这是默认做法，待用户确认。
- 表达式宏的运算符形式要做，已定；操作数的传法（`receiver` 为空，`args` 是各操作数的 token 以逗号连接）是默认，待用户确认。
- `expr->name!(...)` 是否要让宏能区分 `.` 和 `->`。
- 不带 `!` 的普通调用选中了带 `macro_expr` 注解的函数时怎样处理。定案里没有规定。
- 第 3 节里其余标为"未说明"的默认做法，逐条用 "barry prototypes" 核对。
- 是否现在就在 GitHub 上公开 fork `gcc-mirror/gcc`。

已定：

- `$e` / `${e}` 要做，放在 M2 的最后（用户 2026-11-30 决定）。
- `class(metafn)`：`metafn` 收原型类的反射，返回 `token_sequence`，作为真正的 `Name` 的类体（用户 2026-11-30 定案，见第 3.4 节）。
- 宏的设计：签名固定的原始 token 宏加 `macro_expr` 表达式宏，用户 2026-11-30 定案，见第 3.2 节。
- 多参数切分：编译器不切分，括号里的全部 token 作为 `args` 传入，宏自己切，库提供 `split_commas`。
- 表达式位置遇到试探性解析时的策略：用 M2/M3 侦察报告给出的做法，tentative firewall 加 `CPP_PREPARSED_EXPR`（第 8 节第 1 条）。
- 3.3 的四个函数在论文里有没有对应物：已核对，P4380R1 没有取回函数体、默认实参或初始化器 token 的函数，四个函数保留为本项目扩展。
