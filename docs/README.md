# 项目阅读指南

这是一门小型静态类型语言的编译器：输入 `.lm` 源文件，输出 Linux x86-64 ELF。词法和语法分析使用 Flex/Bison；AST、语义检查、LLVM IR 生成、工具链驱动及运行时由本项目实现。

## 课程提交文档

- [grammar.ebnf](grammar.ebnf) 描述完整语法及词法规则。
- [design.md](design.md) 介绍编译器设计、实现、运行时和验证。
- [optimization.md](optimization.md) 包含任务二实验报告及复现命令。

文件安排依据 [课程提交指南](https://ipads.sjtu.edu.cn/courses/compilers/labs/handin.html)。

## 建议阅读顺序

| 顺序 | 文档 | 要解决的问题 |
| --- | --- | --- |
| 1 | [上手与调试](getting-started.md) | 如何构建、运行程序、查看中间结果？ |
| 2 | [示例逐阶段导读](walkthrough.md) | 同一个程序怎样经过各个阶段？ |
| 3 | [架构与源码导航](architecture.md) | 每个模块负责什么，数据如何传递？ |
| 4 | [静态语义](semantics.md) | 类型、转换、初始化、复制、递归规则是什么？ |
| 5 | [词法、文法与 AST](frontend.md) | Flex/Bison 自动生成什么，自己写什么？ |
| 6 | [完整 EBNF](grammar.md) | 如何把语法概览对应到 parser.y？ |
| 7 | [LLVM 后端与 ABI](backend.md) | 怎么生成机器码，如何调用运行时？ |
| 8 | [测试与开发指南](development.md) | 如何修改实现、验证并定位问题？ |
| 9 | [课程要求对应表](requirements.md) | 哪些要求已有实现，哪些还没验收？ |

语言设计入口是根目录 [design.md](../design.md)，进度与历史验证记录在 [plan.md](../plan.md)。理解当前行为应优先读规范和代码，历史记录描述的是当时状态。

## 当前范围

已实现整数、浮点、布尔、ASCII 字符串、函数、递归、控制流、一维定长数组、结构体和有序 `parallel map`。扩展覆盖确定性并行和自写中端优化。

公开算法套件 algorithms-public-r1 已接入镜像测试。内存采用进程生命周期区域，临时值保留到退出。详细限制见 [架构文档](architecture.md)。

## 先认识这些术语

- **token**：扫描器识别的词法单元，例如名称、数字、加号。
- **AST**：抽象语法树，记录“这是乘法，其左右子表达式是什么”。
- **sema / Checked**：语义检查及其结果，回答名字绑定到谁、表达式是什么类型。
- **LLVM IR**：交给工具链生成机器码的中间代码，可以导出为 `.ll` 阅读。
- **ABI**：生成代码和运行时交换参数、结果的约定；此项目统一使用 i64 表示。
- **runtime**：随产物链接的支持库，程序运行时负责输入输出、检查和并行调度。

中端优化的 pass 顺序、开关与行为保证见 [optimization.md](optimization.md)。

实验记录见 [中端优化实验报告](reports/middle-optimization-report.md)，包含实现、实例、验证结果与课程验收对照。
