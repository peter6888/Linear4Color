# Ring-11 closure certification

This milestone extends enumeration and closure certification from ring≤10 to
ring≤11. It retains the same sufficient-condition argument and V1 proof format;
it changes search representation, reuse and resource limits.

## Search changes

- Encode canonical boundary colors with two bits per vertex and use numeric hash
  lookup instead of allocating a vector and searching a vector-keyed tree for
  every candidate swap.
- Pack each partition with four bits per boundary position, using 15 for absence.
- Cache joint partitions across rounds with a 64 MiB retained-payload cap. Cache
  misses, eviction or a zero-byte cache do not change the proof obligations.
- Snapshot only previous ranks, retaining synchronous rounds and strictly lower
  dependency ranks.
- Raise the default candidate-mask budget from 5,000,000 to 50,000,000. The first
  ring-11 fixture actually needs more than the old budget; old-budget exhaustion
  correctly remains unknown, not a failed proof or successful certification.

The cache cap is not a limit on process RSS. The canonical-ring table, result
witnesses, cache container overhead, allocator capacity and temporary vector
states are separate allocations. Existing one-million interior-search-node and
64-round limits remain. No polynomial-time claim is made.

## Verification and compatibility

The verifier does not use packed lookup or the search cache. It reconstructs
vector partitions, checks all state coverage, recomputes vector swaps and color
normalization, and checks every strict rank inequality and base coloring.
`L4C_CLOSURE_V1` is unchanged. Masks are parsed against the configured ring size;
old certificates remain accepted. Larger rings outside the reported bound remain
unsupported. The code's static assertion prevents blindly increasing the bound
past the current packed encoding's safe range.

`l4c_closure --limits` reports the engine's actual supported ring/vertex range.
The batch driver uses that report instead of a duplicated ring≤10 constant and
records it in the manifest. An older binary or invalid/missing reply triggers a
conservative legacy fallback to ring≤10. Rebuild the C++ tool before expecting a
wider batch scope. Existing cached proofs are always semantically reverified.

## Reproduce a ring-11 case

`examples/D0017.conf` is the pinned MIT-licensed D0017 configuration, with only
whitespace normalized. Attribution: copyright 2026 Yuta Inoue;
`third_party/near-linear-4ct-LICENSE.txt`. It has 19 vertices and an 11-vertex ring.

```sh
./build/l4c_closure --limits
./build/l4c_closure examples/D0017.conf > /tmp/l4c-ring11.closure
./build/l4c_closure --verify examples/D0017.conf /tmp/l4c-ring11.closure
```

The engine reports `ring_min=3 ring_max=11 vertices_max=64 rounds_max=64`.
D0017 has 7,381 canonical boundary classes; its complete certificate uses 13
rounds, 36,620 base-search nodes and 7,267,445 candidate-mask checks. The search
summary also reports partition builds, cache hits and peak cached payload bytes.
Those counters are operational diagnostics, not proof evidence.

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --resume --timeout 30
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --verify-only --timeout 30
```

The directory scope is still all 8,200 pinned files. Ring sizes 12–18 remain
outside the implementation, not mathematical counterexamples. Full-scope exit 2
continues to indicate incomplete certification of the selected directory.

## Differential checks and benchmark

The regression suite exhausts all canonical proper boundaries through ring 8,
all color pairs, their partitions and masks, comparing packed keys with vector
swaps/normalization. A frozen vector/map search from commit 427a004 provides a
reference: small-case proofs match byte for byte with default, disabled and tiny
caches; a two-round ring-11 run matches the reference's partial certificate.
A complete ring-11 certificate is separately checked by the vector verifier and
has a malformed self-dependency rejected. Batch integration tests cover both
reported ring-11 limits and legacy fallback.

The optional benchmark compares the reference and packed search in alternating
order, three samples each, then verifies every resulting proof and requires all
serialized proofs to be byte-identical. Verification is outside the timed region.

```sh
./build/l4c_closure_bench examples/D0017.conf
```

This is a single-fixture, machine-specific search benchmark, not an asymptotic
bound or an end-to-end coloring benchmark. It includes the new search cache's
construction/destruction cost. The frozen reference uses current limits so the
same ring-11 problem can complete. Trial arrays are sorted, not execution order.

The checked-in [benchmark record](results/closure_ring11_benchmark.json) measured
reference/packed medians of 5.15626 / 0.860346 seconds on D0017 (about 6.0× for
this search). The corpus audit had finished before this measurement; these remain illustrative
machine-specific timings, not hardware-isolated performance guarantees. Every trial produced
a byte-identical complete proof and was checked by the vector verifier.
