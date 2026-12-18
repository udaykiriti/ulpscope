# Features

## Inspect

**Bit inspector.** Type a value as a decimal, a C99 hex float, or a hex bit
pattern, or just click the bits. See the sign, exponent and mantissa split, the
exact decimal and hex float, the class (normal, denormal, zero, infinity, NaN),
the spacing at that value, and the neighbours on either side.

Covers six formats: `e4m3`, `e5m2`, `f16`, `bf16`, `f32`, `f64`.

## Scan

**Whole-input scan.** Point it at a `.so`, pick a function, and it evaluates
that function over every input and compares each result against MPFR. For the
16-bit formats that is all 65,536 of them, in well under a second.

**Library sweep.** Check every exported function that ulpscope can both call
and reference, then get them ranked by error. When you pick up an unfamiliar
math library, this is the question you actually want answered: which functions
are wrong, and by how much.

**Input filters.** Restrict a scan to a class (zero, normal, denormal,
infinity, NaN) or to an exponent range. An exhaustive bf16 sweep is cheap
enough that the useful question is usually "what does this break *on*?" rather
than "is anything broken?". If a filter admits fewer inputs than you asked for,
ulpscope says so instead of reporting a short scan as a success.

**Argument modes.** For two- and three-argument functions, choose whether the
trailing arguments are *fixed*, *randomised*, or *neighbouring* the first
argument. Neighbouring is what makes `fmin`, `fmax`, `fdim` and `copysign`
testable at all: their defects live at equality, at orderings, and at the
signed-zero boundary, and no fixed second argument ever reaches any of those.

**Reference override.** For a symbol whose name does not reduce to a known
function, say what it implements. `log2_viaf32` is `log2`, but no amount of
suffix stripping gets there. Without an override such a symbol can only be
checked by hand, and an unnoticed failure there looks like a function that is
wrong on every input. With one, a missing reference is a clear error rather
than a 100 percent mismatch rate.

**Tolerance.** Declare 1 ULP acceptable when a function genuinely cannot be
correctly rounded everywhere. Zero, the default, demands correct rounding.

![Library sweep of the demo library, worst functions first](screenshots/ulpscope-sweep.png)

## Analyse

**ULP plot.** Input on x, error in ULP on y. Click a point to see the input,
your output, the expected output and the bits. Colour by result or by input
class. The wheel zooms, a left drag pans, and right-click or double-click
resets. The y axis rescales to what is visible, so zooming into a quiet region
is not flattened by an outlier somewhere else.

**Worst-case table.** Sorted by error, filterable to mismatches only, with
per-class error counts and a summary that names the class actually holding the
failures.

## Export

Failing inputs as a standalone C test table, as an llvm-libc style lit test, as
CSV, and the whole library sweep as CSV. The case limit is adjustable.

[Back to the README](../README.md)
