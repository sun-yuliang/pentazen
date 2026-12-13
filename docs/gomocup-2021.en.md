# Gomocup 2021 results and game records

[中文](gomocup-2021.md) / **English** · [Project home](README.en.md) · [Illustrated guide](https://sun-yuliang.github.io/pentazen/en.html) · [Protocol](protocol.en.md) · [Engine design](architecture.en.md) · [Build and test](development.en.md)

PentaZen played in four regular leagues and one separate experimental league at the 22nd Gomocup, held May 14–16, 2021. The official recap lists improvements to search and evaluation, multithreading, Swap2 and support for some Yixin-Board commands.

[Official recap](https://gomocup.org/results/gomocup-result-2021/) · [Official archive (ZIP)](https://gomocup.org/static/tournaments/2021/results/gomocup2021results.zip)

## The four regular leagues

Open the directory for each league in the official archive. The file `ratings.txt` gives the final rank and rating. In `_result.txt`, wins, draws and losses are split by playing order. Add each pair to reproduce the totals on the project home page. To check individual games, filter `result.pgn` by the engine name in the table.

| Directory | Engine name | Rank | League rating | Wins | Draws | Losses | Games |
| :--- | :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| `Fastgame` | `PENTAZEN21.20` | 6 / 48 | 2,286 | 499 + 502 | 0 | 65 + 62 | 1,128 |
| `Renju` | `PENTAZEN21.15` | 5 / 12 | 1,882 | 96 + 91 | 2 + 8 | 34 + 33 | 264 |
| `Standard1` | `PENTAZEN21.15` | 5 / 12 | 1,731 | 89 + 69 | 10 + 11 | 33 + 52 | 264 |
| `Freestyle1` | `PENTAZEN21.20` | 7 / 12 | 1,669 | 71 + 82 | 0 | 61 + 50 | 264 |

Across 1,920 games, both `timeouts` and `errors` were zero. Each league ranks engines by its own Elo ratings. Ratings from different leagues are not directly comparable. The home page shows `(wins + draws × 0.5) / games` as a percentage rounded to one decimal place.

- **Fastgame** used a 20 × 20 board with limits of 5 seconds per move and 120 seconds per game. PentaZen played 24 games against each of the other 47 engines.
- **Freestyle 1** also used 20 × 20 boards. Five or more stones in a row win. **Standard 1** used 15 × 15 boards and required exactly five. **Renju** also restricted Black’s moves. These three leagues allowed 300 seconds per move and 1,000 seconds per game.

## Experimental league

Five engines played a double round robin using Swap2 openings on the participants’ own hardware. Each game had a 90-minute time limit. The official recap names KataGomo, AlphaGomoku (Kozarzewski) and PentaZen as the top three, in that order. Because the format differed, the regular-league totals exclude these games.

The [regression fixture](../tests/fixtures/pen_slo.txt) transcribes `Experimental/pen_slo.html` from the official archive. The [build and test guide](development.en.md#replay-the-final-move) shows how to reproduce the final move with the current engine.

## Version notes

The results belong to the 2021 entries. This C++20 refactor starts from the [May 9 source, `e5b599a`](https://github.com/sun-yuliang/pentazen/commit/e5b599a3b2a1e6a0401648d4d65d4d101a924a49) and retains its `ABOUT` version, `0.4.18`. The [pattern tables match](development.en.md#pattern-table-checksums) on both board sizes.

The copy of `gomocup2021results.zip` used to verify these results had SHA-256 digest `75647a9024c9dce50129cc4d9bb9464b342dd64d9359d3f86220ba92abd92b7d`.
