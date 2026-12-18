# Changelog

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
