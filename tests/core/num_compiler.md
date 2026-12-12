# Checking the DOS integer model

Run `python tools/num_oracle.py D:/Prog/simant_recon` to regenerate the two text
files. CTest only needs the files. The reference run used `simant_recon`
`9d7045286c2511d5d7276846f6335a9e5af1c845`, Microsoft C 6.00AX
`/AL /Os /Oe` (the pinned profile adds `/EM`) and Unicorn 2.1.4 in 16-bit mode.
The compiler wrapper verifies the DOSBox-X and compiler hashes. The execution
harness loads the hash-locked executable for the stack check and arithmetic
helpers. For `__aFulshr`, absent from the game, the generator loads the far
entry of `ulshr.asm` from the hash-checked Microsoft LIBH.LIB.

Each probe takes typed parameters and returns an unsigned long. Each line in
`num_compiler.txt` gives the left type and value, operator, right type and
value, then DX:AX in decimal. Thus a signed word result of -1 is 4294967295,
while an unsigned word result of 65535 is 65535. Unary operations use `- 0`
as the unused operand. For `to` (implicit assignment) and `cast` the right type
is the destination. Compound operations return the updated left operand.
The sample combines boundary pairs, random pairs (seed `0x600A`), every legal
shift count and selected counts on either side of the instruction limits.

## Exceptional inputs

`num_excluded.txt` inserts the reason before the observed result. `DE` means
interrupt 0. The test requires `Fault` on these lines, even when DOS returns a
number. Both files include the compound forms.

| Reason | Cases | Observed behaviour |
| --- | ---: | --- |
| zero | 1,240 | Every division or remainder by zero triggered DE, including calls to the long helpers. |
| overflow | 12 | Two signed chars use byte IDIV. Signed int divided by signed char or int uses word IDIV. Minimum divided by -1 triggers DE for both quotient and remainder. |
| overflow | 12 | For long minimum and -1, `__aFldiv` returns 2147483648 (bits `0x80000000`) and `__aFlrem` returns 0. |
| count | 17,344 | Negative counts and counts at least 16 (promoted char or word) or 32 (long) follow the sequences below. |

All six count types supply CL. For the direct shift instructions Unicorn uses
`count & 31`. Other DOS CPUs may differ. Plain char left shift extends to AX
first. Char right shift and
compound char shifts operate on AL. Word operations use AX. SHL and SHR fill
with zeros, SAR with the sign bit. For example, shifting a word 1 left by 16,
32 and 33 returns 0, 1 and 2 respectively.

The long helpers clear CH and skip the loop for zero. Otherwise they perform
`count & 255` single-bit shifts. `__aFlshl` uses SHL AX then RCL DX.
`__aFlshr` uses SAR DX then RCR AX, and `__aFulshr` uses SHR DX then RCR AX.
Thus shifting long 1 left by 32, 255, 256 and 257 returns 0, 0, 1 and 2.
Signed right shift of a negative long by 32 or 255 returns all ones.

## Review of src/simulation

The review used recon's `csrc.tokenize` on all 44 C files and inspected the
expressions in context. The fixture checks individual operations with variable
operands. Full expression evaluation still needs function vectors.

| Status | Rule and source example |
| --- | --- |
| Covered | All six integer types, promotions, arithmetic, shifts, bitwise operations, comparisons in both orders, and assignment conversions. Examples include the long products in `food_water_counts.c:529`, mixed long arithmetic in `strategy.c:212` and narrowing in `black_nest.c:716-722`. |
| Added | Byte IDIV overflow and mixed signed/unsigned char `/=` and `%=`. The latter use unsigned byte DIV in either order. Plain mixed `/` and `%` use signed word IDIV. No `/=` or `%=` tokens occur in these simulation files. |
| Covered | Plain char is signed (e.g. negative offsets in `yard.c:20-24`). The probes include casts to plain char, prefix and postfix increments and decrements, unary plus, and the truth values of `!`, `&&`, `||`. C++ provides short-circuit evaluation. |
| Out of scope | C comparison and logical results have type int. Num returns bool. When storing a condition as in `TileCanBeMovedOn` (`life_tiles.c:1331`), select `i16{1}` or `i16{0}` explicitly. |
| Out of scope | C++ controls `?:`, `switch` and sequencing. Convert conditional arms to the C result type before selection when needed, keep side effects lazy, and switch on the promoted value. Examples include `yard.c:802` and `black_nest.c:109`. |
| Out of scope | The host parses literal suffixes and bases. Use `i32{100}` for `100L` in `strategy.c:173`, `u32{65535}` for `65535UL` at line 212, and `u16{0xc000}` in `world_generation.c:421`. |
| Out of scope | Pointer arithmetic, variadic calling conventions and inline assembly (e.g. `SRand1` in `random.c`) require their own translation and verification. |

Separate constant-operand probes showed why the parameter qualification matters.
With a signed char parameter `x = -128`, MSC emits NEG AX for `x / -1`, returning
128. Use an int divisor for that expression. With a signed char or int parameter
`x = -1`, `x < 1u` returns 1 (signed branch), while `x < y` with unsigned
parameter `y = 1` returns 0. The scan found neither a literal -1 divisor nor a
small unsigned int suffix in the simulation C expressions. The model does not
attempt to reproduce context-dependent optimizer rewrites.

## Host compiler regression in conditional expressions

For `i16 mode`, both `mode ^ 1` and `i16{0}` are `i16` prvalues. C++20
[expr.cond] gives `mode < 2 ? mode ^ 1 : i16{0}` the value of the selected
operand. The immediate invocation `i16{0}` satisfies [expr.const]. The
condition can be evaluated at runtime.

MSVC 19.50 x64 left the result uninitialised when selecting the other arm
in a local, aggregate member or return value, in Debug and Release. Either
arm can contain the immediate constructor. The reproducer in
`tests/test_num_arms.py` fails without a diagnostic. Naming the constant
before the conditional works, as do two simple literal arms.

C++20 [over.oper] does not allow overloading `?:`. Removing conversions
between integer widths would leave these same-type arms valid. The literal
constructor must stay immediate to reject runtime built-ins and out-of-range
literals. Consequently `tools/check.py` checks the source spellings, including
casts, and allows matching pairs such as `flag ? i16{1} : i16{0}`. Use a
named constant or an `if` when one arm is computed.
