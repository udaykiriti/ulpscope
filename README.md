# ulpscope

**Exhaustive ULP verification for bf16, f16 and fp8, and sampled checks for
f32, f64 and SIMD vector math.**

[![release](https://img.shields.io/github/v/tag/udaykiriti/ulpscope?label=release)](https://github.com/udaykiriti/ulpscope/tags)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/GUI-Qt%206-41CD52?logo=qt&logoColor=white)
![MPFR](https://img.shields.io/badge/reference-MPFR-8A2BE2)
![Linux x86-64](https://img.shields.io/badge/platform-Linux%20x86--64-FCC624?logo=linux&logoColor=black)
[![MIT license](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

[Quick start](#quick-start) ·
[What it does](#what-it-does) ·
[Command line and CI](#command-line-and-ci) ·
[SIMD](#vector-simd-functions) ·
[Your own library](#pointing-it-at-your-own-library) ·
[Sharp edges](#sharp-edges) ·
[Installing](#installing)

![A scan of lgammabf16: the ULP plot, the worst-case table and the scan options](docs/screenshots/ulpscope-scan.png)

`bfloat16` and `float16` have only 65,536 distinct inputs. That means you can
check *every single one* against a correctly rounded MPFR reference, instantly,
and know precisely which inputs your implementation gets wrong. That is what
this does.

It exists for the moment after you write or port a low-precision math function
and want to know exactly where it stops being correctly rounded, rather than
guessing from a handful of spot checks.

---

## Quick start

Install the build dependencies: Qt 6 (Core, Gui, Widgets), MPFR with its
headers, CMake 3.20+ and a C++20 compiler.

```sh
sudo zypper install qt6-base-devel mpfr-devel cmake gcc-c++         # openSUSE
sudo pacman -S --needed qt6-base mpfr cmake                         # Arch
sudo apt install qt6-base-dev libmpfr-dev cmake g++                 # Debian, Ubuntu
sudo dnf install qt6-qtbase-devel mpfr-devel cmake gcc-c++          # Fedora
```

Then build, test and run:

```sh
git clone https://github.com/udaykiriti/ulpscope.git
cd ulpscope
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j4
ctest --test-dir build --output-on-failure   # 234 checks
./build/ulpscope                              # the GUI
./build/ulpscope-check /lib64/libmvec.so.1    # headless, for CI
```

A demo library with deliberately varied quality is loaded on startup, so there
is something to look at immediately. Try `sqrtbf16` (clean), then
`lgammabf16` (1 ULP on most inputs), then `sqrtdfbf16` (double-rounded).

ulpscope runs on x86-64 Linux: it reads ELF symbol tables and calls
functions through the System V calling conventions.

### New in 0.2.0

- `ulpscope-check`, a headless checker for CI: exit status, JSON reports, a
  regression gate against a baseline, and two builds compared side by side.
- Vector (SIMD) functions: glibc libmvec and OpenMP `declare simd` symbols,
  SSE and AVX2, with lane-bug detection.
- glibc's IFUNC entry points are now listed, so most of libm and libmvec is
  visible.
- `cmake --install`, an Arch PKGBUILD and an openSUSE spec.

---

## What it does

### Inspect

**Bit inspector.** Type a value as a decimal, a C99 hex float, or a hex bit
pattern, or just click the bits. See the sign, exponent and mantissa split, the
exact decimal and hex float, the class (normal, denormal, zero, infinity, NaN),
the spacing at that value, and the neighbours on either side.

Covers six formats: `e4m3`, `e5m2`, `f16`, `bf16`, `f32`, `f64`.

### Scan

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

![Library sweep of the demo library, worst functions first](docs/screenshots/ulpscope-sweep.png)

### Analyse

**ULP plot.** Input on x, error in ULP on y. Click a point to see the input,
your output, the expected output and the bits. Colour by result or by input
class. The wheel zooms, a left drag pans, and right-click or double-click
resets. The y axis rescales to what is visible, so zooming into a quiet region
is not flattened by an outlier somewhere else.

**Worst-case table.** Sorted by error, filterable to mismatches only, with
per-class error counts and a summary that names the class actually holding the
failures.

### Export

Failing inputs as a standalone C test table, as an llvm-libc style lit test, as
CSV, and the whole library sweep as CSV. The case limit is adjustable.

---

## Command line and CI

`ulpscope-check` runs the library sweep without a display and sets its exit
status, so a CI job fails when a math library gets worse.

```sh
ulpscope-check libm.so.6 sinf expf --format f32     # fail on any mismatch
ulpscope-check build/libfoo.so --tolerance 1        # allow 1 ULP
ulpscope-check build/libfoo.so --json report.json   # machine-readable report
ulpscope-check build/libfoo.so --baseline main.json # fail only on regressions
ulpscope-check new/libfoo.so --compare old/libfoo.so  # two builds side by side
```

| Exit | Meaning |
| --- | --- |
| 0 | pass |
| 1 | a function is above tolerance, or with `--baseline`/`--compare`, worse than before |
| 2 | usage error, or the library cannot be loaded |

With no symbol names it checks every exported function that has a reference
and a known arity, the same set as **Scan all functions** in the GUI.

A regression is a higher mismatch *rate*, a larger maximum error, a function
that ran before and now fails or is missing, or a new function that is not
clean. Rates rather than counts, so a report taken with a different
`--sample` size still compares fairly.

`--sample N` and `--range lo:hi` (bit patterns, hex accepted) select inputs
the same way as the GUI. `--format` sets the format for names that do not
imply one, so `sinf` from libm is checked as f32 rather than bf16.

A CI step can keep the report from the main branch and gate pull requests on
it:

```yaml
- run: ulpscope-check build/libmymath.so --baseline ci/ulp-baseline.json --json ulp.json
- uses: actions/upload-artifact@v4
  if: always()
  with: { name: ulp-report, path: ulp.json }
```

---

## Vector (SIMD) functions

ulpscope calls functions that use the x86-64 vector function ABI, the
`_ZGV<isa>N<lanes><v...>_<name>` symbols exported by glibc's libmvec and by
OpenMP `declare simd`. Format, ABI and arity all come from the name:
`_ZGVdN8v_sinf` is eight floats in a ymm register, checked as f32 against
`sin`.

Each input goes into a rotating lane, chosen from its bits, and the other
lanes hold different values. A scan therefore exercises every lane, and a
lane that reads its neighbour's data gives a wrong answer instead of a lucky
right one. The demo's `_ZGVdN8v_sqrtf` has exactly that bug in its last lane,
and the sweep finds it on about one input in eight.

Checking all of glibc's libmvec takes one command:

```sh
ulpscope-check /lib64/libmvec.so.1
```

On glibc 2.44 that reports all 153 SSE, AVX and AVX2 entry points within
4 ULP, which is the bound glibc documents for libmvec.

Supported: SSE (`b`, 128-bit) and AVX/AVX2 (`c`, `d`, 256-bit), float and
double, one or two vector arguments. The 256-bit variants need an AVX2 CPU.
Masked variants, AVX-512 (`e`), and linear or uniform parameters, such as
`sincos`, are not called.

---

## Pointing it at your own library

ulpscope never links against your math library. It reaches it through `dlsym`,
so there is no FFI layer and no rebuild: build your functions as a shared
object with exported symbols, load it, pick one.

The **ABI** selector says how to call it.

| ABI | Signature | Use for |
| --- | --- | --- |
| `16-bit native` | `bf16 f(bf16)` | llvm-libc's own `__bf16` and `_Float16` signatures |
| `uint8_t f(uint8_t)` | `uint8_t f(uint8_t)` | fp8 e4m3 and e5m2, which have no native type |
| `double` | `double f(double)` | wrappers, or anything that promotes its argument |
| `float` | `float f(float)` | an honest f32 implementation |
| `vector 4 x float (SSE)` and others | `__m128 f(__m128)`, `__m256d f(__m256d)`, ... | libmvec and OpenMP `declare simd` functions |

The ABI and the format are both inferred from the symbol name. `sqrte4m3`
implies e4m3 and the integer ABI; `exp_f32` implies f32 and float. Choosing
either by hand overrides that.

A wrong ABI does not fail loudly, it returns garbage. That is why the library
sweep infers the format and ABI per function rather than applying one setting
to everything.

Argument count is inferred the same way: `pow` takes two, `lgammabf16` takes
one, and both can be overridden.

### Name resolution

Symbols are matched by stripping type suffixes, so `sqrtf`, `sqrtbf16`,
`sqrt_bf16`, `sqrt_f32` and `log2f128` all resolve. `sqrtdf` and `fsqrt` are
recognised aliases for `sqrt`. A name that matches nothing is reported, never
silently compared against the wrong function.

---

## Reference coverage

56 functions, which is everything llvm-libc's list needs:

```
sqrt cbrt exp exp2 exp10 expm1 log log2 log10 log1p logb ilogb
sin cos tan asin acos atan sinh cosh tanh asinh acosh atanh
fabs floor ceil round trunc rint nearbyint roundeven lrint llrint lround llround
lgamma tgamma digamma zeta erf erfc j0 j1 y0 y1
pow atan2 fmod remainder hypot fmin fmax fdim copysign fma
```

Adding one is a row in the table in `src/core/mpfrref.cpp`. So is adding a
format: a row in `formatSpecs()` in `src/core/format.cpp`. Nothing else needs
to change.

---

## Wide formats

f32 has 4 billion inputs and f64 has more, so exhaustive mode is not offered
for them. Use **Random sample**, which is seeded and therefore reproducible, or
**Range**. The generator is splitmix64 with a fixed seed, so the same
configuration always selects the same inputs.

`Scanner::run` refuses an exhaustive scan above 2^24 inputs rather than
attempting it. See the note on memory below for why that guard exists.

---

## Windows and layout

Every panel is a dock widget: scan options, input filter, ULP plot, results,
library sweep, bit inspector. Drag any of them to an edge, float them into
their own window, hide them, or tab them together. A float can be spread
across two monitors.

The arrangement is saved on exit and restored on the next run. **View, Reset
layout** puts everything back, and **View, Float all panels** undocks
everything at once.

The scan options are laid out in a grid rather than one long toolbar row,
because in a row the labels end up pressed against their controls and the
strip overflows.

---

## The demo library

`demo/bf16_demo.cpp` stands in for an implementation under test. It
deliberately varies in quality so the plot shows something on first run.

| Function | Behaviour | Result |
| --- | --- | --- |
| `sqrtbf16`, `expbf16`, `logbf16`, `sinbf16`, `erfbf16`, `cbrtbf16` | correctly rounded | 0 mismatches |
| `fabsbf16` | exact bit manipulation | 0 mismatches |
| `sqrte4m3` | correctly rounded fp8 | 0 mismatches |
| `sqrt_double`, `log_double` | correctly rounded f64 | 0 mismatches |
| `lgammabf16` | rounds toward zero | about 1 ULP on most inputs |
| `tgamma_bf16` | rounds away from zero | about 1 ULP on most inputs |
| `sqrtdfbf16` | `sqrt` via `powf` in `float`, so double-rounded | scattered errors |
| `loge5m2` | widens through f16 first, so double-rounded | fp8 rounding errors |
| `log2_viaf32` | computes in f32 and widens | f64 errors; needs a reference override |
| `fmaxf`, `fdimf` | wrong at the signed-zero boundary | found only by neighbouring args |
| `_ZGVbN4v_sqrtf`, `_ZGVbN2v_sqrt`, `_ZGVbN4vv_fmodf` | correct in every lane | 0 mismatches |
| `_ZGVdN8v_sqrtf` | last lane returns lane 0's result | about one input in eight |

`lgammabf16_d`, `sqrtbf16_d` and `powbf16_d` are double-ABI wrappers,
`sqrt_f32` and `lgamma_f32` are float-ABI, `sqrtf16`, `expf16`, `sinf16` and
`lgammaf16` are 16-bit f16, and `fmax_double`, `fminf`, `fmaxf` and `fdimf`
are two-argument. Every ABI, every format and all three argument modes have
something to exercise.

### A note on fmax and signed zero

C leaves `fmax(+0, -0)` and `fmin(+0, -0)` unspecified, so a correctly rounded
reference and a conforming implementation may legitimately disagree on those
two inputs. With **neighbouring** arguments, `fmax_double`, which is otherwise
correct, reports exactly three such cases out of 65,536. Those are not a defect,
and they are the reason a tolerance setting exists.

---

## Sharp edges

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

---

## Project layout

```
src/core/     numeric core, with no GUI dependencies
  format.*      IEEE-754 formats: decode, encode, ULP arithmetic
  mpfr_util.h   correctly rounded conversion into a target format
  mpfrref.*     the reference function registry
  dynlib.*      dlopen, ELF symbol enumeration, calling conventions
  scan.*        the scan engine, input filters, ULP comparison
  sweep.*       checking every function in a library
  exporter.*    test vector and CSV generation
  report.*      JSON reports and the regression check
src/cli/      ulpscope-check, the headless checker
src/ui/       Qt 6 widgets
demo/         the stand-in library
bench/        plot repaint benchmark
tests/        the ctest suite
packaging/    Arch PKGBUILD and openSUSE spec
```

`src/core` depends only on `QtCore` and `QtGui`, so the numeric core can be
reused from a command-line harness or a test without a display.

---

## Testing

`ctest` runs 234 checks, plus two runs of `ulpscope-check` against the demo
library: one that must fail and one that must pass. The parts worth knowing about:

- **Exhaustive round trips** for e4m3, e5m2, f16 and bf16: all 256 or 65,536
  inputs decode and re-encode identically, plus a sampled f32 check.
- **Cross-check against the compiler's own conversion**, which is the test
  that would have caught the subnormal bug.
- **`ulpOf` equals the gap to the next representable value**, for every normal
  value in every format.
- **Input-set completeness**: a restrictive filter plus random mode must report
  that fewer inputs exist than were requested, rather than returning a short
  scan as if it were complete.
- **A missing reference is an error**, not a scan reporting every input as
  wrong.
- **Neighbouring arguments reach what fixed arguments cannot**: a correct
  `fmax` looks clean with a fixed second argument and still shows its
  signed-zero cases when the arguments are neighbours.
- **Sweep and tolerance**: a 1 ULP tolerance must admit a 1 ULP defect and
  still reject a strict scan, and per-class mismatch counts must sum to the
  total.
- **Oversized exhaustive scans are refused**, before anything is allocated.
- **f64 end to end**, sampled, including a symbol that needs a reference
  override.
- **Calling-convention inference**, including that it declines to guess when a
  name is ambiguous.
- **Vector ABI**: name parsing, and scans that find a single-lane bug while
  passing the correct vector functions.
- **Reports**: a JSON round trip, and every kind of regression detected,
  without flagging the same mismatch rate at a different sample size.

Two helpers for headless machines:

```sh
./build/ulpscope --selftest shot.png   # runs scans, writes screenshots
cmake --build build --target ulpscope_bench   # repaint time and painted pixels
```

---

## Installing

`cmake --install build` puts `ulpscope` and `ulpscope-check` in `bin/`, and the
demo library in `lib/ulpscope/`, where the installed GUI finds it.

```sh
sudo cmake --install build --prefix /usr/local
```

Packages build from the [v0.2.0](https://github.com/udaykiriti/ulpscope/releases/tag/v0.2.0)
tag and run the test suite while building.

**Arch Linux**

```sh
mkdir ulpscope-pkg && cd ulpscope-pkg
curl -LO https://raw.githubusercontent.com/udaykiriti/ulpscope/v0.2.0/packaging/arch/PKGBUILD
makepkg -si
```

**openSUSE**

```sh
sudo zypper install rpm-build
mkdir -p ~/rpmbuild/SOURCES
curl -L -o ~/rpmbuild/SOURCES/ulpscope-0.2.0.tar.gz \
  https://github.com/udaykiriti/ulpscope/archive/refs/tags/v0.2.0.tar.gz
curl -LO https://raw.githubusercontent.com/udaykiriti/ulpscope/v0.2.0/packaging/opensuse/ulpscope.spec
rpmbuild -ba ulpscope.spec
sudo zypper install ~/rpmbuild/RPMS/x86_64/ulpscope-0.2.0-0.x86_64.rpm
```

The spec also works as is on the Open Build Service.

---

## License

MIT. See [LICENSE](LICENSE).
