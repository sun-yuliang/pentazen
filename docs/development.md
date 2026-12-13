# 构建与测试

**中文** / [English](development.en.md) · [项目首页](../README.md) · [算法图解](https://sun-yuliang.github.io/pentazen/) · [接入棋盘](protocol.md) · [引擎设计](architecture.md) · [Gomocup 2021](gomocup-2021.md)

PentaZen 支持在 Windows 和 Linux 上原生构建。准备 C++20 编译器、CMake 3.25 或更新版本和 Ninja。构建时会先编译并运行本机的棋形生成器。默认启用测试，需要 Python 3.10 或更新版本。运行时不需要 Python、棋形文件或模型权重。

## Windows

使用 PowerShell 7，在仓库根目录按需选择下列命令。调试版需要 Visual Studio 2022 的 x64 C++ 工具，发布版使用 MSYS2 UCRT64 的 GCC。确保 `cmake`、`ninja`、`python` 和发布版所需的 `g++` 在 PATH 中。完整检查还需要 PATH 中的 clang-format 22。

```powershell
./build.ps1 debug
./build.ps1 release
./build.ps1 release-20
```

调试版脚本在子进程中加载 Visual Studio 开发环境。发布版采用静态链接。每项预设有独立的输出目录。

| 预设 | 棋盘 | 程序 |
| :--- | :--- | :--- |
| `debug` | 15 × 15 | `out/build/debug/pbrain-PentaZen.exe` |
| `release` | 15 × 15 | `out/build/release/pbrain-PentaZen.exe` |
| `release-20` | 20 × 20 | `out/build/release-20/pbrain-PentaZen.exe` |

`./build.ps1 release build` 只配置和编译。`test` 使用已构建的程序运行测试，`check` 检查 C++ 格式，`format` 格式化源码，`run` 启动程序。省略操作时依次构建、检查格式和测试。

```powershell
'START 15','INFO rule 1','BEGIN','END' | ./build.ps1 release run
'START 20','BEGIN','END' | ./build.ps1 release-20 run
```

两次开局分别应输出 `7,7` 和 `10,10`。协议中的坐标从零开始。

## 直接使用 CMake

在 Linux 的 GCC 环境，或 Windows 已配置编译器的终端中，从仓库根目录执行下列命令。要构建 20 路版，把三处 `release` 一起换成 `release-20`。

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

只需要引擎时，可以关闭测试和 Python 查找，单独指定输出目录。

```sh
cmake -S . -B out/engine -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build out/engine --target pbrain-PentaZen
cmake --install out/engine --prefix out/install
```

[构建规则](../cmake/Patterns.cmake) 通过 Windows 资源或 Linux 只读数据段嵌入棋形表。15 路的两张表共约 8 MiB，20 路的自由表约 168 MiB。生成器、表、测试和中间文件留在 `out/`。复制程序到其他目录时，只需复制安装目录 `bin/` 中的引擎。

## 测试范围

| 测试 | 主要检查 |
| :--- | :--- |
| [棋盘与规则](../tests/game/board_test.cpp) | 四个方向的线段边界、58 组历史开局、固定种子的落子与回退、长连、双三、双四、规则切换和实战胜着。 |
| [搜索](../tests/search/search_test.cpp) | 候选去重、强制攻防、连续冲四、固定深度的分数与主变化、多线程停止和棋盘恢复。 |
| [置换表](../tests/search/transposition_table_test.cpp) | 同桶替换、缓存年龄计数回绕、分数上下界、跨层读取胜负距离。 |
| [时钟](../tests/search/time_control_test.cpp) | 每手和全局预算、稳定着法的时间折扣、着法变化后的预算恢复。 |
| [协议进程](../tests/protocol/interactive.py) | 通过标准输入输出逐行交互，验证刷新、重复坐标、非法参数、整盘载入、Swap2、退出和意外断流。 |
| [棋形表](../tests/check_patterns.cmake) | 比对原版生成器输出的 SHA-256，覆盖所有长度和占位组合。 |

```sh
ctest --preset debug -N
ctest --preset debug -R "undo|renju|protocol"
ctest --preset release -R "fixed_depth|vcf|cache_distance|forced_moves"
ctest --preset release-20 -R "fixed_depth|vcf|cache_distance|forced_moves"
cmake --build --preset debug --target format-check
```

[持续集成配置](../.github/workflows/ci.yml) 在 Windows 和 Linux 上执行构建及功能检查。测试只使用固定输入、局面和单步请求，不依赖其他引擎。

### 搜索结果核对

检查重构前后的搜索行为时，`fixed_depth` 使用[第一个历史开局](../tests/fixtures/openings.txt)、单线程和 4 MiB 置换表。测试只取完成第 4 层时的报告，随后停止搜索并撤销回复。测量参考值时使用的引擎源码与重构前的 `95ac179` 一致。耗时、每秒节点数和多线程完成顺序随机器负载变化，不参与对照。

| 棋盘 | 估值 | 累计节点数 | 主变化 |
| :--- | ---: | ---: | :--- |
| 15 × 15 | −55 | 838 | `d5 e6 f3 e4` |
| 20 × 20 | −70 | 545 | `e6 g8 g7 h7` |

`vcf` 使用同一文件第 25 行的开局，把相对坐标的原点固定为 `8,8`。在两种棋盘上，完成第 2 层时都应搜索到第 6 手，报告 `+v9` 和主变化 `b10 e13 c8 c7 d8 e8`。这项检查覆盖连续冲四时威胁与应手的拼接顺序。可以在图解中[逐步查看这两次冲四](https://sun-yuliang.github.io/pentazen/#vcf)。

### 棋形表校验

参考棋形表取自 [`e5b599a` 的生成器](https://github.com/sun-yuliang/pentazen/tree/e5b599a3b2a1e6a0401648d4d65d4d101a924a49/src/pattern)。按长度递增、同一长度内编码递增输出行。每行用小端序写入一个棋形字和按最低位在前排列的落点字，补零到棋盘边长加一个字。跳过未使用的末尾空行。15 路文件先放自由表，再放标准表。

### 复现实战最后一手

完成 15 路发布版构建后，在仓库根目录执行以下命令。程序读取[官方对局转录](../tests/fixtures/pen_slo.txt)，留出最后一手让 PentaZen 自己选择。交换后引擎执白，因此黑子标为 `2`，白子标为 `1`。

```powershell
$moves = (Get-Content tests/fixtures/pen_slo.txt -Raw).Trim() -split '\s+'
$board = for ($i = 0; $i -lt $moves.Count - 1; ++$i) {
    $x = [int]$moves[$i][0] - [int][char]'a'
    $y = [int]$moves[$i].Substring(1) - 1
    $owner = 2 - $i % 2
    "$x,$y,$owner"
}
@('START 15', 'INFO rule 1', 'BOARD') + $board + @('DONE', 'END') | ./build.ps1 release run
```

最后一行应为 `6,7`，即 G8。搜索消息中的 `+v1` 表示当前方可以一步取胜。也可以直接运行 `ctest --preset release -R pentazen.gomocup`。

## 代码约定

C++20 代码使用 [clang-format 22](../.clang-format) 和[编辑器配置](../.editorconfig)。函数和文件名用小写下划线，类型和枚举项用大驼峰，局部变量和参数用小驼峰。私有成员加尾部下划线，编译期常量用大写下划线，项目宏加 `PENTAZEN_` 前缀。

头文件用 `#pragma once`，应能单独包含。源文件先包含对应头文件，再引入其他项目、标准库和平台依赖。英文注释说明调用前提、所有权和位布局。公开接口用 `///` 写清约定。协议输入先校验再修改棋盘，搜索中用 `ScopedMove` 管理临时落子。

用[棋盘图](../tests/game/diagram.h) 描述局部战术，`X` 代表黑子，`O` 代表白子，`.` 代表空点，`*` 标记待检查的空点。若测试依赖落子顺序，直接提供着法序列。新增测试在[测试入口](../tests/test_main.cpp) 和 [CTest 配置](../tests/CMakeLists.txt) 中登记。

### 双语文档

中英文文档按主题配对，中文首页是 `README.md`，英文首页是 `docs/README.en.md`。[算法图解](https://sun-yuliang.github.io/pentazen/) 由 GitHub Pages 从 `main` 分支的 `/docs` 目录发布。`docs/.nojekyll` 让网页按原样发布。本地预览时，用浏览器打开 `docs/index.html` 或 `docs/en.html`。其余页面使用 `docs/<主题>.md` 和 `docs/<主题>.en.md`。修改内容时同步两种语言，并核对页首的语言切换、同语言导航和小节链接。
