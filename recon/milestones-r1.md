# 里程碑骨架（目标 P4380R1）

2026-11-30 定。这是重写计划第 3、4 节和改写测试草稿的依据。论文章节号指 P4380R1。

## 开关

| 开关 | 内容 | 依赖 |
|---|---|---|
| `-ftoken-injection` | 论文的直接注入部分：字面量、`token` / `token_sequence`、插值、库 API、`queue_injection`、注解 hook、声明克隆 | `-freflection` |
| `-fproc-macro` | 宏：原始 token 宏 `name!(...)`、`expr.name!(...)`，以及 `macro_expr` 表达式宏 | `-ftoken-injection` |
| `-ftoken-reflections` | 本项目扩展：`default_argument_of`、`default_initializer_of`、`member_initializers_of`、`function_body_of` | `-ftoken-injection` |
| `-fmetaclass` | 本项目扩展：`class(metafn) Name { }` | `-freflection` |
| `-fsplice-ctor-dtor` | 本项目扩展：`[:ctor:](...)`、`obj.[:dtor:]()` | `-freflection` |

## 论文内容

| 编号 | 内容 | 论文章节 | 依赖 | 出口例子 |
|---|---|---|---|---|
| M0 | 环境与基线。已完成 | | | |
| M1 | token sequence 作为值，内部表示。`^^{ }` 捕获，自有 token 拷贝，按类型分派的 `\(e)`，`id`，相等比较，调试打印。值暂时是 `std::meta::info` 的一个种类。进行中 | §2 开头 | M0 | 构造、插值、比较、打印 |
| M2 | 类型模型与库。标量 `std::meta::token`，类 `std::meta::token_sequence`；下标、`size`、`subseq`、迭代、`+`、`+=`、`==`；`id`、`str_lit`、`tokenize`、`stringize`、`list_builder`；`token_kind_of`、`identifier_of`、`operator_of`、`punctuator_of`、`symbol_of`；`\(e...)` 与 `\(e...; sep)`；`constexpr_print_str(stringize(ts))`；最后做等价的插值拼写 `${e}` 和 `$e`（`$e` 只用于单个标识符表达式），`\$e` 表示以 `$` 开头的普通标识符（§4.2，用户 2026-11-30 决定要做） | §2 开头、§2.11、§4.1 | M1 | §2 开头的 `poem` 断言 |
| M3 | 排队注入。`queue_injection(ts)` 注入当前上下文（非模板的类体、namespace、函数体），`queue_injection(ns, ts)` 注入指定 namespace；注入位置诊断链 | §2.1、§2.3、§2.4 | M1 | §2.3 literal testing、§2.4 iterator interface 的非模板部分 |
| M4 | 宏，**偏离论文，用户 2026-11-30 定案**。宏是普通的 consteval 函数，签名固定为 `consteval auto name(std::meta::token_sequence receiver, std::meta::token_sequence args) -> std::meta::token_sequence`，没有 `__macro` 声明。`name!(...)`（也可用 `[]`、`{}`）：`receiver` 是空 sequence，`args` 是括号内的全部 token，原样、不切分、不解析；括号只要求自身配对。编译器按普通名字查找找到 `name`（可以是限定名），求值，把返回的 token 当场解析；语句、声明、表达式三种位置。实参的切分和解析由宏自己做，库以后提供工具（如按顶层逗号切分）。不保证只求值一次。在模板里实参是 token，不依赖模板参数，解析模板时展开，展开结果是普通的模板代码。同一机制对用户开放为 `std::meta::immediate_injection(ts)`（本项目扩展，用户 2026-11-30 定名，开关 `-ftoken-injection`）：调用时立刻把 token 在触发这次求值的位置解析，调用返回前生效，同一次求值里后面的代码看得到注入的声明；可用位置与 `queue_injection(ts)` 相同。“返回前生效”是主会话按名字定的默认 | §3、§3.1 无类型版、§3.4、§3.6、§3.11、§3.12 | M3 | `fwd`、`assert_eq`、`λ`、`defer`、`using_`、`define_op`、`vec` |
| M5 | 宏的配套设施。`macro_expansion_context()`；`source_text_of`、`source_location_of`（作用于 `token_sequence`）；库函数 `split_commas(token_sequence) -> std::vector<token_sequence>`，在顶层逗号处切分，`()`、`[]`、`{}` 内的不算（论文 §3.12 给出了用 token API 写的实现）；带选项 `split_commas(ts, {.angle_brackets = true})` 时 `<>` 也算括号，`>>` 算两个闭括号，不区分模板尖括号和比较运算符，由写宏的人自己选（用户 2026-12-01 加）。宏的签名要求放宽为“能用 `(token_sequence receiver, token_sequence args)` 两个实参调用”，可以有带默认实参的额外形参，默认实参在展开处求值，例如 `std::meta::info where = std::meta::macro_expansion_context()`（用户 2026-12-01） | §3.2、§3.3、§3.12 | M4 | 断言宏，失败时打印 `source_text_of` 得到的原文 |
| M6 | 模板。模板内的字面量与插值；类模板实例化时的 consteval block 注入，需要在实例化期间解析 token（可行性已验证，见 `recon/spike-late-parse.md`）。宏本身不依赖这一项 | §2.1、§2.7、§3.1 | M3、M5 | `fwd` 在模板内使用、§2.1 type erasure |
| M7 | 带接收者的宏调用，**偏离论文，用户 2026-11-30 定案**。`expr.name!(...)` 和 `expr->name!(...)`：`receiver` 是点号（或箭头）左边那个后缀表达式的 token，原样传入；`a + b.f!()` 的接收者是 `b`，`a.b.f!()` 的是 `a.b`。为了确定接收者的范围，编译器先把它当普通表达式解析一遍，然后取这段 token 的拷贝传给宏，已建好的表达式树丢弃（这一遍解析的副作用保留）。`->` 形式时 `receiver` 仍是箭头左边的 token，另由宏自己决定是否解引用；是否需要让宏区分 `.` 和 `->` 未定。`name` 按普通名字查找，不看接收者的类型，不是成员查找，因此在模板里接收者类型依赖模板参数时也是解析模板时直接展开。宏名限定为简单标识符 | §3.10 | M4 | `Logger` 的 `log.debug!(...)`，按本项目写法改写；模板内对依赖类型对象调用 |
| M8 | 表达式宏，用于按类型重载，**偏离论文，用户 2026-11-30 定案**。在一个普通函数声明（可以是成员函数、函数模板，可以声明在类外）上加注解 `[[=std::meta::macro_expr(^^impl)]]`，返回类型必须写 `decltype(auto)`，不需要函数体。调用写作 `f!(a, b)` 或 `obj.f!(a, b)`：实参按普通表达式解析，按普通函数调用做查找和重载决议（成员查找、ADL、模板推导都照常），只用来选出声明，不做实参转换。选中的声明带注解时，求值 `impl(receiver, args)`，`impl` 的签名和 M4 的宏相同（`receiver` 是点号左边的 token，没有就是空；`args` 是括号里的全部 token，不切分），返回的 token 当场解析成一个表达式，它的类型就是调用的类型。输入输出都只能是表达式。调用依赖模板参数时推迟到实例化再选声明和展开（依赖 M6 的实例化期间解析）。查找顺序：`name!(...)` 的实参都能解析成表达式且查找到带注解的声明时走本项，否则走 M4 / M7 的原始 token 宏。`impl` 收到的是 token 而不是已解析的表达式，是主会话按“宏拿到源码里写的东西”这条原则选的默认，用户未逐条确认。运算符形式也做（用户 2026-11-30：暂时按此做，想法还需打磨）：注解加在 `operator` 声明上，调用处照常写运算符、不写 `!`，重载决议选中带注解的声明时展开，`receiver` 为空，`args` 是各操作数的 token 以逗号连接 | §3.1 带类型版、§3.7、§3.10 | M6、M7 | 同名 `debug` 按实参类型选不同实现；`Logger` 的成员 `debug` 声明在类外 |
| M9 | 注解 hook。`on_complete(r)`、`on_template_defined(r)`、`inject_members(r)` | §2.2、§2.5、§2.6、§2.10 | M3、M6 | §2.6 `Eq`、§2.10 bitmask |
| M10 | 声明克隆。`declaration_of`、`clone_naming`、`make_override`、`make_noexcept`、`template_parameter_list_for`、`template_argument_list_for`、`argument_list_for`、`forwarding_call_for` | §2.7、§2.8、§2.9、§4.1 | M6 | §2.7 logging vector、§2.8 mocking |

## 本项目扩展

| 编号 | 内容 | 依赖 | 出口例子 |
|---|---|---|---|
| X1 | token 反射（计划 §3.3），开关 `-ftoken-reflections`。`default_argument_of(parameter)`、`default_initializer_of(member)` 返回 `token_sequence`。函数体改为两层（用户 2026-12-01 定）：`function_body_of(fn) -> info` 返回函数体的反射，范围严格按标准的 function-body（成员初始化列表加复合语句，或整个函数 try 块），`= default`、`= delete`、无定义时抛异常；作用在它上面的内建函数 `body_tokens_of(body) -> token_sequence`（复合语句，含外层 `{}`）和 `member_initializers_of(body) -> std::vector<std::pair<info, token_sequence>>`（成员的反射，初始化 token 含外层 `()` 或 `{}`）。基类初始化时第一项是基类的反射，委托构造时是被委托的构造函数的反射（用户定）；后两个函数的名字、无初始化列表时返回空 vector，是主会话定的默认。`declaration_tokens_of` 提出后取消。类的定义按同样的两层设计（用户 2026-12-01）：`class_definition_of(cls) -> info`，`member_specification_tokens_of(def) -> token_sequence`（花括号里面的成员声明，不含花括号；模板返回原样 token，实例返回它实际来自的那个定义，含偏特化和显式特化）。按成员拆开的 `member_declarations_of` 用户决定暂不考虑 | M2 | 取出函数体包一层日志后注入成另一个函数；搬运成员初始化器和构造函数初始化列表 |
| X2 | `class(metafn) Name { }` / `struct(metafn)`，**用户 2026-11-30 定案**。签名 `consteval auto metafn(std::meta::info proto) -> std::meta::token_sequence`。编译器把写出的 `{ ... }` 先解析成一个隐藏的原型类，把原型类的反射传给 `metafn`，再把返回的 token 当作真正的 `Name` 的类体解析；`Name` 始终是同一个真实的类。不采用“返回新类的反射”：排队注入在 `metafn` 返回时还没生效，`define_aggregate` 只能定义数据成员。括号里是表达式，要求能用 `info` 调用并返回 `token_sequence`，因此可以写函数模板的特化 `struct(with_mixins<A, B>) Name { }`（用户 2026-12-01）；宏调用按表达式位置展开，`!<...>` 不是宏的括号形式。细则（2026-11-30）：原型类是独立的类型，指向它的反射插入返回的类体后仍指原型类，编译器不做替换（用户定）；要得到最终的 `Name` 须按名字写，原型类的 `identifier_of` 是 `Name`；X1 按 token 取出的内容按名字重新解析，指向最终的类；M10 的 `declaration_of` 返回的是按语义克隆的声明描述（`info`，不是 token），其中的类型仍指原型类；`class(a, b) Name` 从左到右串联，前一个的输出解析成新的隐藏原型类传给后一个（用户定）；`class(metafn) Name;` 报错，普通前向声明照常；类模板在 M6 之后支持（用户 2026-11-30 改定）：每次实例化时实例化原型类、运行 `metafn`、在实例化期间解析返回的 token | M3 | P0707 的 `interface` |
| X3 | 对模板的查询（用户 2026-11-30 定范围）：反射模板形参（种类、名字、是否是包、默认实参），`requires` 子句和 `noexcept` 说明按 token 返回。只是查询，用于手动拼接克隆函数模板。不做“模板进、模板出”：`metafn` 不接收未实例化的类模板，未实例化模板的成员枚举不在范围内（用户认为太难，放弃）。可行性试验 `recon/spike-template-reflect.md` 进行中，其中关于样板成员和依赖类型插回的两问只作参考 | M2 | 手动克隆一个函数模板 |
| X4（以后，开工前先和用户讨论） | 本机动态库形式的元函数（用户 2026-11-30 提出，类似 Rust 过程宏的实现方式）。用一个开关加载主机平台的动态库；`std::meta::native_call(^^fn, ts)` 在编译期调用库里的函数：输入 token 转成文本传入，函数在运行时语境里执行，返回的文本切成 `token_sequence`。接口传函数的反射而不是名字字符串（用户定）。函数签名限制为简单的 C 接口，因为声明按目标平台理解而库按主机平台编译。用户的目标用例：编译期编译 shader 并嵌入。GCC 的 `-fplugin` 在本构建中可用，但不需要走它 | M4 | 编译期调用外部工具生成代码 |
| X5 | 拼接构造函数和析构函数（用户 2026-12-01；P2996 把这一点留到以后）。开关 `-fsplice-ctor-dtor`。`[:ctor:](args...)` 是用该构造函数直接初始化的纯右值；`obj.[:dtor:]()` 是显式析构函数调用。与 token 注入无关，可独立并行 | `-freflection` | 用反射选定一个构造函数来构造对象；显式调用析构函数 |

## 不做

- modules / PCH 的流式化，mangling。
- 论文的整套宏设计：`__macro` 声明、带类型的形参（实参按表达式解析并转换、保留表达式身份、只求值一次）、宏模板、显式对象参数的成员宏、运算符宏、对表达式的查询函数（`type_of`、`operands_of` 等）。用户的理由：宏应当准确拿到编译器在源码里看到的东西，也就是 token。
- 编译器替宏切分实参。括号里的全部内容作为一个 `token_sequence` 传入，由宏自己切。
- 原始 token 宏按接收者的类型查找（成员宏、ADL）。原始 token 宏只按名字查找；要按类型选择用 M8 的 `macro_expr`。
- 以下方案在 2026-11-30 的讨论中提出后放弃，未经用户同意不要恢复：编译器按顶层逗号切成多个 `token_sequence` 实参（含花括号剥离、形参包、“最后一个形参取走剩余”）；`std::meta::token` 形参表示已解析的表达式；接收者作为类的 `static consteval` 成员宏的第一个形参并按“成员、普通查找、类型所在 namespace”查找；`[[=callable_by(op)]]` 加按 namespace 关联；`t![0]`；`macro_expr` 的 `impl` 按实参个数收多个 `std::meta::token` 或 `info` 形参。
- §3.5 `try_`（依赖 do expressions）。
- §3.13 conditional data members，留到全部里程碑之后评估。

## 顺序（用户 2026-11-30 定）

1. M3 合并到 M2 上。
2. 主线：M4（M5 并入，一起做），M7，M8。宏这条线不依赖 M6。
3. M6：用户 2026-12-01 让一个 subagent 先做初步调查并实现最基本的类模板例子（单独工作树）；更进一步的范围仍先问用户。
4. X2：先非模板的类；类模板开工前先问用户。类模板采用“每次实例化变换一次”：实例化原型类，运行 `metafn`，在实例化期间把返回的 token 解析成该特化的类体，依赖 M6。
5. M10 用户 2026-12-01 决定现在做（包装和转发比搬运代码块更稳，声明克隆是对应的工具），在单独工作树并行。M9 仍暂不做：用户还没有想好，未经用户同意不要开工。

并行、不挡主线：X1（单独工作树 `/opt/p3294/gcc-d`）。

模板相关的全部搁置（用户 2026-11-30：都非常困难，先等一等）：X3 的模板查询、样板成员枚举、“模板进、模板出”（用户指出主模板的样板对不上显式特化和偏特化）。试验代码留在 `spike-template-reflect` 分支，不合并。M6 和 X2 的类模板支持做到时先问用户。

M5 的三个函数（`split_commas`、`source_text_of`、`macro_expansion_context`）都做成编译器内建的元函数，不用库里的 constexpr 代码实现（用户：常量求值更快）。

## 相对旧计划的对应关系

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


## 2026-12-01 追加决定

- **X4 `native_call` 开始做**（用户）：签名 `std::string_view fn(std::string_view)`，定义在另一个翻译单元，由构建系统编成宿主动态库，用 `-fnative-macro-lib=` 传给编译器；配套 CMake 函数 `target_native_macros`，之后随发布一起提供。用户强调：动机不只是速度，而是有些事情在常量求值里根本做不到（读文件、调外部工具）；这应当是一份独立的提案。分支 `x4-native-call`（gcc-b）。
- **接收者形式的查找顺序改为成员优先**（用户同意）：对象的类里有这个名字就走成员，否则才是非限定查找到的 raw-token 宏，再否则是带标注的自由函数。此前全局 raw-token 宏会抢在成员前面。
- **`obj.ns::name!(...)`**（用户同意）：点号后的限定名后跟 `!` 时按普通限定查找找宏。
- **token sequence 常量的 `name!`**（用户提出）：`name` 是 `token_sequence` 类型的常量时，`name!` 就地展开为它的 token。
- **仓库**：`.agent-toolkit` 不进仓库（用户），已从历史中清除。论文作者写用户和 Claude。

## 2026-12-01 追加决定（第二批，用户逐条答复）

- M6：`break`/`continue` 与访问说明符两处要修；模板参数可按名字在 token 里用（保持）；注入出错一律硬错误，不做替换失败；不依赖模板参数的块仍按实例化运行，可在不改语义的前提下缓存求值结果。
- 运算符形式：左操作数作 `receiver`，右操作数作 `args`（与 `a.f!(b)` 一致）；一元运算符操作数作 `receiver`。
- 类里的静态 raw-token 宏只允许 `C::m!()`，不允许 `c.m!()`（用户：不想要更多歧义）。
- `name!`：token sequence 常量优先于同名宏。`two! * 3;` 作语句报错可接受。
- 表达式宏参数的第一次解析什么都允许，无副作用由用户保证，否则未定义。
- X2 `class(metafn)`：模板和非模板版本都做。
- M9 标注钩子：不需要，不做。
- `member_initializers_of`：委托构造函数的条目第一项返回类的反射，不返回目标构造函数。
- `base_clause_tokens_of` 对特化返回原文（保持）；新增 `class_key_of`（枚举）。
- 接收者与表达式宏参数带解析缓存：仍是可读的 token，整段原样使用时复用解析结果。
- 仓库公开；论文署名 Yiran Wang 与 Claude。

## 2026-12-02 决定：接收者形式只匹配宏（取代 12-01 的“成员优先”）

用户：“普通函数和普通函数匹配，宏和宏匹配，成员是否优先不重要，要保证的是 v.size!() 先查成员，接着才是外面的，所以静态成员宏在比较前面。”

- `obj.name!(...)` 只考虑宏：先查对象的类及其基类里名为 `name` 的宏成员（带 `macro_expr` 标注的成员函数、可作 raw-token 宏的静态 consteval 成员函数）；普通成员函数、数据成员视为不存在。找到就用，不再往外找；带标注的成员只在带标注的重载之间做决议。
- 类里没有宏成员时，再查外层：非限定查找到的 raw-token 宏，然后是带标注的自由函数（非限定查找 + ADL）。
- 取代 12-01 的两条：“类里有这个名字就走成员，不回退”和“静态 raw-token 成员宏只允许 `C::m!()`”。现在 `c.m!()` 可用，`C::m!()` 照旧。
- 实现决定（主会话，用户已授权实现细节）：模板里接收者依赖模板参数时，表达式位置的调用整体推迟到实例化再查找和展开，消除模板体与注入 token 之间的不一致。
- 用户补充（12-02）：模板里的宏调用要完全对齐手写代码的逻辑——普通调用在实例化时才决定的，宏调用也在实例化时才查找和展开。接收者依赖模板参数时，语句位置和表达式位置都推迟；接收者不依赖时照旧在定义处展开（对应非依赖名字在定义处绑定）。

## 2026-12-02 决定：依赖宏调用之后的代码一并推迟（用户选“做法二”）

- 模板里遇到接收者依赖模板参数的宏调用时，把这个调用和它所在代码块里后面的全部 token（到该块的 `}` 为止）一起保存，实例化时再一起解析。宏之前的代码照常在定义时解析和检查。
- 解决：`t.decl!(k); return k;`、唯一的 `return` 在展开里（“有没有 return”的检查改到实例化时）。
- 不解决：外层宏声明在模板之后（找不到宏本身）。
- 代价（已向用户说明）：推迟部分在定义时不检查；其中非依赖名字在实例化处查找；每次实例化重新解析。
- 实现决定（主会话）：推迟的 token 在实例化时交给普通解析流程，此时宏调用已不依赖，走非模板路径；因此展开结果仍须是完整表达式或完整语句，模板与非模板规则一致，不放开“半截展开”。
- 在集成分支成为新主线之后实现。

## 2026-12-02 决定：宏展开改为拼接（取代“完整单元”规则）

- 用户：“我认为这个应该放开，我要模仿的就是宏，没有理由不放开。”
- raw-token 宏（含接收者形式）和 token sequence 常量的 `name!`：展开结果直接拼进调用处的 token 流，像 C 宏一样，可以是半个表达式或半条语句。模板与非模板一致。后果：`two! * 3`（`two` 为 `^^{ 1 + 1 }`）得 4，宏作者需自己加括号。
- 表达式宏（`macro_expr`）也拼接（用户纠正：“这个只是用于重载决议，你不能假设最后是什么”）：重载决议只选出实现，展开结果拼回调用处，替换调用的全部 token（含接收者）；运算符形式替换整个运算符表达式的 token 后从头接着解析。
- 推迟区域（依赖宏调用之后的代码）里 `typename`、`template` 允许但不要求；文档说明。
- 论文要写明：推迟代码块剩余部分是部分放弃两阶段查找，是限制，目前没有更好的方法；之后若有类似特性，大概率也会部分放弃两阶段查找。
- 取代：12-02 早些时候主会话的“推迟区域仍要求完整单元”的实现决定，以及 seq 变量“表达式里是一个完整表达式”的规则。
- 运算符形式（12-02 讨论后定）：所有运算符都拼接，与调用形式一致。规则：宏的选择按展开之前的解析结果做出；展开拼接之后解析成什么都不回头推翻已做的决定（不重新选择、不诊断“操作数变了”）。写宏的人在表达式里应自行加括号。操作数整段原样使用时复用解析缓存，连续的运算符宏保持线性；展开里新出现的运算符可以再次选中宏（递归展开），设深度上限。

## 2026-12-02 决定：不带括号的宏调用

- 用户：`expr.macro!` 视为 `expr.macro!()`，先按 `expr.macro!()` 匹配，找不到再是 `expr.macro!`。动机：模仿 Rust，`auto r = result.await!.unwrap_or_ret!();`。
- 实现解释（主会话）：`expr.name!` 后面不是 `(`/`[`/`{` 时，按空参数的接收者调用查找（只匹配宏、宏成员优先、依赖时推迟、拼接）；找不到任何宏时，若对象的类有名为 `name` 的静态 constexpr `token_sequence` 成员，就把它的 token 拼在 `name!` 的位置（`obj.getter!` → `obj.get()`）。不带接收者的 `name!`：找到宏函数就是 `name!()`，找到 token sequence 变量就是原来的拼接。
- `!` 与 `=` 的空格：`x.name! != y`（`!` 后有空格）是不带括号的宏调用再比较；`x.name!= y`（`!` 紧贴 `=`）词法分析为 `!=`，是普通比较；`x.name! = y` 是宏调用再赋值。
- 协程示例用两个宏（用户：宏不可能知道该 return 还是 co_return）：`unwrap_or_return!()` 与 `unwrap_or_co_return!()`；`auto r = result.await!.unwrap_or_co_return!();`。
- `1.plus!(2)` 不支持（`1.plus` 被词法分析成一个 pp-number），用户接受：写 `(1).plus!(2)` 或 `1 .plus!(2)`。

## 2026-12-02 X2 完成后的决定

- X2 `class(metafn)` 非模板与模板版本已实现（分支 x2-metaclass）。类模板的原型是每次实例化时带着绑定的模板参数把类体重新解析一遍（与 M6 相同），不是隐藏模板的真正实例化；原型类体到实例化才检查，`template_of(proto)` 报错。
- 原型放进保留的隐藏作用域（用户提议）：命名空间作用域的类放在 `ns::__details_metafunction_generated::__N::Name`（内部链接，每个原型一个编号子命名空间）；类内的类用保留名字的隐藏嵌套类作外壳。原型的标识符不变（元函数靠 `identifier_of(proto)` 写构造函数等）。名字查找和 `members_of` 都看不到这些作用域。解决原型与真实类名字修饰相同的问题。

## 2026-12-02 决定：模板里的运算符宏（第 3 种）与花括号规则

- 问题：模板里依赖模板参数的运算符表达式没有 `!` 标记，定义时按普通依赖表达式解析成树；实例化时才发现选中运算符宏，已无 token 可拼接，只能整体替换，与非模板代码结果不同。
- 用户选第 3 种：定义模板时为每条语句记下 token 范围；实例化时若某条语句里选中了运算符宏，放弃这条语句及其后已建的树，从该语句的 token 起带着绑定的模板参数重新解析（此时拼接）。没有用到运算符宏的模板照常两阶段检查。做不通则退回运算符宏整体替换。
- ODR：同一特化在两个翻译单元中若可见的运算符宏不同，函数体不同而符号相同，属非良构不要求诊断；与普通模板中重载集不同的情况相同，写进论文的弱点一章。
- 花括号规则（用户：宏调用结束一个实体再开始新实体应当禁止）：一次展开里的花括号必须自身配对，不能关掉调用处已打开的块，也不能留下未关的块；违反报错。圆括号、方括号仍可不配对，分号照常允许。
- 在 X2 与本轮合并完成后的新主线上实现。
