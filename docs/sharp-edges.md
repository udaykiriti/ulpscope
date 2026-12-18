# Sharp edges

Things that cost real time to discover, all commented at the point they matter
in the source.

### MPFR cannot round to IEEE subnormals through emin and emax

MPFR clamps the exponent range, but it does not coarsen the significand grid
for subnormal values the way IEEE does. Measured on f16, rounding
`5.9212671107461366e-05` at precision 11 gave `993.5 * 2^-24` for *every*
value of `emin`, where IEEE requires `993 * 2^-24`: the IEEE subnormal grid is
one step of `2^(1-bias-mantBits)`, which is coarser than 11 significant bits
at that magnitude.

`MpfrRounder` therefore never sets `emin` or `emax`. It handles the two cases
separately: subnormals by an exact power-of-two shift followed by
`mpfr_get_si(..., MPFR_RNDN)`, which is round-to-nearest-ties-to-even and so is
exactly the IEEE rule, and normals by rounding to `1 + mantBits` significant
bits at a wide exponent range. See `src/core/mpfr_util.h`.

### Never round a reference through a double

`mpfr_get_d` at 200 bits followed by a second rounding to bf16 is double
rounding, and can disagree with the single correct rounding.
`MpfrRounder::roundFromMpfr` rounds straight into the target format.

### Test rounding against an oracle, not against itself

Checking `encode(decode(b)) == b` for every input passes even when the encoder
is wrong, because it never sees a value the format cannot already hold. That is
exactly why the subnormal bug above survived an exhaustive 65,536 input test.
`testAgainstCompilerRounding` compares against the compiler's own conversions
from `double` to `__bf16` and `_Float16`, which are an independent,
correctly-rounded implementation.

### An unguarded loop over the input space will take the machine down with it

One `Sample` is about 72 bytes, so an exhaustive f32 scan asks for around
300 GB, and an exhaustive f64 scan effectively never terminates.
`Scanner::run` refuses any exhaustive scan above 2^24 inputs, so no caller,
whether UI, script, or something added later, can trigger it.

To ask "does this filter match anything?", use `countAdmittedInputs(cfg, cap)`.
Never enumerate: the enumeration is the thing that kills you. This one was
learned the hard way, when an inverted confirmation dialog meant that answering
"don't sample" was the option that ran the impossible scan.

### glibc's math functions are IFUNCs, not plain functions

Most libm and libmvec entry points are `STT_GNU_IFUNC` symbols: glibc picks the
implementation for the CPU at load time. A symbol reader that keeps only
`STT_FUNC` sees two thirds of libmvec vanish without an error. `dlsym`
resolves an IFUNC like any function, so `listElfSymbols` accepts both.

### A wrong calling convention does not fail, it returns garbage

Calling an fp8 or double-ABI function through the bf16 convention produces
plausible numbers and a 100 percent mismatch rate rather than an error.

### fp8 has no native hardware type

`_Float16` and `__bf16` travel in the low 16 bits of an SSE register. fp8
travels in `%dil` and returns in `%al`. Passing `1.0f` where a `__bf16`
argument is expected makes the callee read zero, with no error anywhere.

### bf16 and f16 are both 16 bits wide

Anything keyed on bit width, such as a combo box's item data or a cache, will
conflate them. Key on the format index.

### lgamma is log absolute gamma, not NaN where gamma is negative

`lgamma(-0.5)` is `1.2655...`, a perfectly finite answer. MPFR reports the sign
of gamma separately and it must be discarded, or the reference disagrees with
every real libc.

### Benchmark what you draw, and count the pixels

A micro-benchmark of the scatter plot found `drawPoints` far faster than
65,536 individual `drawEllipse` calls, and `drawPoints` with `NoPen` set draws
nothing at all. The "1 ms" was a no-op and the plot was blank. `QPainterPath`
was both slower than the original and rasterised away most of the points, so a
first attempt at batching made things worse. `bench/plotbench.cpp` therefore
reports painted pixels alongside timing, so that a fast no-op cannot read as a
good result. End to end, repaint went from 72 ms to 5.9 ms for 65,536 points,
and from 1.15 s to 80 ms for a million.

### Truncating a float is not a rounding error

Round-to-nearest and truncation only disagree when the discarded bits are
exactly one half, which essentially never happens for a transcendental result.
An early version of the demo "rounded toward zero" that way, and ulpscope
correctly reported zero mismatches for it.

### Dock areas arrange around the central widget

With no central widget, or one that can be squeezed to nothing, Qt hands the
entire middle row to the right-hand dock. A right-side panel then renders as a
full-width band and the plot gets squashed. The empty central widget and its
minimum width in `MainWindow` are load-bearing, not decoration.

### resizeDocks is a request, and it is discarded before the first layout

Calling it while building the UI does nothing, because the dock areas have no
sizes yet. The default arrangement is applied from a deferred call in
`showEvent` for that reason.

[Back to the README](../README.md)
