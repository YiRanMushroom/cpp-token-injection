# 项目状态（2026-12-02 早上，关机前）

这个分支只用来保存关机前的状态，不需要合并到 main。`*.diff` 是 WSL 里各个未合并 GCC 分支相对主线 `token-injection`（a35b6f74241）的 diff，作为备份；真正的分支在本机 WSL 的 `/opt/p3294/gcc*` 里。

## 已经完成并核实的

- **GCC 主线** `token-injection` = `a35b6f74241`（`gcc-patches/merged-mainline.diff`，main 分支上）。测试：token-injection 2036、decorators 185、token-reflections 61、splice-ctor-dtor 75、modules 12639，没有失败。包含：包实参与折叠中的运算符宏、逗号和调用运算符宏、模块里的 token 序列和宏状态、`\(x)` 转换为 info、结构化原生接口 v2（invoke、lookup、error_at、depend_on_file、句柄去重）、编译期 `error_at`/`warning_at`/`note_at` 和 `entity_of`/`constant_of`、第二轮组合测试修复、`std::meta::annotate`、`queue_injection(cls, seq)`、`-fdecorator-eager-instantiation`（默认关闭）。
- **main 分支**：双模式 metalib、单头文件支持库 `support/token_injection.hpp`（主线编译器上 9/9 测试通过）、cppsyn 头文件版、mixin 示例（`examples/mixin/`）、论文（28 页）、决策记录 `recon/milestones-r1.md`。
- **GCC 上游**：`template for` 的内部错误已在 PR127131 发了评论和补丁（https://gcc.gnu.org/bugzilla/show_bug.cgi?id=127131#c2 ），还没发到 gcc-patches 邮件列表。

## 关机时正在进行、没做完的

| 工作 | 位置 | 状态 |
|---|---|---|
| 第六批合并 | `/opt/p3294/gcc` 分支 `integration-6`（118e5f2ee6e） | 已合 `fix-template-for-ice`、`template-member-decorators`（只合到 a01a6d23df4）；**还没合 `decorator-grammar`**（冲突最大：要和 annotate、成员装饰器、eager 选项整合） |
| 装饰器语法、装饰器宏、`decorator_result`、注解在替换后保留 | `/opt/p3294/gcc-int` 分支 `decorator-grammar`（cbda9b58e55） | 完成，我核实过 decorators 188；等合并。备份 `decorator-grammar.diff`（相对 combo2-fixes 之后的主线三点 diff） |
| 类模板成员装饰器、拼接私有成员函数不检查访问 | `/opt/p3294/gcc-c` 分支 `template-member-decorators` | 完成并核实；最后一个提交 571d454bc43（注解加到类模板上）按你的决定**不合并** |
| `template for` 内部错误修复 + diag2 期望更新 | `/opt/p3294/gcc-b` 分支 `fix-template-for-ice`（234c998dd0a） | 完成并核实，已合进 integration-6 |
| `deannotate`、`annotate(..., allow_duplicates)`、`at_runtime(seq, allow_duplicates = true)` | `/opt/p3294/gcc-d` 分支 `annotate-extras`（f33a30642d2） | 代理已提交，**我还没核实**，等第七批合并 |
| 性能测试 | main 仓库 `bench/`（未提交，草稿放在这个分支） | 之前 WSL 只有 4 核且负载很高，计时作废；要在机器空闲时用 `bench/run_all.sh` 重跑 |
| 阶段性 release a35b6f74241 | Linux 包 `/opt/p3294/scratch/gcc-token-injection-a35b6f74241-x86_64-linux.tar.xz` | Linux 包已打好；Windows 构建被关机打断，需重跑 `J=8 bash /opt/p3294/win/build-win.sh /opt/p3294/gcc-rel` |
| mixin 示例 | `examples/mixin/` | `vector_mixin` 改用 `template <std::meta::info target>` 处理函数（要等成员模板装饰器进主线） |

## 回来后接着做的顺序

1. 第六批合并：在 `integration-6` 上合 `decorator-grammar` 并整合（per-specialization `define_outside` 在 eager 选项下允许；annotate 加的注解也要在替换后保留；成员装饰器 + 花括号装饰器 + decorator_result 一起测），跑全部测试，快进 `token-injection`。
2. 核实并合 `annotate-extras`（第七批）。
3. mixin 示例改写法；支持库里 `ti::hashable` 改成写在 template 前、用 `define_outside` + `on_instantiation`。
4. 机器空闲时重跑性能测试，写进论文。
5. 打 Linux 和 Windows 包，发 release（附 PDF）。
6. 论文和 README：装饰器宏、`decorator_result`、`deannotate`/`at_runtime`、diag2 那句话（GCC 反射测试有一处有意的措辞变化，来自 metalib 的补丁）、性能数据。

## 你不在时我按你的风格做的决定（请确认）

- `at_runtime` 只做成普通函数，没有放进 `decorator_result`（装饰器里直接调用再返回 `keep()`）；它不声明可见实体，所以逐实例化装饰器也能用。
- 替换后注解保留：结果里没有同名同种类的实体时，注解丢弃并给警告。
- 整合时：per-specialization 的 `define_outside` 只在 `-fdecorator-eager-instantiation` 下允许（与命名空间注入同一规则）；`on_instantiation` 挂的装饰器服从“只能改自己的类”。
- mixin 中 pattern 成员模板到特化成员模板按名字对应（没有专门的查询）。

## 之后要讨论和解决的问题

1. **token 搬家与卫生性**：redirect/replace_token 复制目标函数体，凡是用到私有名字或依赖 `std` 内查找的都失败（mixin 示例里有实例）。这是论文的核心弱点之一，是否还有补救方向。
2. **两阶段查找部分放弃**：仍是最大的开放问题；纯词法模式（`-fmacro-lookup=lexical`）是候选的另一条路。
3. **annotate 的状态性**：`annotate`/`deannotate` 之前算出的值不会更新；跨翻译单元不一致是不诊断的 ODR 问题。要不要更强的规则。
4. **装饰器宏的限制**：现在不支持块作用域、template 之后、模板化实体中。要不要支持。
5. **类模板成员的装饰器**：只支持 void 装饰器；替换型、嵌套类、成员类模板、成员 typedef 不能装饰。
6. **函数参数**：`[[=v]]` 注解可以，`@` 装饰器不能解析，`annotate` 不能作用于参数。
7. **pattern 成员模板到特化成员模板**没有查询（现在靠名字）。
8. **`token_sequence` 不是结构化类型**（有私有成员），所以 `decorator_result` 里的 token 用 info 存。要不要把 `token_sequence` 做成结构化类型。
9. **拼接函数调用的访问检查**：现在整个调用都不检查（包括参数的拷贝构造）；`template [: r :]<...>()` 仍检查。规则要不要细化。
10. **装饰的类模板**（逐实例化原型）仍是“参数绑定后重新解析”，没改成“按模板代码解析再代入”。
11. **结构化原生接口**：`invoke` 不能调需要显式模板实参的函数；直接用 C 表的原生函数抛异常会让编译器崩溃；v2 在 Windows 上没测。
12. **性能**：你对效率悲观；要等安静重跑的数据。已知的粗测：20 个装饰器时推迟的 `add_members` 只解析一次原型，比每个都返回 token 序列快。
13. **新的编译器内部错误**：注入的函数模板里用“定义在类外的成员函数模板”的反射作模板实参会崩溃（`/opt/p3294/scratch/mixin/bug-ice-member-template-nttp.C` CASE 5），还没修。
14. **上游**：是否把 PR127131 的补丁发到 gcc-patches；diag2 措辞变化来自 metalib 的两个 GCC 补丁，是否也提交上游。
