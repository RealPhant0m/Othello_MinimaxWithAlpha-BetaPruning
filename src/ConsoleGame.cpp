#include "ConsoleGame.hpp"

#include <chrono>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace othello {

ConsoleGame::ConsoleGame(int aiDepth, OthelloAI::HeuristicWeights aiWeights)
    : aiDepth_(aiDepth), aiWeights_(aiWeights) {}

std::string ConsoleGame::moveName(const Move& move) {
    std::string name;
    name += static_cast<char>('A' + move.col);
    name += std::to_string(move.row + 1);
    return name;
}

bool ConsoleGame::parsePlayer(const std::string& text, Player& selectedPlayer) {
    for (char character : text) {
        if (!std::isspace(static_cast<unsigned char>(character))) {
            const char normalized = static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
            if (normalized == 'B') {
                selectedPlayer = Player::Black;
                return true;
            }
            if (normalized == 'W') {
                selectedPlayer = Player::White;
                return true;
            }
            return false;
        }
    }
    return false;
}

void ConsoleGame::printBoard(const OthelloBoard& board,
                             const std::vector<Move>& legalMoves,
                             std::ostream& output) {
    output << "\n    A   B   C   D   E   F   G   H\n"
              "  +---+---+---+---+---+---+---+---+\n";
    for (int row = 0; row < BOARD_SIZE; ++row) {
        output << (row + 1) << " |";
        for (int col = 0; col < BOARD_SIZE; ++col) {
            char symbol = ' ';
            const char cell = board.board()[row][col];
            if (cell == OthelloBoard::toChar(Player::Black))
                symbol = 'B';
            else if (cell == OthelloBoard::toChar(Player::White))
                symbol = 'W';
            else {
                for (const Move& move : legalMoves) {
                    if (move.row == row && move.col == col) {
                        symbol = '*';
                        break;
                    }
                }
            }
            output << ' ' << symbol << " |";
        }
        output << " " << (row + 1) << "\n"
                  "  +---+---+---+---+---+---+---+---+\n";
    }
    output << "    A   B   C   D   E   F   G   H\n"
              "  B = Black, W = White, * = legal move\n";
}

void ConsoleGame::printLegalMoves(const std::vector<Move>& legalMoves,
                                  std::ostream& output) {
    output << "Possible moves: ";
    for (std::size_t index = 0; index < legalMoves.size(); ++index) {
        if (index != 0)
            output << ", ";
        output << moveName(legalMoves[index]);
    }
    output << "\n";
}

bool ConsoleGame::parseMove(const std::string& text,
                            const std::vector<Move>& legalMoves,
                            Move& selectedMove) {
    std::string normalized;
    for (char character : text) {
        if (!std::isspace(static_cast<unsigned char>(character)))
            normalized += static_cast<char>(std::toupper(static_cast<unsigned char>(character)));
    }
    if (normalized.size() < 2 || normalized.size() > 3)
        return false;

    const char column = normalized[0];
    if (column < 'A' || column >= 'A' + BOARD_SIZE)
        return false;
    int row = 0;
    try {
        std::size_t parsedLength = 0;
        row = std::stoi(normalized.substr(1), &parsedLength);
        if (parsedLength != normalized.size() - 1)
            return false;
    } catch (const std::exception&) {
        return false;
    }
    const int col = column - 'A';
    --row;

    for (const Move& move : legalMoves) {
        if (move.row == row && move.col == col) {
            selectedMove = move;
            return true;
        }
    }
    return false;
}

void ConsoleGame::printScore(const OthelloBoard& board, std::ostream& output) {
    int black = 0;
    int white = 0;
    for (const auto& row : board.board()) {
        for (char cell : row) {
            black += cell == OthelloBoard::toChar(Player::Black);
            white += cell == OthelloBoard::toChar(Player::White);
        }
    }
    output << "Score: Black " << black << " - White " << white << '\n';
}

bool ConsoleGame::run(std::istream& input, std::ostream& output) {
    Player humanColor = Player::Black;
    output << "Choose your color (B = Black, W = White): " << std::flush;
    std::string colorInput;
    while (true) {
        if (!std::getline(input, colorInput))
            return false;
        if (colorInput == "q" || colorInput == "Q") {
            output << "Game abandoned.\n";
            return true;
        }
        if (parsePlayer(colorInput, humanColor))
            break;
        output << "Invalid color. Enter B for Black or W for White: " << std::flush;
    }

    const Player aiColor = OthelloBoard::getOpponent(humanColor);
    OthelloBoard board;
    OthelloAI ai(aiColor, aiDepth_, aiWeights_);
    Player turn = Player::Black;
    int consecutivePasses = 0;

    output << "Othello: Human ("
           << (humanColor == Player::Black ? "Black" : "White")
           << ") vs AI ("
           << (aiColor == Player::Black ? "Black" : "White") << ")\n";
    output << "Enter a move such as D3. Enter q to quit.\n";

    while (consecutivePasses < 2) {
        const std::vector<Move> legalMoves = board.getValidMoves(turn);
        printBoard(board, turn == humanColor ? legalMoves : std::vector<Move>{}, output);
        printScore(board, output);

        if (legalMoves.empty()) {
            ++consecutivePasses;
                 output << (turn == humanColor ? "Human" : "AI")
                   << " has no legal moves and passes.\n";
            turn = OthelloBoard::getOpponent(turn);
            continue;
        }
        consecutivePasses = 0;

        if (turn == humanColor) {
            printLegalMoves(legalMoves, output);
            output << "Your move: " << std::flush;
            std::string line;
            if (!std::getline(input, line))
                return false;
            if (line == "q" || line == "Q") {
                output << "Game abandoned.\n";
                return true;
            }
            Move selectedMove{};
            if (!parseMove(line, legalMoves, selectedMove)) {
                output << "Invalid move. Choose one of the listed moves.\n";
                continue;
            }
            board = OthelloBoard(board.applyMove(selectedMove, humanColor));
        } else {
            output << "AI is thinking...\n" << std::flush;
            const auto start = std::chrono::steady_clock::now();
            const Move selectedMove = ai.chooseMove(board);
            const auto end = std::chrono::steady_clock::now();
            const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
            output << "AI chooses " << moveName(selectedMove)
                   << " (calculation time: " << elapsed << " ns, visited nodes: "
                   << ai.getVisitedNodesCount() << ")\n";
            board = OthelloBoard(board.applyMove(selectedMove, aiColor));
        }
        turn = OthelloBoard::getOpponent(turn);
    }

    printBoard(board, {}, output);
    printScore(board, output);
    output << "Game over. ";
    int black = 0;
    int white = 0;
    for (const auto& row : board.board()) {
        for (char cell : row) {
            black += cell == OthelloBoard::toChar(Player::Black);
            white += cell == OthelloBoard::toChar(Player::White);
        }
    }
    output << (black == white ? "Draw.\n" : black > white ? "Black wins.\n" : "White wins.\n");
    return true;
}

} // namespace othello
