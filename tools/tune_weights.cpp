#include "OthelloAI.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

using namespace othello;

namespace {

struct Candidate {
    OthelloAI::HeuristicWeights weights;
    double fitness = 0.0;
};

float clampWeight(float value) {
    return std::clamp(value, 0.0f, 10.0f);
}

double playGame(const OthelloAI::HeuristicWeights& blackWeights,
                const OthelloAI::HeuristicWeights& whiteWeights,
                int depth) {
    OthelloBoard board;
    OthelloAI black(Player::Black, depth, blackWeights);
    OthelloAI white(Player::White, depth, whiteWeights);
    Player turn = Player::Black;
    int consecutivePasses = 0;

    while (consecutivePasses < 2) {
        OthelloAI& ai = turn == Player::Black ? black : white;
        const auto moves = board.getValidMoves(turn);
        if (moves.empty()) {
            ++consecutivePasses;
        } else {
            const Move move = ai.chooseMove(board);
            board = OthelloBoard(board.applyMove(move, turn));
            consecutivePasses = 0;
        }
        turn = OthelloBoard::getOpponent(turn);
    }

    int blackDiscs = 0;
    int whiteDiscs = 0;
    for (const auto& row : board.board()) {
        for (char cell : row) {
            blackDiscs += cell == OthelloBoard::toChar(Player::Black);
            whiteDiscs += cell == OthelloBoard::toChar(Player::White);
        }
    }
    if (blackDiscs == whiteDiscs)
        return 0.5;
    return blackDiscs > whiteDiscs ? 1.0 : 0.0;
}

double evaluateCandidate(const Candidate& candidate,
                         const std::vector<Candidate>& population,
                         int depth) {
    double score = 0.0;
    for (const Candidate& opponent : population) {
        score += playGame(candidate.weights, opponent.weights, depth);
        score += 1.0 - playGame(opponent.weights, candidate.weights, depth);
    }
    return score;
}

Candidate makeChild(const Candidate& first, const Candidate& second,
                    std::mt19937& generator) {
    std::uniform_real_distribution<float> choose(0.0f, 1.0f);
    std::normal_distribution<float> mutation(0.0f, 0.35f);
    Candidate child;
    auto inherit = [&](float firstValue, float secondValue) {
        const float inherited = choose(generator) < 0.5f ? firstValue : secondValue;
        return clampWeight(inherited + mutation(generator));
    };
    child.weights.cornerControl = inherit(first.weights.cornerControl, second.weights.cornerControl);
    child.weights.potentialCorners = inherit(first.weights.potentialCorners, second.weights.potentialCorners);
    child.weights.stability = inherit(first.weights.stability, second.weights.stability);
    child.weights.mobility = inherit(first.weights.mobility, second.weights.mobility);
    child.weights.coinParity = inherit(first.weights.coinParity, second.weights.coinParity);
    return child;
}

} // namespace

int main(int argc, char* argv[]) {
    const int generations = argc > 1 ? std::stoi(argv[1]) : 10;
    const int populationSize = argc > 2 ? std::stoi(argv[2]) : 12;
    const int depth = argc > 3 ? std::stoi(argv[3]) : 3;
    if (generations < 1 || populationSize < 4 || depth < 1) {
        std::cerr << "Usage: tune_weights [generations] [population-size] [depth]\n";
        return 1;
    }

    std::mt19937 generator(20260824);
    std::uniform_real_distribution<float> initialWeight(0.0f, 5.0f);
    std::vector<Candidate> population(populationSize);
    for (Candidate& candidate : population) {
        candidate.weights.cornerControl = initialWeight(generator);
        candidate.weights.potentialCorners = initialWeight(generator);
        candidate.weights.stability = initialWeight(generator);
        candidate.weights.mobility = initialWeight(generator);
        candidate.weights.coinParity = initialWeight(generator);
    }

    for (int generation = 0; generation < generations; ++generation) {
        for (Candidate& candidate : population)
            candidate.fitness = evaluateCandidate(candidate, population, depth);
        std::sort(population.begin(), population.end(),
                  [](const Candidate& left, const Candidate& right) {
                      return left.fitness > right.fitness;
                  });

        std::cout << "generation " << generation + 1
                  << ": fitness " << population.front().fitness << '\n';
        const int eliteCount = std::max(2, populationSize / 4);
        for (int index = eliteCount; index < populationSize; ++index)
            population[index] = makeChild(
                population[index % eliteCount],
                population[(index + 1) % eliteCount],
                generator);
    }

    const Candidate& best = population.front();
    std::cout << std::fixed << std::setprecision(3)
              << "cornerControl=" << best.weights.cornerControl << '\n'
              << "potentialCorners=" << best.weights.potentialCorners << '\n'
              << "stability=" << best.weights.stability << '\n'
              << "mobility=" << best.weights.mobility << '\n'
              << "coinParity=" << best.weights.coinParity << '\n';
}