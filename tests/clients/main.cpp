#include <simant/engine.hpp>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

void run(const simant::SineTable&);

int main() try {
    if (!std::getenv("SIMANT_ASSETS")) {
        std::cerr << "Set SIMANT_ASSETS for the decoded sine fixture\n";
        return 77;
    }
    simant::SineTable sine{};
    std::ifstream in("sine.txt");
    for (auto& sample : sine)
        if (!(in >> sample)) throw std::runtime_error("Missing or incomplete decoded sine.txt");
    run(sine);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
