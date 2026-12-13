# PentaZen engine design

[中文](architecture.md) / **English** · [Project home](README.en.md) · [Illustrated guide](https://sun-yuliang.github.io/pentazen/en.html) · [Protocol](protocol.en.md) · [Build and test](development.en.md) · [Gomocup 2021](gomocup-2021.en.md)

For a board-level explanation, start with the [illustrated guide](https://sun-yuliang.github.io/pentazen/en.html). This page follows a request through the source code.

## From a command to a move

Suppose the client sends `TURN 7,7`. The engine stops the previous search. It checks that the coordinates are on the board, the square is empty and the game is still in progress. Each worker then plays the opponent’s stone on its own board. Once the search ends, the coordinator plays the selected reply on every board and sends the client one pair of coordinates.

| Question | Where to start |
| :--- | :--- |
| What if the client uses `BOARD` to send an invalid position? | The [input parser](../src/protocol/input.cpp) buffers moves by owner. The [session](../src/protocol/gomocup.cpp) replaces the current position only after receiving `DONE` and validating the whole board. |
| What changes after a move? | The [board](../src/game/board.cpp) updates the stones, move history and position hash. The [incremental evaluator](../src/eval/incremental.cpp) recomputes only the four lines through the move. |
| Can the engine already determine the result? | The [rules](../src/game/rules.cpp) distinguish a finished game from a forced result a few moves away. The [move picker](../src/search/move_picker.cpp) finds the square to play. |
| Which moves deserve a closer look? | The [main search](../src/search/search.cpp) increases depth one iteration at a time. A [continuous-four search](../src/search/vcf.cpp) checks forcing lines at the leaves. |
| How do several workers produce one answer? | The [worker pool](../src/search/worker_pool.cpp) compares results and waits for the helpers to finish. The [output routines](../src/protocol/search_output.cpp) format search reports and the final reply. |

## Board geometry and pattern tables

A [move](../src/core/types.h) identifies a square in a 32 × 32 array. At least four cells of padding surround the playable board. The first protocol coordinate, `x`, occupies the high bits of the index and `y` occupies the low bits. This preserves the historical order of empty squares and the position hashes. A default `Move{}` means no move.

At compile time, the [geometry table](../src/game/geometry.h) identifies the four lines through each square. Each entry stores the line ID, the square’s offset along the line, the line length and the stride to the next square. A board of side `N` has `N` rows, `N` columns and two families of `2N − 1` diagonals, for a total of `6N − 2` lines.

From one player’s perspective, opposing stones divide a line into segments. Each cell in a segment is either a friendly stone or an empty square, so a single bit is enough. For a segment of length `n` with occupancy mask `bits`, the row index is `2ⁿ − 1 + bits`. The offset keeps segments of different lengths, such as `00111` and `000111`, in separate rows.

The [generator](../tools/patterns/line.cpp) enumerates all segments at build time. Filling an empty cell always increases the mask. Processing masks in descending order lets the generator look up the stronger patterns a move could create.

| Code | Pattern | How the engine uses it |
| :--- | :--- | :--- |
| `C5` / `C6` | Five / overline | Freestyle accepts five or more stones in a row. Standard requires exactly five. |
| `F4` | Open four with two winning ends | The opponent can block only one end. |
| `B4` | Four with a single winning square | The opponent must block unless they can win immediately. |
| `F3` | Open three that can become an open four | The engine records extensions and defenses for move ordering and forbidden-move checks. |

The generator and engine share a [binary layout](../src/eval/pattern_format.h). The first 32-bit word in each row holds up to eight pattern codes. Each remaining word describes the effects of playing at one square. Bits 0 through 9 record patterns gained by the player. The next three groups of seven bits record losses after a friendly move, gains after an opponent’s block and losses after that block. The high bit flags a possible continuation in a sequence of fours.

The 15 × 15 executable embeds both Freestyle and Standard tables. Renju uses Standard for Black and Freestyle for White, with an additional check for Black’s forbidden moves. The 20 × 20 executable embeds only Freestyle. The [loader](../src/eval/patterns.cpp) reads the executable’s read-only data directly.

## Making and undoing a move

The [board](../src/game/board.h) keeps pattern counts, scores, open threes, forced blocks and candidate lists separately at each ply. A ply is one move by one player. All plies share the line occupancies, segment boundaries and effects of playing on empty squares. Each move saves the old effects for just the four lines it touches.

1. Inherit the previous ply’s counts and scores. For each affected line, save the old effects and subtract the contribution of the old segment.
2. The mover’s segment stays connected. The opponent’s segment splits in two. Look up the new segments and add their contributions.
3. Recheck which open threes can still extend. A move can destroy one three while creating another, so the double-three test counts newly created threes separately.
4. Prepare candidates on demand. Update segment boundaries only when playing the next move. Keep the old interval at the occupied square so undo can join the two halves.
5. Remove the stone, restore the saved effects and any split intervals, then return to the parent ply. During search, `ScopedMove` undoes a temporary move when its scope ends, including on early returns.

## Three scores, three questions

The [rules](../src/game/rules.cpp) first check for a finished game or a forced result. Renju uses a local test for open threes. The tournament referee has the final say on complex forbidden moves.

| Question | Calculation |
| :--- | :--- |
| What should we try first? | [`move_score`](../src/eval/incremental.cpp) adds friendly pattern changes on the four lines and subtracts the opponent’s changes after blocking. The ordering weights give an open three 2,048 points. |
| Who stands better here? | [`evaluate`](../src/eval/incremental.cpp) subtracts the opponent’s pattern total from the current player’s total in both the previous and current positions. It halves the signed 16-bit sum, truncating toward zero. An empty board scores zero. |
| What if both sides play their best replies? | [`alpha_beta`](../src/search/search.cpp) negates a child’s score before comparing moves. A forced result scores 32,000 minus the total distance from the root, positive for a win and negative for a loss. Faster wins score higher. |

Each pattern returned by the table contributes its static weight once. A single-ended four or open three earns 364 points, a blocked three or open two earns 99, and a blocked two, open one and blocked one earn 29, 31 and 8 respectively. In the [illustrated opening](https://sun-yuliang.github.io/pentazen/en.html#evaluation), the difference is +213 after Black H8 and −32 after White I8. The static evaluation is +90.

## Move ordering and search

### Generating candidates

The [move picker](../src/search/move_picker.cpp) tries the cached move first if it is still a candidate. If more moves are needed, it orders them by threats, defenses, distance and search history. Ties favor the first move encountered, so both neighbor order and the way candidates are removed can affect the search. With fewer than five stones on the board, the first two plies examine a wider neighborhood.

### Probes and cutoffs

The main worker starts at depth 1 and tries the previous iteration’s best move first as it deepens. The [principal variation](../src/search/search_types.h) is the sequence the engine expects both sides to play.

Two scores define the search window `(α, β)`. A move must beat α to improve the current choice. Reaching β is enough to stop. Switching players negates the scores, so the recursive call takes `(−β, −α)`.

- **Bound cutoffs**. Once a move reaches β, the parent already has an option at least as good and the [remaining replies](https://sun-yuliang.github.io/pentazen/en.html#search) can be skipped. On a probe, a sufficiently deep transposition table entry with the right bound can answer the question immediately.
- **Narrow windows**. On the principal line, the first move gets the current window. Later moves get a probe at `(α, α + 1)`. A move beating α earns a search with the original window if its score still needs to be resolved.
- **Selective search**. Late moves can start at reduced depth and [return to full depth](https://sun-yuliang.github.io/pentazen/en.html#pruning) if promising. Move-count limits may stop the loop early.
- **Static pruning**. At shallow non-root nodes the engine allows 45 points per remaining ply. With 2 plies left, an estimate of −20 plus a margin of 90 reaches only +70. If α is already +90, the search goes straight to the depth-zero checks. A mandatory block against a four bypasses this pruning and costs no regular depth.

A narrow window changes the question the search asks. Reducing depth or discarding moves can miss a tactic. To catch false wins, the principal search rechecks some winning lines with looser move-count limits.

### At the depth limit

When the estimate falls below β and the player to move has a blocked three, the engine tries [continuous fours](https://sun-yuliang.github.io/pentazen/en.html#vcf). Only a winning result replaces the static score. Limits on depth and follow-up moves mean this check can miss other winning lines.

The main search prepends one move to the child’s line. The victory by continuous fours (VCF) search prepends a threat and its forced reply together. That is how [the second iteration in the test](development.en.md#checking-search-results) can return a six-move line.

## Time and workers

The [clock](../src/search/time_control.h) uses the turn limit, game limit and remaining time to set a budget. A stable best move gradually reduces that budget. A change restores it. The coordinator keeps an ordered candidate in reserve so it can reply even if a stop arrives immediately.

### What the workers share

- Each [search worker](../src/search/search.h) owns its board and move-ordering history. Helpers stagger their search depths. New workers replay the game when the thread count increases. A rule change recomputes patterns and clears cached search results.
- The [transposition table](../src/search/transposition_table.cpp) caches positions already searched. Each 32-byte bucket holds three entries. A striped lock protects reads and writes. Probes return a copy, so the search holds no lock during recursion.
- A forced score includes the distance to the result. Suppose a position five plies below the root is a win in three. The search sees a win in eight, and the table stores a win in three. A later search reaching the same position two plies below its root sees a win in five.
- A mutex protects the best result when workers publish their findings. The coordinator waits for all helpers to exit before playing a move or choosing to swap. The protocol thread stops and joins the current search before handling the next nonempty command.

See [test coverage](development.en.md#test-coverage) for checks of board restoration, fixed-depth search and protocol interactions.
