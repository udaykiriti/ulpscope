# The demo library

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

[Back to the README](../README.md)
