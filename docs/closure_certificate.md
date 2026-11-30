# Ranked boundary closure certificates

The tool certifies a sufficient property of a disk configuration: every proper
ring coloring can be transformed, using valid Kempe swaps in any supplied
properly colored exterior, to a ring coloring that extends over the disk.
This is conditional on the host occurrence passing the existing disk and exact
interior-degree checks. It is not an implementation of the full paper or a
machine-checked formalization of the topology argument.

## Finite state space and color normalization

A boundary state records ring colors in their fixed cyclic vertex order.
States are identified only under global permutations of the four colors, using
first-occurrence canonical labels. Rotations/reflections of ring positions are
not identified. Any bijection on used colors extends to a permutation of all
four colors, so normalization preserves extension and Kempe reachability.
No global recoloring is necessary when instantiating a strategy: translate the
canonical pair back to actual color names at each step.

## Rank-zero witnesses

For each rank-zero state, the certificate supplies a proper coloring of every
abstract configuration vertex. The ring is exactly the canonical boundary state.
Verification checks every vertex color and every abstract edge. It does not
repeat the extension search.

## Derived witnesses and quantifiers

For a derived state, choose one of the three complementary splits
`(0,1)/(2,3)`, `(0,2)/(1,3)`, `(0,3)/(1,2)`. Enumerate every jointly noncrossing
pair of ring partitions, forcing two-colored ring edges into the same block.
For every joint state, the certificate supplies:

1. A choice of one pair from the split.
2. A mask selecting a union of that pair's blocks.
3. The canonical boundary state after that swap.
4. A reference to that state's strictly smaller proof rank.

The split is chosen once for the source state. The pair, block mask and target
may depend on the joint connectivity state. Every enumerated joint state needs
a witness; showing one favorable state is insufficient. The enumerated set is
a superset of realizable colored exteriors, so failing this sufficient test
is inconclusive.

## Why induction is sound

In an actual host occurrence, remove the configuration interior. Exterior
components of complementary color pairs are vertex-disjoint. Alternating
endpoints of two disjoint blocks cannot be connected by disjoint paths in a
disk, so their boundary projections belong to the enumerated joint set.
Ring edges also enforce the merges required by enumeration.

Select the witness for that actual joint state. Each selected block identifies
one entire actual exterior two-color component. Swapping the union preserves
all exterior edges and gives the recorded target boundary, up to a global
color permutation. By induction on rank, that target can reach an extending
boundary for every exterior with that boundary. Applying the inverse color
permutation preserves this conclusion for the actual colors. Rank decreases
strictly, so the reasoning cannot depend circularly on the source state.
Eventually a rank-zero witness fills the interior. Exact interior degrees
exclude edges from the interior to vertices outside the disk, so all host
edges are satisfied.

The implementation additionally instantiates this induction on concrete host
cases and replays every actual swap with the independent concrete verifier.
That executable check supplements the argument; it does not formally prove the
noncrossing or color-symmetry lemmas.

## Search and verification

Search uses synchronous rounds. All transitions added in one round reference
only the previous round's certified set. The verifier does not trust round
statistics: it reconstructs boundary classes and joint-state coverage, recomputes
every swapped target, checks every strict rank inequality, and validates every
rank-zero coloring. It never calls the extension search or closure search.

A partial certificate is valid for its covered rows only. Uncovered rows use
rank `-1` and make no claim. Verification reports both total and certified counts;
`verified` alone must not be interpreted as complete coverage. Only coverage of
all boundary classes establishes the stated property for the configuration.

## Serialization

The whitespace-delimited format starts with `L4C_CLOSURE_V1`, then
`ring_size configuration_vertices boundary_class_count`. Rows follow canonical
boundary enumeration order, with no explicit ring vectors:

- Rank `-1`: no other row data.
- Rank `0`: exactly `configuration_vertices` coloring integers.
- Positive rank: `rank split_b joint_state_count`, then one line per canonical
  joint state containing `pair_choice mask target_row`. The first pair is
  `(0,split_b)`; choice 1 selects its complement.

The verifier reconstructs the full state set for each row. The proof is bound to
the supplied configuration through all base-edge checks and reconstructed rules,
not through a file hash or a digital signature.

## Limits and scope

The generator supports ring sizes 3–11, at most 64 configuration vertices,
at most 64 rounds, one million interior-search nodes and fifty million candidate
block-mask checks by default. The library accepts custom budgets within the
round limit. Enumeration, embedding and input validation are outside those
counters. Instantiation rejects sequences longer than 1,024 component swaps,
matching the existing V2 serialized-record limit.

The closure certificate is a finite sufficient-condition certificate for an
individual configuration in the documented disk model. It is not a full-corpus
D-reducibility certificate, discharging proof, host reduction algorithm,
simultaneous extension implementation or complexity proof. The existing 8,200-file
structural/disk audit remains a separate check and must not be described as
8,200 reducibility certifications.


## Packed search implementation

The ring≤11 search uses two-bit canonical color keys and four-bit partition
labels (15 denotes a vertex outside the pair). Cached joint partitions are
keyed by the fixed ring class and color split; the 64 MiB default cap counts
retained packed payload, not total memory/RSS. Uncached oversized entries use a
temporary buffer; eviction and cache disabling affect performance only.
The round snapshot copies ranks rather than whole witnesses.

Verification keeps the vector representation, re-enumerates joint states and
recomputes each canonical swapped target. Neither packed keys nor cached search
entries are serialized or trusted by the verifier. The V1 proof format is unchanged.
The ring bound is still explicit: current encodings must be reviewed before
extending beyond their compile-time bound; larger rings are not enabled by this
change. The batch driver queries `l4c_closure --limits` and conservatively falls
back to ring≤10 for binaries without a valid capability reply.


## Exact counts without duplicate enumeration

The reader validates joint-state counts with interval DP on forced cyclic runs.
The checker expands all states from immutable, certificate-independent run
templates and verifies every obligation. Contraction/expansion is bijective;
canonical sorting preserves the prior V1 order. The new enumeration and count
are exhaustively compared with the former Cartesian/filter method across all
canonical proper rings through size 11 and every color pair. This optimization
changes neither accepted coverage nor the requirement for strict rank descent.
See [the recurrence and proof-check timing](closure_latency.md).


## Experimental library bound

The library can enumerate ring=12, but the normal closure CLI advertises and
accepts only ring≤11. `--experimental-ring12` is required for both generation and
verification of ring-12 cases. The V1 representation and rank argument are
unchanged. Per-size templates are generated lazily with thread-safe once guards;
the 12-run table has 1,428 entries and is not initialized by normal ring≤11 work.
This does not certify all ring-12 configurations; see the [four-case pilot](ring12_trial.md).
