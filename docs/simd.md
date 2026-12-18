# Vector (SIMD) functions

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

[Back to the README](../README.md)
