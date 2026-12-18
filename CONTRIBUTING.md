# Contributing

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

Commits are signed off (`git commit -s`).
