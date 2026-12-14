#include <simant/decode_content.hpp>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

int main() {
    const auto* assets = std::getenv("SIMANT_ASSETS");
    if (!assets) {
        std::cerr << "Set SIMANT_ASSETS to decode the clients' sine table\n";
        return 77;
    }
    using namespace simant::resources;
    std::ofstream out("sine.txt");
    for (auto sample : decode_sine(read_database(assets, "SHARED"))) out << sample << '\n';
    out.close();
    if (!out) throw std::runtime_error("Cannot write sine.txt");
}
