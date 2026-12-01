# v0.7: D-reducibility implementation and coverage plan

## Pinned references

- Configuration corpus: near-linear-4ct/reducible-configurations at
  c2ce7a96e35256201526e2abb51a39d04a588b53; target is all 8,200 D files.
- The organization profile links the actual reducibility program at
  https://github.com/edge-coloring/reducibility_checker . Inspected revision:
  54726f6fc9611a4cd4a794a1d27dd51e3dcd778d.
- near-linear-4ct/computer-checks at
  6cb85666ce89cf8bd813132e4c5dd56053e367a5 handles cartwheels and discharging;
  it is not the D-reducibility oracle.

The inspected checker defaults to projective Kempe types. A planar comparison
must explicitly use its planar mode (`-l`), prepare the necessary tables, and
validate the conversion format rather than blindly feeding our .conf files.
Its converter reads an initial line before the n/r header; format compatibility
must be tested. Do not equate all triangular cycles with embedded faces without
checking the configuration hypotheses. We have read its implementation, not run
or validated its output in this increment. No upstream code is vendored here.

## Mathematical and implementation gap

Current closure certificates use four vertex colors and overapproximated joint
exterior partitions. Successful replay provides the documented local sufficient
condition, not implementation equivalence with the upstream D checker.

The inspected checker uses three boundary edge colors. Taking consecutive XORs
of four vertex colors gives nonzero edge values in {1,2,3}; their XOR around the
ring vanishes. Conversely integrate edge values from vertex color zero. Closure
of the walk follows from XOR zero; nonzero edges imply proper adjacent colors.
Translation by an XOR constant is removed by normalization. The three nonzero
labels may be permuted, corresponding to the linear automorphisms of the
four-element XOR space. This explains the boundary representation bridge; it
does not establish equivalence of the complete algorithms.

For a fixed edge color, the other two colors form ordered boundary endpoints
paired by planar noncrossing Kempe paths. The first primitive enumerates these
perfect matchings by Catalan interval recursion. This is different from a
partition of boundary vertices: endpoints are boundary EDGES. Empty endpoints
have one empty matching. Odd counts are rejected. Enumeration is currently
bounded to 18 endpoints, not a resource guarantee for the full algorithm.

## Acceptance stages

1. Boundary representation and matching oracle: Catalan counts, uniqueness,
   complete partner coverage, involution and noncrossing checks; round-trip
   boundary conversion across existing canonical vertex classes. Implemented
   in this increment only.
2. Independent consistency fixed-point engine: define feasible states and exact
   quantifier order; implement pair-union swaps, normalization, synchronous ranks
   and failure witnesses. Test against a separate slow oracle on small rings.
3. Soundness/comparison: justify the exterior-path abstraction, parity and color
   symmetry; compare initial extension sets and final fixed points with the
   pinned planar upstream checker. Resolve differences, not just counts.
4. Certificates and recovery: independently verify sufficient witnesses and
   connect any new rules to concrete host recovery before solver use. A yes/no
   upstream verdict alone must not bypass existing certificate requirements.
5. Target coverage: staged bounded audits beginning with D0000/D0017/D0026,
   then partition all pinned 8,200 files by ring size and explicit status.
   Preserve timeouts, unknowns, invalid inputs and unsupported configurations.
   Publish per-file hashes, tool revisions and reproducible reports.

Full coverage means every target entry has the required verified evidence, not
that a prefix or supported subset passes. Degree-three/four trivial cases are
outside the D directory and require separate treatment. C-reducibility,
unavoidability/discharging, obstructing cycles and the global O(n) algorithm are
not delivered by this stage.

## Current evidence

New planar_pairings test: exact Catalan counts C_0 through C_9, all matching
partner/involution/noncrossing properties and no duplicates (up to 18 endpoints).
Vertex-to-edge-to-vertex round trips cover all existing canonical ring classes
for sizes 3 through 10. Invalid parity and nonzero boundary XOR are rejected.
The new code is independently written; no full D fixed-point engine or additional
corpus certification is claimed. Existing coverage totals remain historical.

### Pair-union transition increment

Pair-union target enumeration is now implemented. The XOR of both endpoint
updates by the fixed value cancels, so valid boundary XOR closure is preserved.
Swapping the complement of a pair subset exchanges every non-fixed edge label;
this is a global edge-color permutation. Therefore fixing the first pair's bit
at zero does not remove canonical targets. The implementation checks matching
validity before applying masks and deduplicates canonical edge-color targets.
A slow reference exhausts all masks and all six global edge-color permutations;
4,891 cases for ring sizes 3..8 agree exactly. This is partial progress within
stage 2: the consistency fixed point, proof certificates and external comparison
are still pending. Stage 1 counts and full-corpus coverage claims are unchanged.

### Consistency pilot increment

The generic synchronous fixed-point engine is implemented for ring 3..8, with
explicit round/matching budgets and separate completed/fixed/limited statuses.
Caller-provided seeds are not checked configuration extension witnesses. Thus
this does not deliver a configuration-level D-reducibility verdict. The
quantifiers are exists fixed color, every matching, some feasible target.
Updates only use the previous completed round; interrupted rounds are discarded.
The finite monotone iteration terminates without limits because every productive
round adds a state, and a nonproductive round returns the fixed point.

For every seed subset at rings 3..5, an independent lattice-level test enumerates
all rule-closed supersets and intersects them. This intersection equals the
least closure since the rules are monotone. It agrees with the iterative engine.
Both share previously tested transition primitives; this is not an independently
implemented full D checker. Stage 2 now has a generic pilot; extension-witness
seeding, proof output/replay and pinned upstream comparisons remain pending.

### Verified extension seed integration

The configuration diagnostic now validates the abstract disk and builds seeds
with exact fixed-boundary search, sharing a total node budget. Each successful
witness is independently checked for boundary equality and all configuration
edges. Unknown search outcomes remain distinct from blocked states. D0000 has
16 witnessed seeds, 15 blocked states and complete finite closure of 31 states.
This does not yet carry an independently replayable pair-strategy certificate,
nor compare converted data/results with the pinned upstream planar checker.
It is diagnostic evidence, not an added official coverage entry. No results for
D0017/D0026 or the remaining target files are claimed by this increment.

### In-memory ranked strategy replay

The new certificate format in memory records each positive-rank fixed-color
choice and a lower-rank target for every planar matching. A separate verifier
reconstructs matching coverage and reachable target sets, checks ranks and
base-color witnesses, and does not invoke either search engine. D0000's 31 rows
pass; malformed coverage, cyclic/self dependencies and damaged witnesses fail.
Rank -1 rows are allowed only as empty unresolved claims. This is partial
progress on stage 4. File serialization, independent-process replay and pinned
upstream comparison remain pending. The verifier shares transition primitives
with generation, so no independently implemented full checker claim is made.

### Versioned proof files and separate-process replay

L4C_CONSISTENCY_V1 serialization and --certify/--verify CLI actions are now
implemented. Counts are bounded against regenerated state/matching coverage
before reading payloads. Semantic replay remains search-free. D0000's 31 rows
pass separate-process checking; partial records are explicitly partial with a
nonzero exit code, and corrupted self-links/truncated/extra/huge payloads fail.
This advances stage 4 but does not prove upstream equivalence or concrete host
recovery for the new pair rules. No new corpus coverage total is claimed.

### First pinned external state-set comparison

D0000 was compared with original functions in the pinned upstream checker using
Planar mode. All canonical states, initial extension membership and final
feasible membership agree (31 total, 16 initial, 31 final). See
[experiment and reproduction](upstream_consistency_comparison.md). This advances
stage 3 on one configuration only. Mixed-vs-synchronous iteration counts are
not compared. Larger rings, broader coverage and pair-rule concrete recovery
remain pending; no official coverage count is increased.

### Bounded coverage comparison through ring 10

The experimental consistency pipeline and separate-process replay now support
rings through 10. All 82 corpus configurations in this range matched the
upstream planar initial and final state sets and passed replay. This covers
161,452 states via the new comparison path. Connecting pair-strategy witnesses
to concrete host recovery remains a separate acceptance stage. See the
[comparison instructions and evidence](upstream_consistency_comparison.md#complete-ring-910-corpus-window).

### Ring 11–12 pilot

The first two configurations at each ring matched the pinned upstream planar
initial and final state sets and passed complete separate-process replay. The
two ring 12 cases initially reached the default matching budget and completed
with an explicit higher budget. Coverage after this pilot was 86 configurations
and 220,502 states. See the
[reproduction and evidence](upstream_consistency_comparison.md#ring-1112-pilot).

### Complete comparison through ring 12

Every one of the 1,071 ring 4–12 corpus configurations matched upstream and
passed separate-process replay, covering 18,961,638 states. The corpus contains
7,129 configurations above this completed ring window. See the
[follow-up evidence](upstream_consistency_comparison.md#complete-ring-1112-corpus-window).

### Ring 13 pilot

Direct edge-color enumeration extends the experimental consistency path to
ring 13. It preserves the ordered state lists and certificate format. The
first 16 ring 13 configurations matched the upstream planar initial and final
sets and passed separate-process replay across 1,062,880 states. The new
comparison path now covers 1,087 configurations. See the
[pilot reproduction and evidence](upstream_consistency_comparison.md#ring-13-pilot).

### Ring 14 extension-node limit

The first two ring 14 configurations reached the default million-node ceiling
with unresolved extension states and partial replays. Both matched upstream
and passed complete replay after increasing the node budget. The evidence
covers 398,582 states. See the
[budget experiment and reproduction](upstream_consistency_comparison.md#ring-14-extension-node-limit).

### Complete comparison through ring 13

The ring 13 follow-up verified the remaining 2,009 configurations, completing
all 2,025 in that ring. Together with smaller rings, 3,096 configurations and
153,482,388 states matched upstream and passed separate-process replay. See the
[full ring 13 evidence](upstream_consistency_comparison.md#complete-ring-13-corpus-window).

### Complete comparison through ring 14

All 2,799 ring 14 configurations matched the pinned upstream planar state sets
and passed independent-process certificate replay. The completed ring 4–14
window covers 5,895 configurations and 711,297,897 states. The remaining 2,305
configurations have rings above 14. See the
[full ring 14 evidence](upstream_consistency_comparison.md#complete-ring-14-corpus-window).
