# Command line and CI

`ulpscope-check` runs the library sweep without a display and sets its exit
status, so a CI job fails when a math library gets worse.

```sh
ulpscope-check /lib64/libm.so.6 sinf expf             # fail on any mismatch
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
the same way as the GUI. The format comes from the name: a suffix such as
`bf16` or `e4m3` first, then the ABI, so `sinf` is f32 and `sqrt_double` is
f64. `--format` sets it for names that say neither.

The JSON report lists up to ten worst inputs per function, with their bits,
the expected and the actual result. Values are strings, because JSON has no
NaN or infinity and those are often the failing values; an error with no ULP
distance, such as NaN against a number, has `"ulp": null`.

A CI step can keep the report from the main branch and gate pull requests on
it:

```yaml
- run: ulpscope-check build/libmymath.so --baseline ci/ulp-baseline.json --json ulp.json
- uses: actions/upload-artifact@v4
  if: always()
  with: { name: ulp-report, path: ulp.json }
```

[Back to the README](../README.md)
