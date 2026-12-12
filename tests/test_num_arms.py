"""MSVC 19.50 conditional regression. The unsafe program must fail the source check."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import check


REPRO = """#include "simant/num.hpp"
using simant::i16;
struct Command { i16 value; };
int main(int argc, char**) {
    const i16 mode = i16::wrap(argc - 1);
    Command cmd{mode < 2 ? mode ^ 1 : i16{0}};
    return cmd.value.raw() != (argc == 1 ? 1 : 0);
}
"""


class NumArms(unittest.TestCase):
    def test_source_tree(self):
        # Also enforce the guard for direct CMake/CTest builds.
        check.check_num_arms()

    def test_reproducer(self):
        self.assertEqual(list(check.unsafe_num_arms(REPRO)), [6])

    def test_other_spellings(self):
        for expr in ("b ? i16{-1} : a", "b ? a : u8(7)", "b ? (simant::u16{key}) : a",
                     "b ? static_cast<const i32>(0) : a", "b ? a : (u32)0",
                     "b ? a : Num<std::int8_t>{-1}", "b ? (x ? y : z) : i8{1}",
                     "b ? i16{1} : i16{2} + a", "b ? a\n: /* value */\n i16 {0}"):
            with self.subTest(expr=expr):
                self.assertTrue(list(check.unsafe_num_arms(expr)))

    def test_controls(self):
        for expr in ("b ? a : zero", "b ? a ^ 1 : i16::wrap(n)", "b ? i16{-1} : i16{0xff};",
                     'b ? "x : i16{0}" : "y"', "/* b ? i16{0} : x */", "b ? a : x + simant::i16{1}"):
            with self.subTest(expr=expr):
                self.assertEqual(list(check.unsafe_num_arms(expr)), [])


if __name__ == "__main__":
    unittest.main()
