# Checking your own library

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

[Back to the README](../README.md)
