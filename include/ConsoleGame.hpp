#pragma once

#include <iosfwd>
#include <string>
#include <vector>
#include "OthelloAI.hpp"

namespace othello {

// Interactive human-versus-AI console game.
class ConsoleGame {
public:
    ConsoleGame(int aiDepth = 6,
                OthelloAI::HeuristicWeights aiWeights = OthelloAI::HeuristicWeights{});

    // Runs one complete game. Returns false when input ends before the game does.
    bool run(std::istream& input, std::ostream& output);

private:
    int aiDepth_;
    OthelloAI::HeuristicWeights aiWeights_;

    static void printBoard(const OthelloBoard& board,
                           const std::vector<Move>& legalMoves,
                           std::ostream& output);
    static void printLegalMoves(const std::vector<Move>& legalMoves,
                                std::ostream& output);
    static std::string moveName(const Move& move);
    static bool parsePlayer(const std::string& text, Player& selectedPlayer);
    static bool parseMove(const std::string& text,
                          const std::vector<Move>& legalMoves,
                          Move& selectedMove);
    static void printScore(const OthelloBoard& board, std::ostream& output);
};

} // namespace othello
