# Faster checking of existing closure certificates

This milestone keeps ring≤11 and the same 292 supported configurations. It
changes computation and adds timings; it does not skip verification, trust cached
manifest flags, enlarge scope or alter the certificate format.

## Remove repeated work

The former reader enumerated all joint partitions merely to check a state's
witness count. The verifier then enumerated them again to check every obligation.
The reader now obtains the exact count with interval dynamic programming. The
verifier still checks full state coverage, every target/rank and every base edge.

Joint enumeration also avoids building a Cartesian product and discarding
crossing states. Adjacent boundary vertices belonging to the same color pair
must be connected by the ring edge; contract each maximal cyclic run of such
vertices. This includes a possible first/last wrap-around run. The remaining run
groups alternate, or there is just one run. For ring≤11 there are only the run
counts 1,2,4,6,8,10.

Generate immutable noncrossing run templates once per process, permitting a block
to contain only runs from the same pair. Expanding a template back onto boundary
positions is inverse to contraction. Renumber each pair's blocks canonically and
sort the expanded vectors. This preserves the exact old serialized state order,
not just the set of states. Templates depend only on the run pattern, never on
a proof's claims; the packed search cache remains separate.

## Independent exact count

For contracted run groups, let `F(i,j)` count noncrossing monochromatic-block
partitions of the half-open interval `[i,j)`. Let `H(i,k)` count a first-block
prefix ending at `k`, including all partitions in the gaps between its members.

- `F(i,i)=1` and `H(i,i)=1`.
- `H(i,k)=0` for different groups at `i,k`.
- Otherwise `H(i,k) = sum(H(i,l) * F(l+1,k), l=i..k-1)`.
- `F(i,j) = sum(H(i,k) * F(k+1,j), k=i..j-1)`.

The last member of the first block uniquely determines the tail partition;
its previous member uniquely determines the preceding gap. Thus the recurrence
counts each partition once, with cubic work in the small run count. It neither
constructs template vectors nor relaxes the count accepted by the reader.
The counts for 1,2,4,6,8,10 runs are 1,1,3,12,55,273.

A frozen Cartesian/filter implementation is retained in the tests. For every
canonical proper ring through size 11 and all six color pairs, tests require
exact equality and order, no duplicates, and matching DP counts. The checker
also rejects incorrect state counts before allocating witnesses. Existing malformed,
cyclic and incomplete certificate tests remain.

## Reuse existing proofs

After rebuilding, your existing proof directory can be checked without searching:

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --verify-only --timeout 30
```

The expected scope is still `complete=292 unsupported=7908`, with exit 2 for the
uncovered larger-ring files. Generation time must be zero in this mode. You do
not need to discard or regenerate the 292 saved proofs to benefit from the faster
reader/checker. Use `--resume` only if you want incomplete/missing cases retried.

## Timing fields

Per-case progress now prints total, generation and verification seconds. The
manifest records per-case values and `phase_totals`, plus invocation elapsed time:

| Field | Meaning |
|---|---|
| `generation_seconds` | Whole generation subprocess, including its self-check, output capture and process overhead |
| `verification_seconds` | Whole separate verification subprocess(s), including a rejected cached proof if retried |
| `closure_search_seconds` | C++ closure search inside generation |
| `self_check_seconds` | Generator's internal full proof check |
| `proof_read_seconds` | Parsing and exact state-count validation inside the separate verifier |
| `proof_check_seconds` | Full certificate check inside the separate verifier |

The last four are nested subphases, not extra time to add to the first two.
Process timings exclude Python hashing/checkpoints; per-case/invocation elapsed
values include that surrounding work. Generation is zero on cached/verify-only
cases. Unsupported cases invoke neither phase. Older executables may not report
internal subphases; absent measurements contribute zero to those aggregate keys,
not evidence that the work was free. Times are rounded and machine-specific.

## Local before/after protocol

The recorded comparison uses the retained c40f07e executable and the current
executable on D0017. Three trials alternate command order. Each generation must
complete, emit exactly the same proof bytes, and pass standalone verification.
The two measured phases are entire CLI processes, not isolated search kernels.
A concurrent corpus audit was active; this is illustrative, not a general speed
or asymptotic guarantee.

To reproduce a comparison, build c40f07e in a separate worktree and time both
executables on the same configuration and proof. Existing `l4c_closure_bench` is
a different comparison (vector/map search versus packed search under the current
enumerator); it must not be substituted for a before/after verifier measurement.

See [measured command timings](results/closure_latency_benchmark.json) and the
latest scope/identity report linked from the README. Neither this optimization
nor a faster check certifies the unsupported 7,908 configurations.
