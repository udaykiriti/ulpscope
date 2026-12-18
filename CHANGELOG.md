# Changelog

## Unreleased

- CI on GitHub Actions: g++, clang++ and ASan+UBSan builds, with the
  checker's report and screenshots kept as artifacts. A release workflow builds
  an AppImage and a tarball from a tag.
- Functions named only by their ABI get the matching format: `sinf` is
  checked as f32 and `sqrt_double` as f64, not bf16. Wrappers such as
  `sqrtbf16_d` keep their own format.
- JSON reports and `ulpscope-check` output include the worst inputs.
- A desktop entry and icon are installed; `ulpscope --version`.
- Fixed: the GUI's random sample size was capped at 1 input, because its
  maximum overflowed an int.
- Fixed: a crash whenever a library failed to load (dlerror read twice).
- Fixed: the installed GUI finds its demo library relative to itself, so a
  relocated install or an AppImage works.
- Fixed: a test that could never fail (operator precedence), which now checks
  the largest finite value of every format correctly.

## 0.2.0

- `ulpscope-check`, a headless checker for CI: exit status, JSON reports, a
  regression gate against a baseline, and two builds compared side by side.
- Vector (SIMD) functions: glibc libmvec and OpenMP `declare simd` symbols,
  SSE and AVX2, with lane-bug detection.
- glibc's IFUNC entry points are now listed, so most of libm and libmvec is
  visible.
- `cmake --install`, an Arch PKGBUILD and an openSUSE spec.
- Fixed: the library sweep table showed a literal "%1 mismatching", and
  several labels said "UPL" for ULP.

## 0.1.0

- First version: bit inspector, exhaustive and sampled scans, library sweep,
  ULP plot, worst-case table, and C, lit and CSV export.
