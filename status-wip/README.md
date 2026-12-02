# 项目状态（2026-12-02，第二次关机前，最终版）

上一版（关机前第一次写的）已经过时；这一版是全部做完之后的状态。分支只用来保存状态，不需要合并。

## 全部完成并核实

- **GCC 主线** `token-injection` = `e086a38d8ff`，diff 在 main 的 `gcc-patches/merged-mainline.diff`。测试全部没有失败：token-injection 2044（12 个预期失败）、decorators 269、token-reflections 61、splice-ctor-dtor 75、GCC 反射测试 4968、expansion-stmt 1897、modules 12639。
- 这一轮合进主线的：装饰器语法（含花括号初始化列表）、装饰器宏、`std::meta::decorator_result`（含模板上的用法和 `on_instantiation`）、注解在替换后保留、类模板成员和成员模板的 void 装饰器、拼接私有成员函数不检查访问、`deannotate`、`annotate(..., allow_duplicates)`、`at_runtime`、上游 `template for` 内部错误的修复（PR127131）、变参成员模板反射作模板实参的内部错误修复。
- **发布**：[snapshot-2026-12-02d](https://github.com/YiRanMushroom/cpp-token-injection/releases/tag/snapshot-2026-12-02d)（dc6917caf7d，Linux 和 Windows 都验证过，附论文 PDF）。比它多的只有最后那个内部错误的修复。
- **main 分支**：支持库（10 个测试，`ti::hashable`/`ti::formattable` 三种位置都可用）、mixin 示例（`vector_mixin` 用模板处理函数）、性能测试套件 `bench/`（结果在 `bench/results/` 和论文里）、论文 29 页。
- **GCC 上游**：PR127131 已发评论和补丁；还没发到 gcc-patches 邮件列表。

## 需要你决定的（我没有定）

1. **原型的实体 token 要不要替换为最终实体**，与你早先的决定 X2 冲突，详见 `recon/milestones-r1.md` 最后一节。
   - X2：替换型装饰器结果里的 `\(proto)` 仍指向原型，要指最终的类就写类名。
   - 第六批合并时，合并代理已经对“template 之后”的装饰器做了替换（为了让隐藏友元能被找到），这和 X2 部分冲突。
   - 修 bug 的代理把替换扩展到了普通类和成员（`/opt/p3294/gcc-c` 分支 `proto-entity-tokens-remap`），会让 3 个按 X2 写的测试失败，所以没合。
   - 选项：保留 X2（撤回或明确 template 之后那部分是例外），或放弃 X2（合并那个分支，改 3 个测试和支持库的注释）。

## 你不在时我按你的风格做的决定（请看一遍，可以推翻）

- `at_runtime` 只做成普通函数；默认不去重；语句里名字的查找作用域与 `define_outside` 一致（consteval 块所在的命名空间，或被装饰声明所在的命名空间）。
- 替换后注解保留：结果里没有同名同种类的实体时丢弃并警告；被 `deannotate` 的注解在替换后保持移除。
- 返回结果的装饰器和装饰器宏里调用 `queue_injection` 报错（应改用 `add_members` / `define_outside`）。
- 类模板特化完成时的顺序：类自己的结果操作 → 成员的 void 装饰器 → 类自己的 void 装饰器。
- 性能测试没有再花 1.5 小时安静重跑：已有数据是在 24 核、负载约 2 的机器上逐个编译、按 CPU 时间测的。需要时 `bash bench/run_all.sh /opt/p3294/scratch/bench/gen` 一条命令重跑。
- mixin 日志用 `identifier_of(target)` 而不是 `display_string_of(target)`（后者是两百多字符的完整签名）。

## 之后要讨论的问题

1. token 搬家与卫生性：redirect/replace_token 复制目标函数体，用到私有名字或依赖 `std` 内查找的都失败。
2. 两阶段查找部分放弃（最大的开放问题）；纯词法模式是候选方向。
3. annotate/deannotate 的状态性：之前算出的值不更新；跨翻译单元不一致是不诊断的 ODR 问题。
4. 装饰器宏的限制：块作用域、template 之后、模板化实体中不支持。
5. 类模板成员只支持 void 装饰器；替换型、嵌套类、成员类模板、成员 typedef 不能装饰。
6. 函数参数：注解可以，`@` 装饰器不能解析，`annotate` 不能作用于参数。
7. `token_sequence` 不是结构化类型，`decorator_result` 里 token 用 info 存。
8. 拼接函数调用整个不检查访问（包括参数的拷贝构造）；`template [: r :]<...>()` 仍检查。
9. 装饰的类模板（逐实例化原型）仍是“参数绑定后重新解析”，没改成按模板代码解析。
10. 结构化原生接口：`invoke` 不能调需要显式模板实参的函数；直接用 C 表时异常会让编译器崩溃。
11. 性能：生成量小时 1.2–1.6 倍；`println!` 这种解析输入的宏 7.8 倍，慢在常量求值；改造现有函数 2.3–3.2 倍。常量求值的速度是主要瓶颈。
12. 上游：是否把 PR127131 的补丁发到 gcc-patches；diag2 措辞变化来自 metalib 带来的 GCC 补丁，是否也提交上游。
13. mixin 示例里为那个内部错误加的 trampoline 现在可以去掉了（主线已修）。
