![PentaZen · C++20 Gomoku and Renju engine by Sun Yuliang](assets/pentazen.svg)

<p align="center">
  <a href="../README.md">中文</a> / <strong>English</strong> ·
  <a href="#gomocup-2021-results">Results</a> ·
  <a href="#build-and-run">Build and run</a> ·
  <a href="https://sun-yuliang.github.io/pentazen/en.html">Illustrated guide</a> ·
  <a href="protocol.en.md">Gomocup protocol</a> ·
  <a href="architecture.en.md">Engine design</a> ·
  <a href="development.en.md">Build and test guide</a>
</p>

**PentaZen** is a C++20 Gomoku and Renju engine by Sun Yuliang. It looks up patterns to spot threats and defenses, then searches in parallel to choose a move. The build embeds the pattern tables in a single executable.

## Gomocup 2021 results

PentaZen placed **third in the experimental Swap2 league** and fifth in both Standard 1 and Renju. Across 1,920 regular games it recorded **1,499 wins, 31 draws and 390 losses** with no timeouts or program errors.

| League | Rank | Wins | Draws | Losses | Score |
| :--- | ---: | ---: | ---: | ---: | ---: |
| Fastgame | **6 / 48** | 1,001 | 0 | 127 | 88.7% |
| Renju | **5 / 12** | 187 | 10 | 67 | 72.7% |
| Standard 1 | **5 / 12** | 158 | 21 | 85 | 63.8% |
| Freestyle 1 | **7 / 12** | 153 | 0 | 111 | 58.0% |

A win counts for one point and a draw for half a point. The experimental Swap2 league had separate standings.

[Official recap](https://gomocup.org/results/gomocup-result-2021/) · [Standings and game records](gomocup-2021.en.md)

## Build and run

On Windows or Linux, use a C++20 compiler, CMake 3.25 or newer and Ninja. The default build enables protocol tests, which require Python 3.10 or newer. Run these commands from the repository root in a shell with the compiler on your path. The default build targets 15 × 15.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Run `out/build/release/pbrain-PentaZen` (add `.exe` on Windows), then enter these lines.

```text
START 15
INFO rule 1
BEGIN
```

Expect `OK`, search information prefixed with `MESSAGE` and a move at `7,7`. Send `END` to exit. To use a graphical board, select the same executable in a client that supports the [Gomocup protocol](protocol.en.md).

| Board | Preset | Rules |
| :--- | :--- | :--- |
| 15 × 15 | `release` or `debug` | Freestyle `0`, Standard `1`, Renju `4` and Swap2 opening support |
| 20 × 20 | `release-20` | Freestyle `0` |

For 20 × 20, substitute `release-20` in all three commands and send `START 20`, then `BEGIN`. The expected reply is `10,10`. To build without Python, configure with `-DBUILD_TESTING=OFF`.

On Windows, `./build.ps1 release` builds the engine, checks formatting and runs the tests. See the [build and test guide](development.en.md) for toolchain setup.

## How PentaZen chooses a move

After G8, H7, J10 and H9 on a 15 × 15 Freestyle board, the engine favors H8 when it looks two moves ahead. It develops two black lines and cuts through White’s formation. At depth 6, Black switches to H10.

![Two lines at depth 6. White 6 blocks and makes an open three on the left. Black 1 caps White’s column on the right.](assets/depth-six.svg)

The numbers show the next six moves. Positive scores favor Black. On the left, White 6 at G6 blocks Black and makes a diagonal open three. Black’s evaluation drops to +11. On the right, Black 1 at H10 closes one end of White’s column. This line scores +76 for Black.

Open the [interactive guide](https://sun-yuliang.github.io/pentazen/en.html) to [work out the score](https://sun-yuliang.github.io/pentazen/en.html#evaluation), [reverse the search order](https://sun-yuliang.github.io/pentazen/en.html#search) and [watch the choice change with depth](https://sun-yuliang.github.io/pentazen/en.html#time) in the same opening.

- [Load the position and read the output](protocol.en.md#reading-search-reports) to reproduce the search in your own client.
- [Follow a move through the source](architecture.en.md) from the first command to the workers’ final decision.
- [Check search results](development.en.md#checking-search-results) against fixed-depth and continuous-four tests.

---

This C++20 refactor of PentaZen 0.4.18 reorganizes the board, workers and protocol handling while retaining the pattern weights and search approach. [Version notes](gomocup-2021.en.md#version-notes)
