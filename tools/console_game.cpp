#include "ConsoleGame.hpp"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    int depth = 6;
    if (argc > 1) {
        try {
            depth = std::stoi(argv[1]);
        } catch (const std::exception&) {
            std::cerr << "Depth must be an integer.\n";
            return EXIT_FAILURE;
        }
    }
    if (depth < 0 || depth > 11) {
        std::cerr << "Depth must be between 0 and 11.\n";
        return EXIT_FAILURE;
    }

    othello::ConsoleGame game(depth);
    return game.run(std::cin, std::cout) ? EXIT_SUCCESS : EXIT_FAILURE;
}
