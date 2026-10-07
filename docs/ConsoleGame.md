# Command-Line Othello

The command-line game is a separate application layer over the existing board
and AI classes. The board engine remains responsible for legal moves and move
application. `OthelloAI` remains responsible for choosing AI moves. The CLI
controller in `ConsoleGame/ConsoleGame.cpp` coordinates turns and presentation.

At the beginning of each game, the human chooses Black or White. The AI takes
the other color. Othello always gives Black the first turn, so the AI makes the
opening move when the human chooses White.

## Build

Run this command from the repository root:

```powershell
g++ -std=c++17 -O2 -pthread -Iinclude -IConsoleGame ConsoleGame/ConsoleGame.cpp src/OthelloAI.cpp src/OthelloBoard.cpp ConsoleGame/console_game.cpp -o ConsoleGame/console_game.exe
```

The `-pthread` option enables the C++ thread support used by the project build
environment. `BoardUtils.cpp` is not required by this application because the
CLI has its own coordinate-aware renderer and does not use `BoardUtils`.

The equivalent VS Code task is `build Othello CLI`. It uses workspace-relative
source and output paths.

## Run

From the repository root:

```powershell
.\ConsoleGame\console_game.exe
```

An optional argument selects the AI minimax depth:

```powershell
.\ConsoleGame\console_game.exe 6
```

The accepted depth range is `0` through `11`. Larger depths can require much
more time because the AI explores a larger minimax tree. If the argument is
missing, the default depth is `6`. A non-numeric value or a value outside the
range causes an error and exits without starting a game.

## Board display

Each position is printed with columns `A` through `H` and rows `1` through `8`.
Coordinates use the column letter followed by the row number, for example
`D3` means column D, row 3.

The board uses these symbols:

| Symbol | Meaning |
| --- | --- |
| `B` | Black disc, the human player's color |
| `W` | White disc, the AI's color |
| blank | Empty square that is not currently a legal human move |
| `*` | Legal move for the human on the current turn |

The CLI prints the score after every displayed board. The legal-move markers
are shown only when it is the human's turn; the AI's possible moves are not
presented as choices to the human.

Example opening position:

```text
    A   B   C   D   E   F   G   H
  +---+---+---+---+---+---+---+---+
1 |   |   |   |   |   |   |   |   | 1
  +---+---+---+---+---+---+---+---+
2 |   |   |   |   |   |   |   |   | 2
  +---+---+---+---+---+---+---+---+
3 |   |   |   | * |   |   |   |   | 3
  +---+---+---+---+---+---+---+---+
4 |   |   | * | W | B |   |   |   | 4
  +---+---+---+---+---+---+---+---+
5 |   |   |   | B | W | * |   |   | 5
  +---+---+---+---+---+---+---+---+
6 |   |   |   |   | * |   |   |   | 6
  +---+---+---+---+---+---+---+---+
7 |   |   |   |   |   |   |   |   | 7
  +---+---+---+---+---+---+---+---+
8 |   |   |   |   |   |   |   |   | 8
  +---+---+---+---+---+---+---+---+
    A   B   C   D   E   F   G   H
  B = Black, W = White, * = legal move
```

## Playing a turn

Before the board is shown, the CLI asks for the human player's color:

```text
Choose your color (B = Black, W = White):
```

Enter `B` or `W`, ignoring letter case and surrounding whitespace. Enter `q`
or `Q` at this prompt to abandon the game normally. An invalid response is
rejected until a valid color is entered.

At the start of a human turn, the CLI prints the possible moves, for example:

```text
Possible moves: D3, C4, F5, E6
Your move:
```

Enter any listed coordinate. Input is case-insensitive and surrounding
whitespace is ignored, so `d3` and ` D3 ` are accepted. The input must still
refer to one of the currently legal moves. Coordinates that are outside the
board, point to an occupied square, or do not flip an opponent disc are
rejected.

After a valid human move, the board is updated and the AI searches for its
move. The AI's selected move is then applied and the next human turn begins.
When the human chooses White, the initial turn belongs to the AI because Black
must move first; the CLI calculates and applies that move before displaying
White's possible moves.

Invalid input does not terminate the game. The CLI prints an error and asks for
another move. Enter `q` or `Q` to abandon the game.

## AI timing

Before every AI move, the CLI records a timestamp using
`std::chrono::steady_clock`. It records a second timestamp immediately after
`OthelloAI::chooseMove` returns. The displayed value is the elapsed duration
between those timestamps, converted to nanoseconds:

```text
AI chooses C4 (calculation time: 1234567 ns, visited nodes: 842)
```

This measures the complete synchronous `chooseMove` call, including the AI's
minimax calculation. It does not include board printing, input time, or the
subsequent `applyMove` call. The clock is monotonic, so system-clock changes do
not make the measured interval go backward. A nanosecond result is the unit of
reporting; actual timer precision depends on the operating system and hardware.
The visited-node count is included as additional diagnostic information.

## Passes and game end

If the current player has no legal moves, the CLI reports a pass and changes
the turn. The game ends after both players have no legal moves consecutively,
which is the board engine's game-over condition.

At the end, the final board, final score, and result are printed:

```text
Game over. Black wins.
```

A result can be a Black win, White win, or draw. If input reaches end-of-file
before the game ends, `run` returns `false` so the process exits with a failure
status rather than waiting indefinitely.

## Architecture

The application is split into these layers:

```text
ConsoleGame
  -> OthelloBoard: board state, legal moves, passes, move application
  -> OthelloAI: move selection and minimax search
```

`ConsoleGame` does not implement Othello rules itself. It asks
`OthelloBoard::getValidMoves` for the legal choices and applies the selected
`Move` returned by the engine. This keeps the CLI presentation and interaction
logic independent from the rules implementation.

The executable entry point is `ConsoleGame/console_game.cpp`. It parses the
optional search-depth argument, creates a `ConsoleGame`, and passes standard
input and output to it. This makes the controller easy to test with redirected
or scripted streams without changing the production board or AI APIs.

## Troubleshooting

- If `g++` is not recognized, install a C++17 compiler or run the command from
  a terminal where the compiler is on `PATH`.
- If the linker reports missing `OthelloAI` or board symbols, verify that both
  `src/OthelloAI.cpp` and `src/OthelloBoard.cpp` are included in the build.
- If the game is too slow, run with a smaller depth such as `3` or `4`.
- If the output appears to pause after `AI is thinking...`, the AI is still
  searching. The final line reports the elapsed nanoseconds when it returns.
- End-of-file, such as pressing Ctrl+Z followed by Enter in PowerShell, stops
  the game with a failure status. Use `q` for a normal interactive quit.
