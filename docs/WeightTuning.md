# Heuristic Weight Tuning

`tools/tune_weights.cpp` searches for values for the five coefficients used by
`OthelloAI`:

| Coefficient | Evaluated concept |
| --- | --- |
| `cornerControl` | Control of occupied corners |
| `potentialCorners` | Potential access to corners |
| `stability` | Stable discs |
| `mobility` | Difference in legal moves |
| `coinParity` | Difference in disc counts |

The tuner uses an evolutionary algorithm. It does not calculate an analytical
optimum. Instead, it keeps coefficient sets that win more games and creates
new sets from them.

## Build

Run this command from the repository root:

```powershell
g++ -std=c++17 -O2 -Iinclude src/OthelloAI.cpp src/OthelloBoard.cpp tools/tune_weights.cpp -o tools/tune_weights.exe
```

The executable links the tuner with the production AI and board
implementations. `BoardUtils.cpp` is not required because the tuner does not
use the board-formatting utilities.

## Execution

```powershell
.\tools\tune_weights.exe [generations] [population-size] [depth]
```

All arguments are optional:

| Argument | Default | Meaning |
| --- | ---: | --- |
| `generations` | `10` | Number of selection and reproduction rounds |
| `population-size` | `12` | Number of candidates in each generation |
| `depth` | `3` | Minimax search depth used by every AI in every game |

For example:

```powershell
.\tools\tune_weights.exe 30 20 4
```

This requests 30 generations, 20 candidates per generation, and search depth
4. The program rejects values where `generations < 1`, `population-size < 4`,
or `depth < 1`, and prints the usage message. Arguments are parsed with
`std::stoi`, so non-numeric arguments are not valid input.

## What happens in one run

### 1. Candidate representation

Each `Candidate` contains:

```cpp
OthelloAI::HeuristicWeights weights;
double fitness;
```

The five weights are floating-point values. `fitness` stores the candidate's
total game score for the current generation.

### 2. Initial population

The program creates `population-size` candidates. Every weight is independently
sampled from a uniform distribution in `[0, 5]`:

```text
cornerControl
potentialCorners
stability
mobility
coinParity
```

The random engine is initialized with the fixed seed `20260824`. Therefore,
the same executable arguments produce the same initial population and random
sequence. This makes a run reproducible, but it also means that changing the
seed requires editing and recompiling the source.

### 3. A game between two candidates

`playGame` creates a fresh initial `OthelloBoard` and two AIs:

```text
Black AI: candidate black weights
White AI: candidate white weights
```

Both AIs use the requested minimax depth. The game starts with Black. On each
turn:

1. The tuner asks the board for the current player's legal moves.
2. If there are legal moves, that player's AI chooses a move with
	 `chooseMove`, and the move is applied to produce the next board.
3. If there are no legal moves, the player passes.
4. The turn changes to the other player.

The loop ends after two consecutive passes. The tuner then counts Black's and
White's discs. Its game result is:

```text
Black has more discs: 1.0
White has more discs: 0.0
Equal disc counts:    0.5
```

There is no random move selection during a game; moves come from the current
`OthelloAI` search. Consequently, with fixed weights, depth, and source code,
the same matchup is deterministic.

### 4. Fitness calculation

For each candidate, `evaluateCandidate` plays against every member of the
current population, including itself. Each pairing is played twice:

```text
candidate as Black against opponent as White
opponent as Black against candidate as White
```

The second result is inverted before being added to the candidate's score.
This lets the candidate receive credit regardless of color and reduces the
first-player advantage. If the population contains `N` candidates, each
candidate plays `2N` games and can receive a maximum score of `2N`.

The fitness is a tournament score, not a normalized percentage. It is only
meaningful when comparing candidates evaluated in the same generation.

### 5. Selection and reproduction

After all fitness values are calculated:

1. Candidates are sorted from highest fitness to lowest fitness.
2. The elite count is `max(2, population-size / 4)`.
3. The elite candidates remain unchanged.
4. Every remaining candidate is replaced by a child made from two elite
	 candidates.

For each of the five weights, the child independently inherits either the
corresponding value from the first parent or the second parent with equal
probability. A normally distributed mutation is then added:

```text
mutation mean     = 0.0
mutation standard deviation = 0.35
```

Finally, every child weight is clamped to `[0, 10]`. Thus, initial values are
in `[0, 5]`, while later generations may evolve values up to `10` but never
below `0`.

The process of evaluation, sorting, and reproduction repeats for the requested
number of generations. The best candidate is the first candidate after the
last evaluation and sort.

## Output

During the run, the program prints the best fitness found in each generation:

```text
generation 1: fitness 8
generation 2: fitness 9.5
```

At the end, it prints the five weights of the best final candidate with three
decimal places:

```text
cornerControl=...
potentialCorners=...
stability=...
mobility=...
coinParity=...
```

The program writes no output file. Copy the printed values manually into an
`OthelloAI::HeuristicWeights` object, or use them as the arguments to the
constructor:

```cpp
OthelloAI::HeuristicWeights weights(4.0f, 1.0f, 2.0f, 3.0f, 0.25f);
OthelloAI ai(Player::Black, 6, weights);
```

The constructor order is:

```text
cornerControl, potentialCorners, stability, mobility, coinParity
```

## Choosing useful settings

The default command is convenient for a quick test:

```powershell
.\tools\tune_weights.exe
```

It is not a strong final experiment because it uses only 10 generations, 12
candidates, and depth 3. A longer experiment might be:

```powershell
.\tools\tune_weights.exe 30 20 4
```

Runtime grows quickly. Each generation evaluates approximately
`2 * population-size^2` games, and each game performs many minimax searches.
Increasing both population size and depth can therefore make the tuner much
slower.

## Important limitations

- The result is best only for the selected search depth and this particular
	population-based competition. It is not guaranteed to be globally optimal.
- The fixed random seed makes runs repeatable, but one seed can favor one
	region of the search space. Results should be checked with additional seeds
	by changing the seed in the source and rebuilding.
- Candidates are evaluated against the same population from that generation;
	there is no separate validation population in this program.
- The score uses only the final disc count. It does not award partial credit
	for corner control, mobility, or any other intermediate position.
- The tuner uses the current `OthelloAI` implementation exactly as compiled.
	Any change to minimax, move ordering, evaluation, or the heuristic functions
	can change which coefficients perform best.
- The output should be validated by playing the selected AI against fixed
	opponents and by testing both Black and White before adopting the values.