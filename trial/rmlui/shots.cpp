#include <string_view>
int run_trial(bool measure, bool test);
int main(int argc, char** argv) {
    return run_trial(false, argc == 2 && std::string_view(argv[1]) == "--check");
}
