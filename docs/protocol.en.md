# Connecting a Gomocup client

[中文](protocol.md) / **English** · [Project home](README.en.md) · [Illustrated guide](https://sun-yuliang.github.io/pentazen/en.html) · [Engine design](architecture.en.md) · [Build and test](development.en.md) · [Gomocup 2021](gomocup-2021.en.md)

Start the engine and send one command per line on standard input. The engine writes replies to standard output and flushes them immediately. Lines starting with `MESSAGE` contain version or analysis information. After requesting a move, keep reading until the engine returns coordinates, `SWAP` or an error.

## First session

In this example, `>` marks commands and `<` marks replies. Omit those markers when sending input. The example skips `MESSAGE` lines.

```text
> START 15
< OK
> INFO rule 1
> INFO timeout_turn 1000
> BEGIN
< 7,7
> TAKEBACK 7,7
< OK
> END
```

Coordinates use the form `x,y`, starting at zero on both axes. A1 in a game record corresponds to `0,0` and H8 to `7,7`. The default rule is Freestyle.

| Command | Behavior |
| :--- | :--- |
| `START n` | Check the board size and start a new game. The 15 × 15 and 20 × 20 builds are separate executables. Rectangular boards return an error. |
| `BEGIN` | Ask the engine to play first. On an empty board it chooses the center. |
| `TURN x,y` | Play the opponent’s latest move and search for a reply. |
| `BOARD` through `DONE` | Load a complete position and immediately choose a move for the engine. |
| `TAKEBACK x,y` | Undo the last move. The coordinates must match that move. Sending just `TAKEBACK` also works. |
| `RESTART` | Clear the position and move history while retaining the rule, thread count and time settings. |
| `ABOUT` / `END` | Request engine identification or exit. |

## Loading a position

After `BOARD`, send one stone per line as `x,y,owner`. Owner `1` means the engine and `2` means the opponent. With equal stone counts the engine plays Black. With one extra opposing stone the engine plays White. The client may group stones by owner. The engine preserves each side’s input order and replays the two lists alternately, starting with Black. Keep each side’s original move order because recent moves influence candidate ordering.

```text
START 15
INFO rule 1
BOARD
0,0,2
7,7,1
1,0,2
8,8,1
2,0,2
6,8,1
3,0,2
DONE
```

Black has four stones along the edge. The only defense is `4,0`. If coordinates are out of range or duplicated, an owner is invalid or the stone counts are inconsistent, the engine reads through `DONE` and replies `ERROR invalid board`. The previous position remains intact. Blocked squares marked with owner `3` are unsupported.

## Settings

A valid `INFO` setting has no separate reply. The engine ignores unknown fields through the end of the line. The fields below accept integers from 0 to 2,147,483,647, subject to the additional limits in the table. Invalid values produce `ERROR`. The next nonempty command stops an active search, so set the parameters before requesting a move.

| Field | Units and range |
| :--- | :--- |
| `rule` | `0` Freestyle, `1` Standard, `4` Renju. The legacy value `2` also selects Renju. The 20 × 20 build accepts only `0`. |
| `thread_num` | 1 to 32, default 1. Changing the count preserves the current position. |
| `hash_size` | Supply KiB. The engine rounds down to whole MiB and accepts 1 to 4,096 MiB. The 15 × 15 build defaults to 256 MiB and the 20 × 20 build to 128 MiB. |
| `timeout_turn` / `timeout_match` | Per-move and per-game budgets in milliseconds. The default turn budget is 5 seconds. An explicit 0 removes the corresponding limit. |
| `time_left` | Milliseconds remaining for the engine, updated by the client each turn. |

The engine checks time in batches, so a budget is not a hard real-time deadline. `INFO max_memory` does not cap total process memory. If memory is limited, allow for the embedded tables, workers and other state before sizing the transposition table.

## Swap2 and analysis commands

The 15 × 15 build uses Standard rules for `SWAP2BOARD`. Send 0, 3 or 5 pairs of `x,y`, one per line, followed by `DONE`. With no stones, the engine returns its 2021 opening sequence `7,7 6,8 9,5`. With 3 or 5 stones, the search score determines whether it swaps or plays one move. The engine never chooses the option of placing two additional stones. The client’s thread count and table size stay in effect.

- `YXBOARD` uses the same format as `BOARD` and loads a position without requesting a move. Analysis positions may also have one extra engine stone, in which case the engine plays Black.
- `YXSHOWFORBID` lists Black’s forbidden moves under Renju rules. Each square uses four digits, two for x and two for y. An empty list returns `FORBID .`.
- `YXHASHCLEAR` clears the transposition table and move-ordering history. `YXSHOWINFO` enables search progress reports.

## Reading search reports

To reproduce the [opening in the illustrated guide](https://sun-yuliang.github.io/pentazen/en.html#patterns), start a fresh 15 × 15 engine. Load G8, H7, J10 and H9 in order under Freestyle rules, with one worker and a 4 MiB table. After `DONE`, wait for the move before sending another command.

```text
START 15
INFO rule 0
INFO thread_num 1
INFO hash_size 4096
YXSHOWINFO
BOARD
6,7,1
7,6,2
9,9,1
7,8,2
DONE
```

Here is the second iteration from one run. Timing and speed vary by machine.

```text
MESSAGE dep 2-2 ev 90 nd 172 tm 1 sp 172 pv h8 i8
```

| Field | Meaning |
| :--- | :--- |
| `dep 2-2` | The engine completed depth 2 and reached a maximum of 2 plies. Each stone counts as one ply. Forced lines can [extend past the planned depth](https://sun-yuliang.github.io/pentazen/en.html#vcf). |
| `ev 90` | The search favors Black, the side to move at the root, by 90 evaluation points. A forced result uses a distance instead. `+v3` predicts a win in 3 plies and `-v2` a loss in 2. |
| `pv h8 i8` | The principal variation, or expected continuation, starts with Black H8 and White I8. Analysis and Swap2 modes print this line. |
| `nd 172 tm 1 sp 172` | 172 nodes visited in 1 millisecond, at 172 nodes per millisecond. |

[Later iterations](https://sun-yuliang.github.io/pentazen/en.html#time) may change the first move. Wait for the final coordinates before updating the client’s board.

[Commands](../src/protocol/gomocup.cpp) · [Input validation](../src/protocol/input.cpp) · [Search output](../src/protocol/search_output.cpp)
