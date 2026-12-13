# Gomocup 2021 成绩与棋谱

**中文** / [English](gomocup-2021.en.md) · [项目首页](../README.md) · [算法图解](https://sun-yuliang.github.io/pentazen/) · [接入棋盘](protocol.md) · [引擎设计](architecture.md) · [构建与测试](development.md)

2021 年 5 月 14 日至 16 日，PentaZen 参加了四个常规组和一个独立的实验组。官方回顾将搜索与估值更新、多线程、Swap2 和部分 Yixin-Board 指令列为 PentaZen 当年的改进。

[第 22 届赛事回顾](https://gomocup.org/results/gomocup-result-2021/) · [官方下载包](https://gomocup.org/static/tournaments/2021/results/gomocup2021results.zip)

## 四个常规组

在官方压缩包中，进入下表所列目录。`ratings.txt` 给出正式名次和等级分。`_result.txt` 分别记录两种先后手的战绩，两项相加就是首页使用的胜、和、负数。还可以按引擎名筛选 `result.pgn` 中的结果逐局复核。

| 目录 | 引擎名 | 名次 | 组内等级分 | 胜 | 和 | 负 | 局数 |
| :--- | :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `Fastgame` | `PENTAZEN21.20` | 6 / 48 | 2,286 | 499 + 502 | 0 | 65 + 62 | 1,128 |
| `Renju` | `PENTAZEN21.15` | 5 / 12 | 1,882 | 96 + 91 | 2 + 8 | 34 + 33 | 264 |
| `Standard1` | `PENTAZEN21.15` | 5 / 12 | 1,731 | 89 + 69 | 10 + 11 | 33 + 52 | 264 |
| `Freestyle1` | `PENTAZEN21.20` | 7 / 12 | 1,669 | 71 + 82 | 0 | 61 + 50 | 264 |

四组共 1,920 局，`timeouts` 与 `errors` 均为 0。榜单按各组的 Elo 等级分排序，直接比较不同组的等级分没有意义。首页列出的得分率按 `(胜局 + 和局 × 0.5) / 总局数` 计算，四舍五入到小数点后一位。

- **快棋**在 20 路棋盘进行，每手 5 秒，全局 120 秒。PentaZen 对其余 47 款引擎各下 24 局。
- **自由甲组**同样使用 20 路棋盘，五子或以上即胜。**标准甲组**使用 15 路棋盘，须恰好五连。**连珠组**另有黑方禁手。这三组每手上限 300 秒，全局 1,000 秒。

## 实验组

实验组采用 Swap2 开局，5 款引擎在各自的硬件上进行双循环，每局 90 分钟。官方回顾给出的前三名为 KataGomo、AlphaGomoku（Kozarzewski）、PentaZen。实验组与常规组使用不同赛制，首页没有合并两类赛事的局数。

[回归测试棋谱](../tests/fixtures/pen_slo.txt) 来自官方压缩包中的 `Experimental/pen_slo.html`。可按[开发指南](development.md#复现实战最后一手)在当前引擎上复现最后一手。

## 版本范围

战绩属于当年的参赛程序。重构从 [2021 年 5 月 9 日的源码 `e5b599a`](https://github.com/sun-yuliang/pentazen/commit/e5b599a3b2a1e6a0401648d4d65d4d101a924a49) 开始，`ABOUT` 沿用版本号 `0.4.18`。两个棋盘尺寸的[棋形表校验值](development.md#棋形表校验)均与原生成器一致。

核对时下载的 `gomocup2021results.zip` 的 SHA-256 为 `75647a9024c9dce50129cc4d9bb9464b342dd64d9359d3f86220ba92abd92b7d`。
