# Building and testing PentaZen

[中文](development.md) / **English** · [Project home](README.en.md) · [Illustrated guide](https://sun-yuliang.github.io/pentazen/en.html) · [Protocol](protocol.en.md) · [Engine design](architecture.en.md) · [Gomocup 2021](gomocup-2021.en.md)

Use a native Windows or Linux toolchain with C++20, CMake 3.25 or newer and Ninja. The build compiles and runs the pattern generator on the host. Tests are enabled by default and require Python 3.10 or newer. At runtime the engine needs no Python installation, external pattern files or model weights.

## Windows

Run the command for your chosen preset from the repository root in PowerShell 7. For debug builds, install the Visual Studio 2022 x64 C++ tools. For release builds, use GCC from MSYS2 UCRT64 and put `g++` on your PATH. All three commands expect `cmake`, `ninja`, `python` and clang-format 22 on your PATH.

```powershell
./build.ps1 debug
./build.ps1 release
./build.ps1 release-20
```

The script loads the Visual Studio developer environment in a child process for debug builds in a regular PowerShell session. Release executables are statically linked. Each preset uses a separate output directory.

| Preset | Board | Executable |
| :--- | :--- | :--- |
| `debug` | 15 × 15 | `out/build/debug/pbrain-PentaZen.exe` |
| `release` | 15 × 15 | `out/build/release/pbrain-PentaZen.exe` |
| `release-20` | 20 × 20 | `out/build/release-20/pbrain-PentaZen.exe` |

Use `./build.ps1 release build` to configure and compile only. The `test` action runs tests against an existing build, `check` checks C++ formatting, `format` reformats the source and `run` launches the engine. Omit the action to build, check formatting and run the tests in sequence.

```powershell
'START 15','INFO rule 1','BEGIN','END' | ./build.ps1 release run
'START 20','BEGIN','END' | ./build.ps1 release-20 run
```

The two opening moves should be `7,7` and `10,10`, respectively. Protocol coordinates start at zero.

## Using CMake directly

On Linux with GCC, or in a Windows shell with the compiler configured, run these commands from the repository root. For the 20 × 20 build, replace `release` with `release-20` in all three commands.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

For an engine-only build, use a separate output directory and disable testing. CMake then skips Python discovery.

```sh
cmake -S . -B out/engine -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build out/engine --target pbrain-PentaZen
cmake --install out/engine --prefix out/install
```

The [build rules](../cmake/Patterns.cmake) embed the tables as Windows resources or in a read-only data section on Linux. The two 15 × 15 tables total about 8 MiB. The 20 × 20 Freestyle table takes about 168 MiB. The generator, tables, tests and intermediate files stay under `out/`. To deploy the engine elsewhere, copy the executable from the installation’s `bin/` directory.

## Test coverage

| Tests | What they check |
| :--- | :--- |
| [Board and rules](../tests/game/board_test.cpp) | Line boundaries in all four directions, 58 historical openings, fixed-seed move and undo sequences, overlines, double threes, double fours, rule changes and a tournament win. |
| [Search](../tests/search/search_test.cpp) | Candidate deduplication, forced moves and defenses, continuous fours, fixed-depth scores and principal variations, worker cancellation and board restoration. |
| [Transposition table](../tests/search/transposition_table_test.cpp) | Replacement within a bucket, generation wraparound, score bounds and win distances when probing at a different ply. |
| [Clock](../tests/search/time_control_test.cpp) | Turn and game budgets, time reductions for a stable best move and budget resets when it changes. |
| [Protocol process](../tests/protocol/interactive.py) | Live input and output, flushing, duplicate coordinates, invalid settings, position loading, Swap2, shutdown and unexpected end of input. |
| [Pattern tables](../tests/check_patterns.cmake) | SHA-256 checksums against the original generator across every segment length and occupancy mask. |

```sh
ctest --preset debug -N
ctest --preset debug -R "undo|renju|protocol"
ctest --preset release -R "fixed_depth|vcf|cache_distance|forced_moves"
ctest --preset release-20 -R "fixed_depth|vcf|cache_distance|forced_moves"
cmake --build --preset debug --target format-check
```

The [continuous integration workflow](../.github/workflows/ci.yml) builds and tests on Windows and Linux. Tests use fixed inputs, positions and individual move requests. They require no other engine.

### Checking search results

The `fixed_depth` test uses the [first historical opening](../tests/fixtures/openings.txt), one worker and a 4 MiB transposition table. It captures the completed fourth iteration, stops the search and undoes the reply. The engine source used to measure the reference values matches the pre-refactor commit `95ac179`. Elapsed time, search speed and the order in which workers finish depend on machine load and are excluded from the comparison.

| Board | Score | Cumulative nodes | Principal variation |
| :--- | ---: | ---: | :--- |
| 15 × 15 | −55 | 838 | `d5 e6 f3 e4` |
| 20 × 20 | −70 | 545 | `e6 g8 g7 h7` |

The `vcf` test uses line 25 of the same fixture with coordinates relative to `8,8`. On both board sizes the second iteration should reach ply 6 and report `+v9` with the line `b10 e13 c8 c7 d8 e8`. This checks the order in which the continuous-four search joins threats and forced replies. [Step through this position](https://sun-yuliang.github.io/pentazen/en.html#vcf) in the illustrated guide.

### Pattern table checksums

The reference tables come from the [generator at `e5b599a`](https://github.com/sun-yuliang/pentazen/tree/e5b599a3b2a1e6a0401648d4d65d4d101a924a49/src/pattern). Rows are ordered by increasing length, then by increasing occupancy mask. Each row starts with a pattern word followed by one word per square, starting at the least significant bit of the mask. All words are little-endian. Rows are zero-padded to one word more than the board side length. The unused trailing row is omitted. The 15 × 15 file contains Freestyle first, then Standard.

### Replay the final move

After building the 15 × 15 release preset, run the following commands from the repository root. They read a [transcript of an official game](../tests/fixtures/pen_slo.txt) and leave the last move for PentaZen to find. The engine played White after the swap, so Black’s stones have owner `2` and White’s have owner `1`.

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

The last line should be `6,7`, or G8. A search report of `+v1` means the side to move can win immediately. You can also run `ctest --preset release -R pentazen.gomocup`.

## Coding conventions

Format C++20 code with [clang-format 22](../.clang-format) and the repository’s [editor settings](../.editorconfig). Use snake_case for functions and file names, PascalCase for types and enumerators, and camelCase for local variables and parameters. Add a trailing underscore to private fields. Use uppercase names with underscores for compile-time constants and prefix project macros with `PENTAZEN_`.

Headers use `#pragma once` and should compile on their own. In a source file, include the matching header first, then other project headers, standard library headers and platform dependencies. Write English comments to explain preconditions, ownership and bit layouts. Use `///` for public contracts. Validate protocol input before changing the board. Use `ScopedMove` for temporary moves in search.

Use [board diagrams](../tests/game/diagram.h) for local tactics. Mark Black with `X`, White with `O`, empty squares with `.` and the empty square under test with `*`. Supply a move sequence when order matters. Register new tests in the [test runner](../tests/test_main.cpp) and [CTest configuration](../tests/CMakeLists.txt).

### Documentation

The Chinese and English home pages are `README.md` and `docs/README.en.md`. GitHub Pages publishes the [illustrated guide](https://sun-yuliang.github.io/pentazen/en.html) from `/docs` on `main`. The `docs/.nojekyll` file keeps the site static. For local previews, open `docs/index.html` or `docs/en.html` in a browser. Other topics use `docs/<topic>.md` and `docs/<topic>.en.md`. Update both languages together. Check that the language switch opens the matching topic, navigation stays in the selected language and section links reach their headings.
