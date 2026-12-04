# Loom 编译器设计与实现

本文对应课程提交指南要求的编译器设计文档。Loom 源文件使用 `.lm` 后缀，目标为 Linux x86-64 原生 ELF。实现语言为 C++17，构建由 CMake 驱动。

## 语言与静态语义

Loom 支持 int64、有限 binary64 float、bool、ASCII 字符串、一维定长数组和具名结构体。变量通过可变 `var` 声明，支持词法作用域、分支、循环、函数和递归。文法见 [grammar.ebnf](grammar.ebnf)，精确规则见 [semantics.md](semantics.md)。

类型在编译期确定。算术和赋值位置允许 int 提升为 float，函数标量参数、返回值及比较要求精确类型。bool 独立于数值类型。数组与结构体采用深复制的值语义。直接或间接递归环中的每个函数必须在定义前声明原型，多文件的声明顺序由命令行参数顺序确定。

语义检查覆盖名称解析、类型、合法赋值目标、明确初始化、返回路径与并行限制。分支汇合时只保留所有可继续执行路径均已初始化的变量，循环分析采用保守策略。

## 编译流水线

```text
.lm → Flex → token → Bison → AST → sema::Checked
    → LLVM IR → 可选自写优化 → Clang + runtime → ELF
```

| 模块 | 实现职责 |
| --- | --- |
| src/frontend | Flex 正则扫描器和 Bison LALR parser，语义动作构造 AST |
| src/ast | 独立节点结构、所有权及源码区间，支持 JSON 导出 |
| src/sema | 符号表、作用域、类型与控制流检查、调用图分析 |
| src/ir | 从检查结果生成 LLVM IR，自写优化与 DOT CFG 导出 |
| src/backend | 临时目录、工具进程、链接与产物发布 |
| src/driver | 命令行模式、文件读取及错误出口 |
| runtime | 运算检查、字符串、复合值、I/O 和线程池 |

AST 通过 unique_ptr 管理节点生命周期。Checked 借用 AST 地址，记录表达式类型、绑定编号、提升位置、参数和捕获信息，因此 AST 保持存活到代码生成结束。前端实例拥有独立扫描状态，源码区间携带文件、行、列及字节偏移。

## IR、ABI 与工具边界

局部变量和循环计数器的栈槽统一放在所属函数入口。分支与循环生成基本块，短路表达式通过跳转和 phi 合并值。表达式及实参从左到右求值，赋值先计算并检查目标位置，再计算右值。

生成代码与运行时统一通过 i64 ABI 交换值。int 使用原值，bool 使用 0/1，float 使用 binary64 位模式，字符串和复合对象使用指针句柄。静态类型决定所调用的运行时接口。复合对象记录字段及复制标记，字符串不可修改。

Clang 负责 LLVM IR 到机器码及链接，后端使用 O0。前端、语义分析、IR 生成和中端优化由项目实现。优化前后仅调用 LLVM verify 检查 IR，算法和实验见 [optimization.md](optimization.md)。

## 运行时与确定性并行

整数算术检查溢出和除零，浮点运算检查除零和非有限结果，数组访问及子串检查边界。运行时异常沿生成代码展开，在入口捕获后输出 stderr 诊断并返回非零状态。

`parallel map` 将并行体提升为回调函数，环境对象传递捕获值。输入元素、下标和捕获值在并行体中只读。调用图上的副作用闭包拒绝直接或间接 I/O 及嵌套并行，辅助函数的复合参数深复制。

运行时通过 std::thread、任务队列、互斥锁和条件变量实现固定线程池。工作者领取独立下标并写预分配结果槽，调用者等待全部任务结束，结果保持输入顺序。多项失败时传播最小输入下标的错误。`LAB_THREADS` 配置 1..1024 个工作线程，默认 1。

## 使用、评测与边界

```bash
bash setup.sh
bash build.sh
build/labc --check features/core.lm
bash compile.sh features/core.lm out/core
LAB_THREADS=4 bash run.sh out/core
LAB_SUBMISSION_TESTS=1 bash tests/in-image.sh
```

开发在本地进行，自动回归在课程依赖镜像中从源码重新构建。CTest 检查前端、O0/O1 原生执行与优化。课程 grader 根据 compilerlab.yaml 检查功能，并使用 algorithms-public-r1 运行前缀表达式求值和合并有序数组两题。最近完整验证为 CTest 5/5 和公开算法 20/20 通过，正式成绩由课程 CI 判定。

源语言诊断返回 1，工具链或文件错误返回 2。默认 AST/token 导出只执行前端，完整语义检查使用 --check 或编译模式。工具启动通过 exec 参数传递，成功产物原子发布。

当前对象区域保存临时值直到进程退出，持续分配可能累积内存。初始化及非终止分析较保守，优化面向本项目生成的 LLVM 子集，浮点运行时算术保留调用。源码入口和阅读路线见 [README.md](README.md)。

文档准备依据 [课程提交指南](https://ipads.sjtu.edu.cn/courses/compilers/labs/handin.html)。
