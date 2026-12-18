# Command line and CI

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

[Back to the README](../README.md)
