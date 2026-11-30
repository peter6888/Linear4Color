# Explicit ring-12 trials

This milestone adds an opt-in closure path for ring size 12. The default closure
CLI and batch audit remain at ring≤11, with the earlier 292-case scope. This is
not an automatic expansion to all 779 ring-12 configurations.

## Try one case first

After rebuilding, compare the reported limits:

```sh
./build/l4c_closure --limits
./build/l4c_closure --experimental-ring12 --limits
```

The first reports `ring_max=11`; the second reports `ring_max=12`. Both retain
the 50,000,000 default candidate-mask budget. The library enumeration bound is
12; normal abstract/census diagnostic CLIs stay at their old ring≤11 range.
Fixed-boundary single-extension behavior is unchanged.

A limited driver invocation selects the first matching ring-12 header before
applying the filename limit:

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D \
  --output /tmp/l4c-ring12-trial \
  --experimental-ring12 --ring-size 12 --limit 1 \
  --move-budget 100000000 --timeout 30
```

For the pinned corpus the driver reports `discovered=8200 matched=779 selected=1`
and selects D0026. This does not select all 779. The measured result is
`complete=1` (exit 0); a slower machine can instead hit the explicit timeout.
A timeout/unknown result is not a reducibility counterexample.

Existing trial proofs can be rechecked without generation:

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D \
  --output /tmp/l4c-ring12-trial \
  --experimental-ring12 --ring-size 12 --limit 1 \
  --verify-only --timeout 30
```

The driver forwards the experiment flag during capability queries, generation,
and verification, and records the flags. An old binary that cannot report ring-12
support is rejected before trial search; rebuild it first. The experiment flag
must also precede direct `--verify`/`--instantiate` CLI actions.

## Direct fixture and budget behavior

`examples/D0026.conf` is the pinned MIT-licensed D0026 configuration, with only
whitespace normalized (copyright 2026 Yuta Inoue; see the existing third-party
license). It has 20 vertices and ring size 12.

```sh
./build/l4c_closure --experimental-ring12 --move-budget 100000000 examples/D0026.conf > /tmp/l4c-ring12.closure
./build/l4c_closure --experimental-ring12 --verify examples/D0026.conf /tmp/l4c-ring12.closure
```

D0026 has 22,144 canonical boundary classes. With 50,000,000 candidate checks,
search stops unknown with a **valid partial** certificate covering 15,986 classes.
With 100,000,000 allowed, it completes using 57,440,935 candidates, 105,119 base
search nodes and 16 rounds; standalone checking reports
`verified orbits=22144 certified=22144`. Verification does not consume the search
move budget. Partial certificates still never count as complete.

`--move-budget N` is an explicit unsigned integer override. It may be zero for a
controlled partial run; negative and overflowing inputs are rejected. Neither the
normal default budget nor the ring scope is raised automatically. Wall limits are
per subprocess and do not bound a whole multi-case invocation.

## Measured sample, not full coverage

Only the first four ring-12 filenames were selected in this milestone. All four
generated complete proofs and passed a later verification-only invocation, with
zero generation time in that second invocation. Their 88,576 boundary classes
are separate from the previously certified default subset.

| Configuration | Vertices | Base classes | Covered classes | Rounds | Candidate checks |
|---|---:|---:|---:|---:|---:|
| D0026 | 20 | 3,350 | 22,144 | 16 | 57,440,935 |
| D0027 | 20 | 3,350 | 22,144 | 16 | 57,679,057 |
| D0028 | 21 | 3,610 | 22,144 | 15 | 54,009,673 |
| D0029 | 21 | 4,024 | 22,144 | 13 | 41,768,693 |

The trial used a 100-million candidate budget and 30-second wall cap per
subprocess. Linux elapsed times were about 52 seconds for all four generation/
verification cases and 6.4 seconds for checking them again. These are not time
guarantees for another machine. The other **775 ring-12 configurations were not
run**; no full ring-12 or 1,071-configuration certification claim is made.

See [sample metadata and budget comparison](results/ring12_summary.json) and
[per-case records](results/ring12_sample.csv). The default full-directory audit
still has the earlier `complete=292 unsupported=7908` expected scope.

## Scope reporting and tests

`--ring-size N` filters well-formed headers before `--limit`. The manifest records
`discovered`, `matched`, `selected`, the filter, excluded invalid-header filenames
and a `ring_filter` / `ring_filter_prefix` scope. A four-case prefix never becomes
a claim about all matched files or the whole corpus. Without the experiment flag,
selected ring-12 cases remain unsupported. Use a separate trial output directory
to retain the familiar scope of your default audit's current manifest.

Run-template tables are now initialized lazily with thread-safe per-size guards.
Ordinary ring≤11 operations do not build the larger 12-run table. The same V1
format, exact DP counts, canonical ordering and full dependency checks apply;
the new 12-run template has 1,428 states. Packed encodings still have their
compile-time bound, and the 64 MiB payload cache is still not an RSS cap.

Linux CTest 13/13 passed. New tests exhaust all 4,096 binary pair-membership
profiles on a 12-cycle, assigning proper colors within each cyclic run, and
compare the complete ordered state lists and DP counts with the frozen Cartesian
oracle. Enumeration depends only on those membership profiles. Tests also cover
valid budget-limited partial records, malformed witnesses, normal CLI rejection,
explicit capability checks, ring filtering, invalid headers, argument bounds,
and verification-only forwarding. The first four default configurations were
regenerated with their old proof hashes intact; the existing exhaustive ring≤11
regressions remain. A fresh full 292-case rerun was not required for this sample.

This remains a finite sufficient-condition experiment under the documented disk
model. It is not a full corpus audit, discharging, simultaneous reduction, formal
proof-assistant verification or an O(n) coloring implementation.

## Second bounded batch

After the initial four-case pilot, a separate window selected matching filenames
5–8: D0030, D0031, D0033 and D0131. All four generated complete certificates
and passed a separate verification-only invocation. The generation/checking run
took about 40.7 seconds on this Linux host. This brings the measured total to
**8 of 779** ring-12 configurations (177,152 boundary classes); the remaining
**771 have not been run**. The earlier four-case reports above are historical
records of the first batch, not updated measurements.

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D \
  --output /tmp/l4c-ring12-batch2 \
  --experimental-ring12 --ring-size 12 --offset 4 --limit 4 \
  --move-budget 100000000 --timeout 30
```

Append `--verify-only` to recheck these saved certificates, or `--resume` to
reverify completed cases and retry incomplete ones. For this pinned corpus the
manifest reports `matched=779 selected=4`, `selection_offset=4`, and scope
`ring_filter_window`. Each subprocess retains its own timeout; the full batch
can take longer than 30 seconds. These adjacent filename windows are samples,
not a random or representative performance estimate for all ring-12 cases.

See [second-batch evidence](results/ring12_batch2.json) for per-case source/proof
hashes, timings, budget and independent verification records. The Mac result
reported for D0026 was 13/13 CTest tests passed and 8.659 seconds for the
one-case audit (generation 6.853, verification 1.352); it does not validate
these four additional cases on that machine.
