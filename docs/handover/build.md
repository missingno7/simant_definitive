# Build and test an engine-only application

[Handover](README.md) · [Single source file](../../tests/example/main.cpp)

Use CMake 3.24+, a C++20 compiler and Python 3 for the repository build.
The commands below run in PowerShell at the repository root with CMake,
GCC and `mingw32-make` on PATH. On other platforms choose an installed
generator and adjust the executable suffix. No SDL SDK is required.

## Try a Quick Game

Set `SIMANT_ASSETS` to your DOS directory with `SHARED.NDX` and
`SHARED.DAT`. The sample needs no Windows files. Start with a separate
build directory so a desktop configuration can't affect this check.

```powershell
$env:SIMANT_ASSETS = "D:/Prog/simant_recon/assets"
cmake -S . -B build/headless -G "MinGW Makefiles" -DBUILD_TESTING=ON -DCMAKE_DISABLE_FIND_PACKAGE_SDL3=ON -DCMAKE_DISABLE_FIND_PACKAGE_SDL3_ttf=ON
cmake --build build/headless --target simant_example
ctest --test-dir build/headless -R '^simant_example$' -V
```

Look for `Skipping simant frontend` at configure time. CTest automatically
runs `client_sine` before `simant_example`. Both should pass. Without
`SIMANT_ASSETS` the fixture and sample can skip, so check the individual
results. A specified directory with missing data is an error.

The [fixture executable](../../tests/resources/client_sine.cpp) links
`simant_resources` to write `sine.txt` in the build tree. It is a build
dependency only. The sample links `simant_engine` and its private core.
Once decoded, run directly with the file as the sole argument.

```powershell
.\build\headless\tests\simant_example.exe .\build\headless\tests\clients\sine.txt
```

You should see the walk end as control passes to the spider, a save
restored at step one, colony statistics and a map around the original
ant (`@`) at step 33. A missed transition, changed save or unexpected
interruption makes the program exit unsuccessfully, even in Release.

## Add your own executable

For a standalone check, save this as `probe.cpp` at the repository root.
It reads the same decoded samples on standard input.

```cpp
#include <simant/engine.hpp>
#include <iostream>

int main() {
    simant::SineTable sine{};
    for (auto& sample : sine) {
        if (!(std::cin >> sample)) {
            std::cerr << "Expected 64 signed sine samples\n";
            return 1;
        }
    }
    simant::Engine game(simant::GameType::quick, {2, 12345, 305419896}, sine);
    std::cout << game.state().black.adults << '\n';
}
```

Add these lines after `add_subdirectory(engine)` in the
[root CMake file](../../CMakeLists.txt). This target works with
`BUILD_TESTING=OFF` too.

```cmake
add_executable(probe probe.cpp)
target_link_libraries(probe PRIVATE simant_engine)
```

```powershell
cmake -S . -B build/headless
cmake --build build/headless --target probe
Get-Content build/headless/tests/clients/sine.txt | .\build\headless\probe.exe
```

For repository checks use `python tools/check.py --generator "MinGW Makefiles"`.
The [public API test](../../tests/engine/client.cpp) checks refusals and
observation independence. The [replay client](../../tests/clients/replay.cpp)
compares state and all three output streams after loading. Follow those
patterns when adding [CTest cases](../../tests/CMakeLists.txt).
