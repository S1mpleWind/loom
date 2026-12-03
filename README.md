# Loom

课程编译器项目，当前已接入 C++17 的 Flex/Bison 前端、静态语义分析、LLVM IR、原生 ELF 后端及有序并行运行时。语言设计见 [design.md](design.md)，阶段安排见 [plan.md](plan.md)，已落地文法与接口见 [docs/frontend.md](docs/frontend.md)。

## 关于 Loom

Loom 是为编译原理课程设计的静态类型编译型语言。名字取自英文“织机”，以编织的意象表达并行计算与有序结果的结合。

- 支持有符号 64 位 `int`、有限 binary64 `float`、`bool`、ASCII 字符串、一维数组和具名结构体。
- 使用可变 `var` 绑定和词法作用域，在编译期检查类型、初始化与返回路径。算术和赋值位置允许 `int` 提升为 `float`，`bool` 独立于数值类型。
- 支持函数、前置原型与递归，数组和结构体采用深复制的值语义。
- `parallel map` 独立计算各输入元素，等待完成后按输入顺序返回结果。捕获值只读，编译器拒绝并行体中的直接或间接 I/O。
- 编译器通过 Flex/Bison 构建 AST，经静态语义分析生成 LLVM IR，并编译为 Linux x86-64 原生程序。`-O1` 启用自写中端优化。

```text
def main() -> void {
    var input: int[] = range(5);
    var squares: int[] = parallel map (i, x in input) {
        yield x * x;
    };
    for (var value: int in squares) {
        print(string(value));
        print(" ");
    }
    print("\n");
}
```

输出为 `0 1 4 9 16`。源文件使用 `.toy` 扩展名，编译命令为 `bash compile.sh example.toy out/example`，运行命令为 `LAB_THREADS=4 bash run.sh out/example`。

## 从哪里开始读

完整阅读路线见 [docs/README.md](docs/README.md)。建议先看[上手与调试](docs/getting-started.md)，运行[带注释的导读程序](examples/tutorial/walkthrough.toy)，再读[逐阶段导读](docs/walkthrough.md)和[架构导航](docs/architecture.md)。

## 本地开发

本地需要 C++17 编译器、CMake >= 3.16、Flex >= 2.6、Bison >= 3.8、m4 和 Clang。Python 3 用于镜像中的回归测试。

```bash
# Ubuntu 上首次准备本地依赖，按需执行：
sudo apt-get install build-essential cmake flex bison m4 clang
bash build.sh

# 本地调试：查看 token 和 AST。
build/labc --dump-tokens examples/frontend/full.toy
build/labc --dump-ast examples/frontend/full.toy
mkdir -p out
build/labc --dump-ast --no-locations -o out/tree.json examples/frontend/full.toy
```

`labc` 接受多个源文件，保留输入顺序，输出一个 JSON 文档。默认输出 AST；所有文件解析成功后才写出结果。词法/语法错误返回 1，命令行、文件或内部错误返回 2，成功返回 0。诊断写入 stderr。

默认 AST 导出仅解析语法；完整编译使用：

```bash
build/labc --check features/core.toy
build/labc --emit-llvm -o out/core.ll features/core.toy
bash compile.sh features/core.toy out/core
LAB_THREADS=4 bash run.sh out/core
```

已实现规则见 [docs/semantics.md](docs/semantics.md)，编译链路与 ABI 见 [docs/backend.md](docs/backend.md)。支持 `float`、算术/赋值中的 `int → float` 提升，以及递归函数前置原型。两道必做题的源程序在 `algorithms/`。提交接口测试会运行课程公开套件 `algorithms-public-r1`。

## 中端优化

自写优化算法、前后 CFG 导出和验证方式见 [docs/optimization.md](docs/optimization.md)。使用 `build/labc --compile -O1 -o out/core features/core.toy` 或 `LAB_OPT_LEVEL=1 bash compile.sh features/core.toy out/core` 启用。

## 镜像测试

开发和构建留在本地；自动回归测试使用课程镜像：

```bash
bash tests/in-image.sh
# 另跑课程提交接口、自声明功能及并行计时探针：
LAB_SUBMISSION_TESTS=1 bash tests/in-image.sh
```

脚本首次使用 `materials/Dockerfile` 构建 `compilerlab-frontend:test`，传入干净源码，在镜像中安装前端依赖、重新构建并运行 CTest。不会挂载或执行本地编译产物。

需要运行中的 Linux Docker 引擎。WSL 用户须启动 Docker Desktop 并启用该发行版集成。可以用 `DOCKER` 指定客户端路径、用 `LAB_TEST_IMAGE` 指定兼容的课程测试镜像。未能启动 Docker 不算测试通过。

镜像内的三个测试入口为：

- `frontend_cli`：Python 标准库回归测试，检查 AST 结构、优先级、转义、诊断、多文件和命令行行为。
- `frontend_api`：C++ API 测试，检查重复解析、错误后重新解析及并发独立 scanner/parser 实例。
- `native_compiler`：语义反例、真实 ELF、运行时边界与不同线程数的有序并行回归。

## 代码组织

- `src/frontend/lexer.l`：正规表达式和词法状态。
- `src/frontend/parser.y`：Bison 文法，动作只构造 AST。
- `src/ast/`：AST、源码范围、JSON 导出。
- `src/sema/`：名字解析、类型、初始化、返回路径及并行安全检查。
- `src/ir/`、`src/backend/`：LLVM IR 与工具链驱动。
- `runtime/`：字符串、复合值和自建线程池。
- `src/driver/`：`labc` 命令行入口。
- `tests/`：前端测试与镜像入口。
- `materials/`：课程提供的模板和评测材料，独立保留。
