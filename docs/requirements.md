# 课程能力与实现对应

依据根目录《2026编译原理课程实验要求.pdf》（2026-10-16 修订）。此表记录实现位置，不代替课程最终验收。

| 要求 | 实现 | 回归入口 |
| --- | --- | --- |
| 静态类型、明确转换（3–5 页），增加 float 扩展 | `src/sema/check.cpp`、`docs/semantics.md` | types_and_names、initialization_and_returns、float_static_errors |
| int64、ASCII 字符串、bool（6–8 页），附加 binary64 float | `runtime/runtime.cpp`、`src/ir/emit.cpp` | int64_arithmetic_and_bool、strings_and_input、runtime_boundaries |
| 从左到右与短路 | LLVM 分支、phi 与顺序发出调用 | short_circuit、order_and_value_semantics |
| 初始化及至少三层词法作用域 | 作用域栈、分支初始化状态合并 | scopes_and_control_flow、initialization_and_returns |
| 分支、运行时循环、函数及直接递归 | LLVM 基本块、函数与调用 | recursion_multifile_and_order、scopes_and_control_flow |
| 一维定长数组、自定义复合值 | 具名 struct、带长度对象、深复制 | defaults_empty_and_struct_return、struct_errors |
| 字符输入、输出、拼接、相等、子串 | runtime 的 `lab_*` 接口 | strings_and_input、non_ascii_input、runtime_boundaries |
| 正则 lexer、CFG 生成 parser（9–10 页） | `lexer.l`、`parser.y`、Flex/Bison | frontend_cli、frontend_api，Bison 冲突视为构建错误 |
| AST、语义分析、代码生成及定位 | 独立 AST/sema/ir/backend；SourceSpan | 所有三个 CTest 组 |
| 三选一：确定性并行（11 页 4.1 节） | 静态捕获限制、调用图、自建线程池、有序槽与等待 | parallel_captures_and_order、parallel_rejections、parallel_error_order |
| 可配置并行度及空输入 | `LAB_THREADS=1..1024`，默认 1 | empty_parallel、invalid_thread_config |
| 提交脚本与功能声明 | 四个 shell 脚本、`compilerlab.yaml`、课程 CI 配置 | `tests/submission-in-image.sh` |
| 必做算法及课程最终验收 | 前缀表达式求值、合并有序数组 | algorithms-public-r1，两题各 10 个公开用例；最终成绩以课程 CI 为准 |

运行原生回归：`LAB_SUBMISSION_TESTS=1 bash tests/in-image.sh`。
该入口读取课程资料中的 `public-tests/suite.yaml`，使用同一版本的 grader。

词法规则及正规表达式生成自动机的说明见 [frontend.md](frontend.md)；精确静态语义见 [semantics.md](semantics.md)；ABI、代码生成和并行运行时见 [backend.md](backend.md)。

## 课程 grader 的具体功能用例

`compilerlab.yaml` 现包含综合原生/递归/并行、浮点、三层作用域与控制流、ASCII 输入及 EOF、字符串操作、结构体/数组值复制，以及带注释的导读程序。静态反例覆盖 Bool 数值运算、未初始化读取、递归缺原型和辅助函数间接 I/O。

运行时错误及并行边界由 `tests/compiler_test.py` 覆盖：课程资料 9e43511 起也支持在功能声明中使用 `kind: runtime_error`。连续小 map 回归覆盖完成等待的生命周期；它不能替代对同步协议的推理或证明所有调度都安全。

## 中端优化分支

`experiment/middle-optimizations` 按 PDF 第 4.2 节实现自写跨块常量传播、分支裁剪、不可达删除、死代码消除及副作用分析。`--emit-llvm` 和 `--emit-cfg` 配合 -O0/-O1 导出前后 LLVM IR 和 DOT 图。LLVM 仅参与 IR 校验。实现和复现说明见 [中端优化](optimization.md)，验证结果见 [实验报告](reports/middle-optimization-report.md)。
