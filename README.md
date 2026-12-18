# ulpscope

**Exhaustive ULP verification for bf16, f16 and fp8, and sampled checks for
f32, f64 and SIMD vector math.**

[![CI](https://github.com/udaykiriti/ulpscope/actions/workflows/ci.yml/badge.svg)](https://github.com/udaykiriti/ulpscope/actions/workflows/ci.yml)
[![release](https://img.shields.io/github/v/tag/udaykiriti/ulpscope?label=release)](https://github.com/udaykiriti/ulpscope/tags)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/GUI-Qt%206-41CD52?logo=qt&logoColor=white)
![MPFR](https://img.shields.io/badge/reference-MPFR-8A2BE2)
![Linux x86-64](https://img.shields.io/badge/platform-Linux%20x86--64-FCC624?logo=linux&logoColor=black)
[![MIT license](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

![A scan of lgammabf16: the ULP plot, the worst-case table and the scan options](docs/screenshots/ulpscope-scan.png)

`bfloat16` and `float16` have only 65,536 distinct inputs. That means you can
check *every single one* against a correctly rounded MPFR reference, instantly,
and know precisely which inputs your implementation gets wrong. That is what
this does.

It exists for the moment after you write or port a low-precision math function
and want to know exactly where it stops being correctly rounded, rather than
guessing from a handful of spot checks.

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
ctest --test-dir build --output-on-failure
./build/ulpscope                              # the GUI
./build/ulpscope-check /lib64/libmvec.so.1    # headless, for CI
```

A demo library with deliberately varied quality is loaded on startup, so there
is something to look at immediately. Try `sqrtbf16` (clean), then
`lgammabf16` (1 ULP on most inputs), then `sqrtdfbf16` (double-rounded).

ulpscope runs on x86-64 Linux: it reads ELF symbol tables and calls
functions through the System V calling conventions.

f32 and f64 have too many inputs to check them all, so they are checked on a
seeded random sample or a range of bit patterns.

## What it does

![Library sweep of the demo library, worst functions first](docs/screenshots/ulpscope-sweep.png)

- **Inspect** any value of e4m3, e5m2, f16, bf16, f32 or f64 down to its bits.
- **Scan** one function over every input and compare each result against MPFR.
- **Sweep** a whole library and rank its functions by error.
- **Analyse** the errors on a zoomable ULP plot and a worst-case table.
- **Export** failing inputs as a C test table, an llvm-libc lit test or CSV.
- **Gate CI** with `ulpscope-check`, which fails a build when a function gets worse.
- **Check SIMD** functions from glibc's libmvec or OpenMP `declare simd`, lane by lane.

More: [features](docs/features.md) · [checking your own library](docs/your-library.md) ·
[the demo library](docs/demo.md) · [vector functions](docs/simd.md) ·
[sharp edges](docs/sharp-edges.md)

## Command line and CI

```sh
ulpscope-check /lib64/libm.so.6 sinf expf             # fail on any mismatch
ulpscope-check build/libfoo.so --tolerance 1        # allow 1 ULP
ulpscope-check build/libfoo.so --json report.json   # machine-readable report
ulpscope-check build/libfoo.so --baseline main.json # fail only on regressions
ulpscope-check new/libfoo.so --compare old/libfoo.so  # two builds side by side
```

Exit status: 0 pass, 1 a function is above tolerance or worse than before,
2 usage or load error. A failing function's worst input is printed, and the
JSON report lists its ten worst. See [docs/cli.md](docs/cli.md) for what counts as a
regression and a GitHub Actions example.

## Installing

```sh
sudo cmake --install build --prefix /usr/local
```

Arch and openSUSE packages: see [docs/install.md](docs/install.md).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for the layout and tests, and
[CHANGELOG.md](CHANGELOG.md) for what changed.

## License

MIT. See [LICENSE](LICENSE).
