![PentaZen · Sun Yuliang 开发的 C++20 五子棋与连珠引擎](docs/assets/pentazen.svg)

<p align="center">
  <strong>中文</strong> / <a href="docs/README.en.md">English</a> ·
  <a href="#gomocup-2021-战绩">战绩</a> ·
  <a href="#快速开始">快速开始</a> ·
  <a href="https://sun-yuliang.github.io/pentazen/">算法图解</a> ·
  <a href="docs/protocol.md">接入棋盘</a> ·
  <a href="docs/architecture.md">引擎设计</a> ·
  <a href="docs/development.md">构建与测试</a>
</p>

**PentaZen** 是 Sun Yuliang 开发的 C++20 五子棋与连珠引擎。它用棋形表识别攻防要点，再通过多线程搜索选择下一手。棋形表随程序一起编译，运行时只需一个可执行文件。

## Gomocup 2021 战绩

PentaZen 获得 **Swap2 实验组季军**，在标准甲组和连珠组均列第 5。四个常规组共 1,920 局，**1,499 胜、31 和、390 负**，没有超时或程序错误。

| 组别 | 名次 | 胜 | 和 | 负 | 得分率 |
| :--- | ---: | ---: | ---: | ---: | ---: |
| 快棋 · Fastgame | **6 / 48** | 1,001 | 0 | 127 | 88.7% |
| 连珠 · Renju | **5 / 12** | 187 | 10 | 67 | 72.7% |
| 标准甲组 · Standard 1 | **5 / 12** | 158 | 21 | 85 | 63.8% |
| 自由甲组 · Freestyle 1 | **7 / 12** | 153 | 0 | 111 | 58.0% |

得分率按胜一局得 1 分、和一局得半分计算。Swap2 实验组单独计分。

[赛事官方回顾](https://gomocup.org/results/gomocup-result-2021/) · [成绩与棋谱](docs/gomocup-2021.md)

## 快速开始

在 Windows 或 Linux 上准备 C++20 编译器、CMake 3.25 以上版本和 Ninja。默认启用测试，还需要 Python 3.10 以上版本。在仓库根目录运行下面三条命令，构建并测试 15 路引擎。

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

运行 `out/build/release/pbrain-PentaZen`，Windows 下加 `.exe`。依次输入下面三行，程序会回复 `OK`，输出以 `MESSAGE` 开头的搜索信息，然后走在棋盘中心 `7,7`。

```text
START 15
INFO rule 1
BEGIN
```

输入 `END` 退出。要在图形棋盘里下棋，可将程序加载到支持 [Gomocup 协议](docs/protocol.md) 的客户端中。

| 棋盘 | 构建预设 | 可选规则 |
| :--- | :--- | :--- |
| 15 × 15 | `release` 或 `debug` | 自由 `0`、标准 `1`、连珠 `4`，支持 Swap2 开局 |
| 20 × 20 | `release-20` | 自由 `0` |

要构建 20 路版本，将上面三条命令中的 `release` 换成 `release-20`。运行后输入 `START 20` 和 `BEGIN`，应收到中心着法 `10,10`。

在 Windows 上也可以用 `./build.ps1 release` 一次完成构建、格式检查和测试。工具链配置和无需 Python 的构建方式见[开发指南](docs/development.md)。

## 引擎怎样选择下一手

在 15 路自由五子棋中，双方依次走了 G8、H7、J10、H9。只往前看两手时，黑棋首选 H8，既能接上两路黑子，又能切断白棋。算到第 6 层，引擎改选了 H10。

![第 6 层的两条变化，数字表示落子顺序。左图白 6 挡住黑棋并做出活三，右图黑 1 封住白棋的一端。](docs/assets/depth-six.svg)

数字标出接下来的 6 手，正分表示引擎看好黑棋。左图白 6 走 G6，挡住黑棋的同时做出斜向活三，黑方估值只剩 +11。右图黑 1 先走 H10，封住白棋纵线的一端，黑方估值为 +76。

打开[算法与策略图解](https://sun-yuliang.github.io/pentazen/)，从同一个开局出发，试着[算一遍局面分数](https://sun-yuliang.github.io/pentazen/#evaluation)、[调换搜索顺序](https://sun-yuliang.github.io/pentazen/#search)，再看[加深搜索后首选怎样变化](https://sun-yuliang.github.io/pentazen/#time)。

- 想在自己的棋盘上复现这次搜索，见[载入局面与解读输出](docs/protocol.md#读懂搜索输出)。
- 想跟着代码走一遍，见[引擎设计](docs/architecture.md)，从收到坐标一直读到搜索线程交出结果。
- 想核对改动有没有影响引擎，见[固定深度搜索与连续冲四测试](docs/development.md#搜索结果核对)。

---

本仓库在 PentaZen 0.4.18 源码基础上用 C++20 重构了棋盘、线程和协议处理，沿用原有的棋形权重与搜索方法。[版本说明](docs/gomocup-2021.md#版本范围)
