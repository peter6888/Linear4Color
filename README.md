# Linear4Color — v0.8 development

A C++17 research scaffold for reproducing the 2026 linear-time planar four-coloring algorithm. **This release is a correct-by-construction baseline, not an implementation of the paper's O(n) or O(n log n) algorithm.** It uses ordinary Kempe traversals and exact DSATUR search on a residual core. It does not guarantee practical runtime on arbitrary large planar graphs.

The destination is a complete, reviewable proof and a dependable reusable library.
The [proof and library release contract](docs/release_contract.md) separates the
v0.3 merge gates from the remaining mathematical and production requirements.
CI checks Linux/macOS Release builds and a Linux sanitizer build; check results
must pass before merging this milestone.

## Build and run

Dependencies: C++17 compiler, CMake >= 3.16, Boost Graph headers (Boyer–Myrvold planarity test). On macOS: `brew install cmake boost`; on Debian/Ubuntu: `sudo apt install cmake g++ libboost-dev`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/linear4color < examples/k4.txt
./build/l4c_bench 10000
```

Input: `n m` followed by `m` undirected edges (`u v`, zero-based). Simple planar graphs only; duplicate edges, loops, out-of-range endpoints and nonplanar graphs are rejected. Output: one `vertex color` line per vertex, colors 0–3. Statistics go to stderr. The result is checked independently against every input edge before return.

## Visual walkthrough of v0.2

The diagrams below use the D0000 fixture already exercised by the tests. They
illustrate what the implemented checks do; the test and corpus results below
provide the executable evidence. They do not establish D-reducibility or a
linear-time bound.

![D0000 configuration and its reflected host, with ring and interior vertices distinguished](docs/images/configuration_match.svg)

**Configuration matching (v0.2.0).** The six filled boundary vertices and four
interior vertices map injectively into the host. Exact interior degrees and cyclic
neighbor orders must agree, allowing either global orientation. Reflection is
covered by `configuration_match` in CTest.

![An outside pendant edge passes the disk check while an inside pendant edge fails](docs/images/disk_wedges.svg)

**Disk-side certification (v0.2.1).** A structural match may leave an extra edge
inside the proposed disk. The two drawings differ only in the wedge containing
the red pendant edge at boundary vertex 0. The outside placement passes; the
inside placement fails the disk check for this mapping. The `disk_certificate`
test enumerates boundary insertion positions and requires both outcomes.
The full pinned corpus audit passed **8,200 / 8,200** on Linux and macOS;
that audit checks structure and disk geometry, not reducibility.

![Three disjoint D0000 disks selected by the packing command](docs/images/configuration_packing.svg)

**Conservative packing (v0.2.2) and reproducible example.** This is the actual
30-vertex, 63-edge graph in `examples/three_disks.txt`, not a conceptual input.
Run from the repository root after downloading the pinned corpus:

```sh
./build/l4c_match --pack /tmp/l4c-configs/D < examples/three_disks.txt
```

Output, confirmed on Linux and macOS (the summary is written to stderr):

```text
D0000.conf 0 1 2 3 4 5 6 7 8 9
D0000.conf 10 11 12 13 14 15 16 17 18 19
D0000.conf 20 21 22 23 24 25 26 27 28 29
patterns=8200 matched=3 skipped=0
```

The selected disks share no vertices and have no edges between them. CTest also
covers rejection of adjacent occurrences and checks maximality on its fixture.
The current Release suite passes **4 / 4** tests. The example is deliberately
small and disconnected; it does not demonstrate scaling or simultaneous reduction.

Figures are generated from the attributed D0000-derived example using
`python docs/render_demos.py` (Python standard library only). See
`third_party/near-linear-4ct-LICENSE.txt` for the fixture's MIT license.

## Baseline algorithm

1. Canonicalize and validate edges; obtain cyclic neighbor orders using Boost's Boyer–Myrvold planarity test.
2. Peel vertices of current degree <= 4. The queue-based peeling stage scans each edge at most a constant number of times.
3. Color the remaining minimum-degree-five core using complete iterative DSATUR backtracking. This can take exponential time; it is not the 2026 reduction algorithm.
4. Restore peeled vertices in reverse order. If a color is free, use it. Otherwise the four colored neighbors have distinct colors in their planar cyclic order. The two opposite-pair Kempe paths cannot both connect, since they would cross in the planar embedding. Swap the component for a disconnected pair to free a color.
5. Verify all colors and edges.

The core search is complete (finite exhaustive search, saturation-based ordering). By the four-color theorem a simple planar core is four-colorable. The degree-four extension argument preserves proper coloring, so the baseline finds a coloring for every valid finite planar input in principle, subject to resources.

The library also provides `kempe_batch`: swap the union of selected two-color components for a fixed color pair in one traversal; duplicate seeds are deduplicated. This is a reusable primitive, not the compact-data-structure implementation in the paper. It assumes a valid adjacency list and proper (possibly partial) coloring. `restore_vertex` assumes a valid rotation system, proper partial coloring and at most four colored neighbors.

## Complexity and measured benchmark

- Input sorting: O(m log m); planarity/rotation and peeling: O(n+m).
- Restoring vertices: O(n+m) excluding Kempe searches; up to two full traversals per restored vertex, so worst-case O(n(n+m)).
- DSATUR core: exponential worst-case; each search node can scan the core and update neighbors.
- A single fixed-pair batch Kempe operation: O(n+m) plus seed count.
- Working storage: O(n+m), including the iterative search stack, ignoring implementation-dependent library overhead.

`benchmark.csv` records medians of three runs of the complete baseline (including input sorting, embedding, coloring, validation) on randomly stacked triangulations generated with seed 42. These graphs peel completely and do not exercise the exponential core search. The 100,000-node benchmark attempt exceeded the session time limit; it is not reported as a measured datapoint. Neither timing nor the test suite establishes linear complexity. Timings are machine-specific.

## Reproduction roadmap

| Module | Status |
|---|---|
| Planarity, rotation, edge verifier, benchmark | Implemented |
| Simple degree <= 4 reduction and Kempe restoration | Implemented |
| Fixed-pair batched Kempe traversal | Implemented, ordinary BFS |
| Parse and structurally match the pinned 8,200-file D corpus | Implemented; full structural/disk audit passed |
| Disk-side certification | Implemented, subject to documented embedding assumptions |
| Conservative non-touching candidate batches | Implemented; stronger separation than the paper may require |
| Fixed-boundary extension and small-ring census | Implemented, budgeted exact search |
| Concrete exterior components, single/multi-step swaps and replay | Implemented, bounded search for a supplied disk-certified host |
| Complementary partitions and ranked closure certificates (v0.3) | Published complete certificates for 292 ring≤11 configurations; opt-in ring-12 pilot verified 8/779, remaining 771 untested; other larger rings unsupported |
| Single/multi-layer disk deletion and verified reverse recovery (v0.4) | Implemented; caller-directed mappings, compact IDs, replay traces and runnable plan CLI; interacting/nested coverage remains incomplete |
| Automatic discovery and ordered certified catalogs (v0.5) | Implemented; deterministic candidate scheduling, catalog CLI and explicit baseline fallback; no unavoidability guarantee |
| Search budgets and cooperative cancellation (v0.6) | Implemented in baseline, automatic reduction and recovery; CLI node budget/SIGINT statuses; no hard time/memory limit |
| Planar endpoint pairings and vertex/edge boundary conversion (v0.7) | Implemented primitives; Catalan counts through 18 endpoints and boundary round trips through ring 12 tested |
| Full D-reducibility consistency engine and pinned 8,200-file coverage | Experimental fixed point, checked extension seeds and standalone strategy replay through ring 12. All 82 ring 4–10 configurations and four ring 11–12 pilot configurations compared and replayed. See the [implementation and coverage gates](docs/reducibility_plan.md). |
| Independent local-rule soundness and global proof composition | Conditional stack argument documented; full mathematical obligations remain open |
| Unavoidability/discharging and special cases outside the D corpus | Not implemented |
| Obstructing-cycle recursion and simultaneous reductions | Not implemented |
| Randomized / deterministic batched extension from near-linear paper | Not implemented |
| Recursive r-divisions, compact encodings, tabulated Kempe changes | Not implemented |
| End-to-end O(n log n) or O(n) bound | Not achieved |

Versions v0.2–v0.6 are merged milestones: inspection, local certificates,
checked reduction/recovery, automatic catalog scheduling and cooperative resource
control. The current v0.7 work targets full D-reducibility mechanisms and evidence
for the pinned configuration set. The baseline residual solver remains DSATUR;
its fallback is not a substitute for missing proof-dependent reductions.
Discharging/unavoidability, remaining topology prerequisites and the global
complexity argument are still separate milestones. See the
[release contract](docs/release_contract.md) for proof and product requirements.

## References and upstream data

- Inoue, Kawarabayashi, Miyashita, Mohar, Thomassen, Thorup, *The Four Color Theorem with Linearly Many Reducible Configurations and Near-Linear Time Coloring*, https://arxiv.org/abs/2603.24880 (v3).
- Same authors, *Four-Coloring Planar Graphs in Linear Time*, https://arxiv.org/abs/2610.39753 (v1).
- Official verification repositories: https://github.com/near-linear-4ct . Configuration data: https://github.com/near-linear-4ct/reducible-configurations ; discharging rules: https://github.com/near-linear-4ct/discharging-rules .

The pinned upstream D corpus is downloaded separately and was audited in full (8,200 files). That audit checks structural matching and disk certificates, not the upstream reducibility proof. The D0000 test fixture and derived example graph are attributed below; the full corpus is not bundled. Review the individual upstream licenses before vendoring more data. The present implementation is independently written.


## v0.2.0 — configuration matching (experimental)

`l4c_match` reads the upstream `.conf` format and searches a planar rotation system for an injective occurrence preserving interior degrees and cyclic neighbor order, in both orientations. It checks ring edges and reports one candidate per pattern. It does **not** yet certify the disk side or the paper's short-cycle hypotheses, perform reductions, implement discharging, or replace DSATUR. Disconnected interiors or unused ring vertices are reported as unsupported; exit code 2 indicates skipped patterns. No linear-time claim is made. The full pinned 8,200-pattern corpus subsequently passed the v0.2.1/v0.2.2 audit.

Build and run:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
git clone https://github.com/near-linear-4ct/reducible-configurations.git /tmp/l4c-configs
git -C /tmp/l4c-configs checkout c2ce7a96e35256201526e2abb51a39d04a588b53
./build/l4c_match /tmp/l4c-configs/D < examples/k4.txt
```

Input is `n m` followed by `m` zero-based edge pairs. A matching output line contains a filename followed by host vertex IDs in configuration order (ring first). Upstream data format: https://github.com/near-linear-4ct/computer-checks/blob/main/FORMAT.md. The D0000 test fixture is from Yuta Inoue's MIT-licensed configuration corpus; see `third_party/near-linear-4ct-LICENSE.txt`.


## v0.2.1 — disk-side certification and corpus audit

The optional `--disk` switch requires a consistent ring-side wedge at every boundary vertex, exact interior rotations/degrees, connected interior, and the triangulated-disk Euler edge count `e = 3n-r-3`. The matcher continues searching if a candidate fails certification. The host rotation must be a valid simple spherical planar embedding; the certificate concerns its connected component only. This is **not** a D-reducibility proof or the paper's obstructing-cycle test. No graph reduction or coloring behavior changes.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/l4c_audit /tmp/l4c-configs/D
./build/l4c_match --disk /tmp/l4c-configs/D < examples/k4.txt
```

`l4c_audit` reconstructs each abstract configuration, runs Boost planarity/embedding, checks the serialized rotation and disk certificate, and checks structural self-matching. It prints per-file failures and aggregate counts, exits 2 for failures and 1 for invalid input. Because the embedding is computed anew, an audit failure is not necessarily an invalid upstream pattern. The full pinned 8,200-file corpus passed locally on macOS and in the Linux v0.2.2 validation; the v0.2 CTest suite had four passing tests. The paper's remaining topology conditions, D-reducibility/extension checking and algorithmic complexity are not certified by this tool.

## v0.2.2 — conservative configuration packing

`l4c_match --pack` repeatedly selects disk-certified occurrences. Every selected
occurrence includes its full ring and interior; no two selected occurrences share
vertices or have a host edge between them. Output uses the existing filename plus
configuration-order host IDs, with repeated filenames allowed.

```sh
./build/l4c_match --pack /tmp/l4c-configs/D < examples/three_disks.txt
```

The greedy order is sorted filenames, then the matcher's vertex/orientation/shift
order. Each pattern is exhausted before moving to the next. Because blocked
vertices only accumulate, the result is maximal among disk-certified occurrences
of successfully parsed input patterns in this embedding. It need not be maximum,
need not contain a linear fraction of the graph, and may be stricter than the
paper's non-touching condition. Empty output is valid. The operation repeatedly
rescans the host and has no linear-time guarantee. `matched` counts selected
occurrences in this mode; skipped patterns retain exit code 2.

This prepares candidate batches only: it performs no contraction, deletion,
D-reducibility check, obstructing-cycle test, or coloring extension. The baseline
coloring executable is unchanged.

The user independently reported the pinned v0.2.1 corpus audit passing all 8,200
patterns on macOS, with all three prior CTest suites passing. This is evidence for
structural/disk checks, not a proof of reducibility or the end-to-end algorithm.

v0.2.2 validation in Linux/GCC 14.2 Release: CTest 4/4 passed; pinned
corpus audit `patterns=8200 passed=8200 failed=0`; full-corpus `--pack` on
three disconnected D0000 copies selected three occurrences with zero skipped
patterns, with vertex separation and absence of cross edges independently checked.


## v0.2 merge scope and validation (completed milestone)

v0.2 is an experimental configuration-tooling milestone: parsing, structural
matching, disk checks, corpus audit and conservative candidate packing. These
features do not change the baseline coloring algorithm. Completion of the full
linear-time coloring algorithm is a later milestone, not a v0.2 merge requirement.
The repository's default branch is `main`.

Before merging, build in Release mode, run all four CTest suites, audit the pinned
corpus, and run these CLI examples from the repository root:

```sh
./build/l4c_audit /tmp/l4c-configs/D
./build/l4c_match --pack /tmp/l4c-configs/D < examples/k4.txt
./build/l4c_match --pack /tmp/l4c-configs/D < examples/three_disks.txt
```

Expected summaries are respectively `patterns=8200 passed=8200 failed=0`,
`patterns=8200 matched=0 skipped=0`, and
`patterns=8200 matched=3 skipped=0`. The last command also prints three mappings.
`examples/three_disks.txt` contains three disconnected copies of the MIT-licensed
D0000 fixture (copyright 2026 Yuta Inoue); see
`third_party/near-linear-4ct-LICENSE.txt`. It is a reproducible positive example,
not a scaling benchmark or a test of the paper's reduction algorithm.

Release validation has passed on Linux (GCC 14.2) and macOS (user-reported build
and CTest). Disk certification assumes valid simple spherical planar rotations;
the CLI obtains these through Boost. Greedy packing is maximal for the supplied,
successfully parsed patterns in that embedding, not maximum. Matching and packing
have no linear-time guarantee. Short-cycle hypotheses, D-reducibility, extension
and end-to-end complexity remain outside this release.


## v0.3 development — fixed-boundary extension

The first v0.3 module answers a finite question: for a fixed proper coloring of
all ring vertices, can the abstract configuration's interior be colored without
changing the ring? `l4c_extend` searches the interior with a minimum-remaining-
colors ordering and checks every successful witness against all abstract edges.
It does not modify a host graph or the baseline coloring executable.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# All boundary color classes, up to a global permutation of the four colors:
./build/l4c_extend --census /tmp/l4c-configs/D/D0000.conf

# Fixed ring colors, in configuration order, using zero-based colors:
printf '0 1 0 1 0 2\n' | ./build/l4c_extend /tmp/l4c-configs/D/D0000.conf
printf '0 1 0 1 0 1\n' | ./build/l4c_extend /tmp/l4c-configs/D/D0000.conf
```

Measured D0000 results:

| Input | Result | Meaning |
|---|---|---|
| Canonical boundary census | 31 classes: 16 extended, 15 blocked, 0 unknown | Removes global color renaming only, not boundary rotations/reflections |
| Ring `0 1 0 1 0 2` | `extended`, 5 search nodes | Full witness printed as `vertex color`; ring preserved |
| Ring `0 1 0 1 0 1` | `blocked`, 5 search nodes | Exhaustive search found no extension with this fixed ring |

Expected census line:

```text
orbits=31 extended=16 blocked=15 unknown=0 nodes=141
```

`blocked` applies only to that fixed boundary. It is **not** evidence that D0000
is not D-reducible. This census alone does not model exterior Kempe connectivity.
The concrete-exterior module below handles swaps in one supplied host; the
consistency condition and quantification over possible exteriors remain later
v0.3 milestones. No universal
extension, reduction or linear-time claim follows from this census.

Resource limits are explicit: at most 64 total vertices for fixed-boundary
search, ring size 3–10 for a census, and a default budget of 1,000,000 search nodes.
The census shares that budget across all boundary cases. Budget exhaustion is
reported as `unknown`, never as `blocked`; cases after exhaustion remain unknown.
The library accepts a custom node budget. CLI exit codes are 0 for a conclusive
fixed search or complete census, 2 for unknown/incomplete search, and 1 for invalid
input. A blocked fixed coloring is a conclusive result and exits 0.

Validation: Release CTest **5/5** passed on Linux. The new test compares against
an independent brute-force oracle for every proper labeled boundary of both a
four-wheel (all 256 raw ring assignments) and D0000 (all 4,096 raw ring assignments,
up to 256 interior assignments each). It also checks witness validity, fixed ring
preservation, the K4 case, invalid ring input and node-budget exhaustion.
macOS validation of this fixed-boundary module subsequently passed all five
tests and reproduced the census line above (user-reported).

Upstream format research: `computer-checks/FORMAT.md` and `README.md` at commit
`6cb85666ce89cf8bd813132e4c5dd56053e367a5` describe configuration rotations and
cartwheel/discharging checks. They do not supply a fixed-boundary extension
certificate in the `.conf` format. The module here is an independently written
finite-search diagnostic, not a port of an upstream reducibility verifier.


## v0.3 development — concrete exterior Kempe swaps and replay

`l4c_kempe` now connects the fixed-boundary solver to an actual partially colored
host graph. It requires a disk-certified occurrence, leaves precisely that
occurrence's interior uncolored, and computes two-color components in the
remaining exterior graph **including ring edges and all exterior vertices**.
It never traverses the deleted interior. Therefore two ring vertices joined
through an exterior vertex must swap together, even when they are disconnected
in the ring alone.

Search first tries direct extension. It then tries each single initial exterior
component meeting the ring, for all six unordered color pairs. A successful
record contains the pair, seed, exact component and final coloring of the entire
host. `--verify` recomputes the component, checks every exterior color is either
preserved or swapped as specified, and checks all final host edges. Replay does
not call the extension solver and does not trust the recorded component list.

### Reproducible example

`examples/kempe_case.txt` adds a colored exterior hub (vertex 10) to the D0000 disk.
The hub connects to every ring vertex. It and the D0000 example are derived from
the existing MIT-licensed fixture; see `third_party/near-linear-4ct-LICENSE.txt`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/l4c_kempe examples/D0000.conf examples/kempe_case.txt > /tmp/l4c-kempe-record.txt
./build/l4c_kempe --verify examples/D0000.conf examples/kempe_case.txt /tmp/l4c-kempe-record.txt
```

Measured Linux output: search prints `status=extended attempts=5 nodes=25` to
stderr; replay prints `verified` to stdout. The successful record specifies color
pair `(0,3)`, seed vertex `2`, and the one-vertex exterior component `{2}`.

| Stage | Ring colors (vertices 0–5) | Result |
|---|---|---|
| Initial exterior | `0 1 0 1 0 1` | Fixed-boundary extension is blocked |
| Swap component `{2}` for pair `(0,3)` | `0 1 3 1 0 1` | Fixed-boundary extension succeeds |
| Fill interior vertices 6–9 | `2 0 2 3` | All 27 host edges pass the final coloring check |

The exterior hub stays color `2`. In contrast, for pair `(0,2)` the component
seeded at ring vertex 0 is `{0,2,4,10}`. Swapping vertex 0 alone for that pair would
be invalid: connectivity through vertex 10 must be respected. The tests check
this component against an independent transitive-closure oracle for every pair
and every eligible seed in the example.

### Case and record formats

A case file contains `n m`, then `m` zero-based host edge pairs, then one host
vertex ID for every configuration vertex in configuration order, then `n` host
colors. Exactly the mapped interior vertices must have color `-1`; every other
vertex must be colored 0–3, properly. The CLI computes a planar embedding and
checks the mapped disk; if the chosen embedding does not certify this occurrence,
the case is rejected. It does not search alternative embeddings or mappings.

The plain-text record has four lines:

```text
L4C_KEMPE_V1
0 3 2
1 2
11 0 1 3 1 0 1 2 0 2 3 2
```

Line 2 is `color_a color_b seed`. Line 3 is the component size followed by its
sorted host IDs. Line 4 is the final color count followed by colors in host ID
order. A direct-extension record uses `-1 -1 -1` and an empty component. A record
is checked against the supplied case and configuration; it is not a standalone
proof of reducibility or a cryptographically signed certificate.

Search has a shared default budget of 1,000,000 interior-search nodes. CLI exit
codes: 0 for a successful search or valid replay; 1 for invalid input/record;
2 for an unknown result due to exhausted budget; 3 when direct extension and all
examined single-component swaps conclusively fail. `no_single_swap` says nothing
about longer swap sequences or a different exterior. The node budget does not
bound the cost of component traversal or input validation. The library accepts
a custom search-node budget and requires a valid simple spherical rotation system.

Validation: Linux Release CTest **6/6** passed. New tests cover the full exterior
component relation, successful replay, direct extension, exhausted budget,
incorrectly colored interiors, and tampered components, pairs and final colors.
The concrete CLI search/replay example passes. macOS validation of this single-step exterior module subsequently passed all six
tests and reproduced the 5-attempt/25-node search and successful replay (user-reported). The fixed-boundary module was already verified on
both Linux and macOS.

Remaining v0.3 research: abstract exterior-state enumeration with the correct
topological constraints and quantifiers, universally admissible boundary transformations,
and the consistency condition needed for D-reducibility. This concrete-exterior
search is a verified operation on one supplied graph, not a proof covering all
possible exteriors. It does not implement simultaneous reduction or an O(n) bound.


## v0.3 development — bounded multi-step Kempe search

`l4c_kempe --sequence` now performs breadth-first search of **full exterior
colorings**. Every step recomputes the component in the current state. Components
not meeting the ring are also considered: although such a swap does not change
ring colors immediately, it may change connectivity for a later step. Distinct
exterior states are never merged just because their ring colors agree.

![A shortest two-step Kempe extension on the synthetic seven-vertex fixture](docs/images/kempe_sequence.svg)

The new synthetic wheel fixture has one interior vertex and six ring vertices,
with three additional exterior chords. Direct extension and every single initial
component swap fail. Two steps succeed:

| State | Ring colors (vertices 0–5) | Operation / result |
|---|---|---|
| Initial | `3 1 2 3 0 2` | Four colors used; the center has no available color |
| Step 1 | `0 1 2 3 0 2` | Swap component `{0}` for pair `(0,3)`; still blocked |
| Step 2 | `0 3 2 3 0 2` | Swap component `{1}` for pair `(1,3)`; center gets color 1 |

Before step 1, vertices 0 and 1 are connected for pair `(1,3)`. After step 1,
vertex 1 is a singleton for that pair. Thus the record cannot be replayed in
reverse order. The illustration shows the ring and spokes only; the fixture
also contains exterior chords `(1,4)`, `(1,5)`, `(2,4)`. Regenerate the figure with
`python docs/render_sequence_demo.py` (standard library only).

```sh
./build/l4c_kempe --sequence examples/two_step.conf examples/two_step_case.txt > /tmp/l4c-sequence.txt
./build/l4c_kempe --verify examples/two_step.conf examples/two_step_case.txt /tmp/l4c-sequence.txt
```

Measured Linux summary:

```text
status=extended steps=2 states=111 attempts=27 nodes=28
verified
```

The old single-step command on this case returns `no_single_swap` (exit 3).
The new record format is `L4C_KEMPE_V2`, followed by a step count, then one line
per step containing `a b seed component_size component_vertices...`, and finally
`host_size final_colors...`. `--verify` accepts both V1 and V2. It recomputes and
checks every component using the evolving exterior coloring, then checks the
complete final host coloring without calling an extension solver.

Default limits: depth 3, 1,000 stored exterior states and 1,000,000 shared interior
search nodes. The library accepts custom `SequenceLimits`. Hosts are limited to
256 vertices, configuration extension still to 64 vertices, and depths/serialized
records to 1,024 steps. These are small-instance diagnostics; storage and runtime
can grow exponentially. State limits may stop search before queued states are
checked. Search-node counts do not include component traversal or input checking.

| Sequence status | Meaning | CLI exit |
|---|---|---|
| `extended` | A verified sequence and full final coloring were found | 0 |
| `depth_limit` | All states within the configured depth were checked without extension; deeper moves were cut | 3 |
| `exhausted` | The reachable Kempe orbit of this supplied exterior was exhausted without extension | 3 |
| `unknown` | State or interior-search budget prevented completion | 2 |

Neither `depth_limit` nor `exhausted` is a proof about other possible exterior
graphs. In particular, this does not implement universal D-reducibility checks.
There is no quotient by color renaming in this concrete sequence search and no
simultaneous reduction or linear-time bound. The next module separately enumerates
a conservative abstraction of boundary connectivity.

Validation: Linux Release CTest **7/7** passed. The sequence test independently
computes a shortest path with a separate transitive-closure-based BFS oracle and
confirms length 2. It checks depth-0/depth-1 failure, state/node-budget exhaustion,
V2 round-trip serialization, rejection of reversed/missing/tampered steps and bad
final colors, and compatibility with the prior V1 example. macOS validation of
the new sequence module subsequently passed all seven tests on macOS and reproduced
the two-step search and replay result (user-reported).


## v0.3 development — abstract complementary connectivity

`l4c_abstract` goes beyond a supplied exterior graph: it enumerates a conservative
set of possible two-color connectivity partitions on the ring. A block contains
all ring vertices belonging to one exterior component for that color pair.
Non-pair vertices have label `-1`. Block labels use canonical restricted-growth
order. Ring edges whose endpoints both belong to the pair force those endpoints
into the same block.

![Complementary exterior components cannot interleave on the ring](docs/images/abstract_partitions.svg)

Checking one color pair independently is too weak. For complementary pairs such
as `(0,2)` and `(1,3)`, their components are vertex-disjoint in the same exterior
disk. Their boundary partitions therefore must be jointly noncrossing: disjoint
blocks cannot have alternating endpoints around the ring. The tool checks all
jointly noncrossing pairs of partitions. This is an **overapproximation** of
realizable colored exteriors, not a claim that every enumerated state is realizable.
Regenerate the illustration with `python docs/render_abstract_demo.py`.

### The sufficient condition and its quantifiers

For one fixed proper ring coloring and one split of the four colors into two
pairs, the tool requires:

> For every enumerated joint connectivity state, there exists a choice of one
> of the two pairs and a union of its blocks whose swap gives a ring coloring
> with a proper extension to the abstract disk.

Each successful state has its own explicit swap mask and full extension witness.
The chosen pair and mask may differ between states. One successful state is
insufficient: the certificate must cover the entire enumerated set, in canonical
order. The independent verifier re-enumerates that set and checks every witness
without invoking the extension search.

Why this is sufficient for the fixed ring coloring: an actual disk-certified
host occurrence has no interior neighbors outside its disk and boundary. After
deleting the interior, the two complementary pairs induce one of the enumerated
joint partitions. Ring edges force merges; disjoint paths with alternating
boundary endpoints cannot coexist in a disk, so crossing states are excluded.
Swapping every actual exterior component associated with the selected blocks
preserves the exterior coloring. The recorded extension agrees with the resulting
ring and checks all abstract disk edges. Together they form a proper host coloring.
This argument assumes the mapped occurrence passes the existing disk/degree checks.
It is a sufficient test, not the full D-reducibility consistency algorithm.

### Reproducible results

```sh
./build/l4c_abstract examples/D0000.conf
printf '0 1 0 1 2 3 0 2\n' | ./build/l4c_abstract --certify examples/D0000.conf > /tmp/l4c-abstract.txt
./build/l4c_abstract --verify examples/D0000.conf /tmp/l4c-abstract.txt
```

The certify input is six ring colors followed by the chosen pair `(0,2)`; its
complement is `(1,3)`. Measured Linux results:

```text
orbits=31 fixed=16 complementary=4 unresolved=11 unknown=0 nodes=1934
status=certified partitions=12 nodes=102
verified partitions=12
```

| D0000 boundary classes | Count | What was checked |
|---|---:|---|
| Fixed ring extends directly | 16 | Explicit proper interior coloring |
| Complementary certificate passes | 4 | Every joint state for a chosen split has a swap/extension witness |
| Unresolved by this sufficient test | 11 | No passing split among `(0,1)/(2,3)`, `(0,2)/(1,3)`, `(0,3)/(1,2)` |
| Unknown due to budget | 0 | Search completed within the configured node budget |

For example, ring `0 1 0 1 2 3` cannot extend directly. Neither `(0,2)` alone
nor `(1,3)` alone passes the one-pair universal test, but their joint planarity
constraint yields a 12-state certificate. The 11 unresolved classes are **not**
counterexamples to reducibility: abstract states may be unrealizable, and longer
or consistency-based transformations are not checked by this sufficient test.
This one-step test alone does not complete the D0000 check. The ranked closure
module below covers the remaining classes by referencing lower-rank states.

### Certificate format, limits and validation

`L4C_COMPLEMENT_V1` is followed by a line containing `ring_size ring_colors...`,
a line containing `a b joint_state_count`, and one witness line per joint state.
Each witness line contains `r` labels for the first partition, `r` for its
complement, a pair-choice bit (0 first / 1 complement), a block mask, then
`vertex_count full_configuration_colors...`. The file is checked against the
supplied configuration. Missing/duplicate states, wrong masks and invalid
boundary/interior colors are rejected.

Limits: ring size 3–10, at most 64 configuration vertices, and 1,000,000 shared
extension-search nodes per CLI invocation. The census shares this budget across
all boundary classes and three splits. Enumeration/embedding/validation work is
not included in that node count. The library accepts a custom node budget.
CLI exit codes: 0 for completed census, successful certification or valid replay;
1 for invalid input/record; 2 for unknown due to budget; 3 for an unresolved
`--certify` request. A completed census may include unresolved classes.

Linux Release CTest **8/8** passed. Tests compare all pair partitions for all 31
canonical proper six-vertex boundaries against a separately filtered exhaustive
set-partition oracle; compare joint states against an independent crossing
predicate; check noncrossing counts 14 and 42 for four/five separated terminals;
check actual exterior projections from both prior fixtures are included; reject
missing/duplicate/tampered certificate witnesses; and instantiate one abstract
witness as actual Kempe operations for replay by the concrete sequence verifier.
The earlier sequence and complementary modules are verified on Linux and macOS
(user-reported 8/8 tests, census and 12-state certificate replay). No full-corpus reducibility audit or
end-to-end complexity claim is made.


## v0.3 development — ranked closure and strategy instantiation

A state that cannot reach a direct extension in one abstract move can still
reach an already certified state. `l4c_closure` iterates this sufficient condition
in synchronous rounds and emits a certificate whose dependencies always point
to strictly lower ranks. Global color renaming is normalized; ring positions
are not rotated or reflected.

![D0000 closure covers all 31 boundary classes in five rounds](docs/images/kempe_closure.svg)

For D0000, the base has 16 directly extending classes. Five rounds add
**4, 3, 4, 3, 1**, covering **31/31** with zero uncovered classes. This supersedes
the 11 unresolved classes of the earlier one-step sufficient test; that older
CLI retains its original meaning and output.

```sh
./build/l4c_closure examples/D0000.conf > /tmp/l4c-closure.txt
./build/l4c_closure --verify examples/D0000.conf /tmp/l4c-closure.txt

# Turn the abstract strategy into actual exterior component swaps:
./build/l4c_closure --instantiate examples/D0000.conf examples/kempe_case.txt /tmp/l4c-closure.txt > /tmp/l4c-closure-sequence.txt
./build/l4c_kempe --verify examples/D0000.conf examples/kempe_case.txt /tmp/l4c-closure-sequence.txt
```

Measured Linux output:

```text
status=complete orbits=31 base=16 certified=31 unresolved=0 rounds=5 nodes=141 moves=897
verified orbits=31 certified=31
status=extended steps=1
verified
```

The five proof rounds are worst-case strategy ranks, not a claim that every
concrete exterior needs five swaps. The supplied hub case follows a one-swap
branch. Instantiation recomputes the actual joint connectivity at each stage,
translates canonical color names to actual colors, swaps complete actual
components, and finally fills the interior with a rank-zero witness. The output
is an ordinary V2 record, checked by the existing concrete replay verifier.

`examples/D0000.closure` bundles the complete generated certificate; verify it
with `./build/l4c_closure --verify examples/D0000.conf examples/D0000.closure`.
The diagram reads its counts from this file; regenerate it with
`python docs/render_closure_demo.py`. The proof applies to the supplied abstract
configuration; the fixture's MIT attribution remains in
`third_party/near-linear-4ct-LICENSE.txt`.

### Validation and scope

Linux Release CTest **9/9** passed. The new test independently enumerates all
ordinary six-terminal partitions and filters them globally, constructs the
transition rules with separate color normalization/manual swaps, and uses an
independent exhaustive interior-coloring oracle for base states. Its synchronous
fixed-point computation reproduces every class's rank and the six rank counts
`16,4,3,4,3,1`. Tests reject circular links, missing state coverage, invalid masks
and bad base witnesses, verify partial/budget-limited certificates, and instantiate
all 31 classes with both original and permuted host IDs/color names.

Additional pinned-corpus smoke checks completed with verified certificates:

| Configuration | Boundary classes | Base | Final covered | Rounds |
|---|---:|---:|---:|---:|
| D0000 | 31 | 16 | 31 | 5 |
| D0001 | 91 | 39 | 91 | 6 |
| D0002 | 274 | 111 | 274 | 8 |
| D0003 | 274 | 100 | 274 | 7 |

These are four individual checks, not a full 8,200-configuration reducibility
audit. The older full-corpus structural/disk audit is a separate result.
macOS validation of the closure stage subsequently passed all nine tests and
reproduced the complete D0000 certificate (user-reported).

Default limits are 64 rounds, 1,000,000 interior-search nodes and 5,000,000
candidate-mask checks, with ring sizes 3–10 and at most 64 configuration vertices.
The counters exclude enumeration/embedding/validation. Search always emits a
verifiable certificate, including partial results; exit 0 means complete,
2 budget-unknown, 3 fixed-point/round-limited partial, and 1 invalid input.
`--verify` exits 0 for a valid partial certificate as well, so inspect its
`certified` count. No claims are made for rank `-1` rows. Library instantiation
caps output at 1,024 swaps to match V2 parsing.

See [the certificate argument and format](docs/closure_certificate.md) for the
quantifiers, normalization, strict-rank induction and assumptions. This is a
finite sufficient-condition certificate in the documented disk model. It is not
a formal proof assistant verification, the complete upstream D-reducibility
implementation, discharging, simultaneous graph reduction or an O(n) coloring
algorithm. Those remain subsequent milestones.


## v0.3 development — resumable corpus certification (ring≤10 baseline)

The figures in this section record the ring≤10 baseline. Current limits are
reported by `l4c_closure --limits`; see the ring-11 milestone below for the latest
scope and expected full-directory results.

The batch driver classifies the full pinned corpus, generates certificates for
supported inputs, and invokes standalone verification before counting a case as
complete. It supports checkpoints, semantic resume and a verification-only mode.

![Measured closure coverage: 82 certified and 8118 outside the current limits](docs/images/closure_batch.svg)

| Scope | Result |
|---|---|
| All discovered configuration files | 8,200 classified |
| Current supported subset (ring≤10, vertices≤64) | **82 / 82 complete certificates**, all reverified |
| Boundary classes covered in those certificates | 161,452 |
| Maximum closure rank in supported cases | 13 |
| Larger-ring configurations | **8,118 unsupported**, not certified |

Start with a short prefix, then resume across the full corpus:

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --limit 4
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --resume --timeout 30
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --verify-only --timeout 30
```

The prefix run reports `complete=4`. Full-scope runs report
`complete=82 unsupported=8118` and intentionally exit **2** because all 8,200
selected cases have not been certified. Unsupported is distinct from a failed
proof or a reducibility counterexample. Prefix selection is always explicit in
the manifest; it never silently becomes a full-corpus claim.

Cached proofs are reverified with the current executable. Tampered/partial proofs
are not counted complete, even if a manifest says otherwise. Per-file input,
tool/script and proof hashes record provenance; atomic checkpoints and an output
lock support safe resume. `--verify-only` performs no search. Default wall limit
is 30 seconds per search or verification subprocess, in addition to C++ budgets.
The driver requires Python 3 on macOS/Linux (standard library only).

Linux CTest **10/10** passed, including eight batch integration tests. The measured
full classification and standalone re-verification both completed with the counts
above. The ring≤10 batch stage subsequently passed 10/10 tests and reproduced
`complete=82 unsupported=8118` on macOS (user-reported). At that baseline milestone, nine C++ tests remained available without Python.
The current suite adds the packed-closure C++ test.

See [batch workflow, status meanings and ring histogram](docs/closure_batch.md),
[measured summary](docs/results/closure_audit_summary.json) and
[82 supported-case records](docs/results/closure_supported.csv).
Regenerate the figure with `python docs/render_batch_demo.py`.
The next scalability work concerns ring sizes 11–18; no full-corpus reducibility,
discharging, simultaneous reduction or linear-time claim is established here.


## v0.3 development — packed search and ring-11 coverage

The current engine supports ring≤11. It reports its actual range with
`l4c_closure --limits`; the batch driver queries it automatically and falls back
to ring≤10 only for older binaries without that capability query.

![Ring-11 coverage: 292 complete certificates and 7908 still outside the current limits](docs/images/closure_ring11.svg)

All **292 supported configurations** now have complete certificates, including
all **210 ring-11 configurations**. They cover **1,711,462 boundary classes**,
with maximum closure rank **15**. A separate full-directory verify-only run
accepted all 292. The other **7,908** files (ring sizes 12–18) remain unsupported.
The original 82 proof files are byte-identical after the search optimization.

Search now uses two-bit canonical color keys, a bounded packed partition cache,
and rank-only snapshots. The default candidate-mask budget is **50,000,000**,
up from 5,000,000; D0017 needs 7,267,445 checks and correctly returned unknown
under the old budget. The partition cache defaults to **64 MiB of retained
payload**, not total process memory. The one-million interior-search-node and
64-round limits remain. Verification retains vector-based states and swaps;
it does not trust the packed search representation or cache. V1 proof files
and concrete V2 replay records retain their formats.

```sh
./build/l4c_closure --limits
./build/l4c_closure examples/D0017.conf > /tmp/l4c-ring11.closure
./build/l4c_closure --verify examples/D0017.conf /tmp/l4c-ring11.closure

# Reuse your existing directory; old complete proofs are reverified:
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --resume --timeout 30
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --verify-only --timeout 30
```

D0017 reports `certified=7381 unresolved=0 rounds=13 nodes=36620 moves=7267445`
(with additional cache counters); standalone verification prints
`verified orbits=7381 certified=7381`. The directory summary is now
`complete=292 unsupported=7908`, still intentionally exiting **2** for incomplete
full-corpus coverage. Rebuild before running the wider audit; an old executable
is deliberately kept within its conservative legacy limits by the driver.

Linux Release CTest **11/11** passed. Differential tests compare packed versus
vector swaps for all canonical boundaries through ring 8, old-search byte
identity under disabled/tiny/default caches, a reference two-round ring-11 proof,
and complete ring-11 verification plus concrete strategy instantiation. The
optional `l4c_closure_bench` requires byte-identical verified proofs across three
alternating-order trials per implementation. It is a single-fixture search
benchmark, not an asymptotic result. This ring-11 stage subsequently passed
11/11 tests and reproduced the 292-case audit on macOS (user-reported).

See [implementation, limits and benchmark](docs/closure_ring11.md),
[measured coverage](docs/results/closure_ring11_summary.json),
[292 per-case records](docs/results/closure_ring11_supported.csv), and the
[benchmark data](docs/results/closure_ring11_benchmark.json).
Regenerate the coverage diagram with `python docs/render_ring11_demo.py`.
The next scalability range is ring 12–18; no full-corpus reducibility,
discharging, simultaneous reduction or O(n) coloring claim is made.


## v0.3 development — faster certificate checks and phase timings

This step keeps the same ring≤11 scope. All **292 supported certificates** were
regenerated and reverified, and every proof file remained **byte-identical** to
the previous milestone. The other 7,908 configurations are still unsupported.
No proof obligation or cache-integrity check is skipped to improve runtime.

![D0017 before and after CLI timings with unchanged proof bytes](docs/images/closure_latency.svg)

The reader now checks state counts with independent interval dynamic programming,
instead of enumerating every joint state and discarding it before verification.
Joint states are constructed from contracted cyclic runs and immutable templates,
expanded and sorted into the exact old V1 order. The full checker still checks
every boundary class, joint state, target/rank and base coloring.

Measured Linux CLI medians for D0017, three alternating-order trials:

| Entire CLI command | c40f07e | Current | Observed ratio |
|---|---:|---:|---:|
| Generation, including internal self-check and output | 1.294 s | 0.805 s | 1.6× |
| Standalone verification, including parsing and full checking | 0.716 s | 0.226 s | 3.2× |

A concurrent corpus run was active. These are single-fixture, machine-specific
measurements, not general performance or asymptotic guarantees. The current full
verification-only audit took about **58 seconds** on this machine, with
**zero generation time**; no comparable whole-corpus before-run time is claimed.

Reuse your existing proof directory after rebuilding:

```sh
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --verify-only --timeout 30
```

Expected scope remains `complete=292 unsupported=7908` (exit 2). Progress now
includes per-case total/generation/verification seconds; the final summary and
manifest include elapsed time and phase totals. C++ diagnostics distinguish
search, internal self-check, proof reading and full proof checking. Nested phase
times must not be added twice. Resume still performs full semantic verification;
`--verify-only` never searches for a new proof.

Linux CTest **12/12** passed. A frozen Cartesian/filter oracle is compared with
the new enumeration and order for every canonical proper ring through size 11
and all six color pairs. Independent DP counts agree in every case. Existing
malformed/cyclic/incomplete proof tests remain, and batch tests check timing
accounting, including zero generation time on cached/verification-only cases.
This latency stage subsequently passed 12/12 tests and the existing-proof audit
on macOS in about 48.6 seconds, with generation time zero (user-reported).

See [the count recurrence, timing semantics and reuse workflow](docs/closure_latency.md),
[before/after samples](docs/results/closure_latency_benchmark.json),
[scope and identity report](docs/results/closure_latency_summary.json), and
[per-case phase times](docs/results/closure_latency_cases.csv).
Regenerate the diagram with `python docs/render_latency_demo.py`.


## v0.3 development — opt-in ring-12 pilot

Default closure/audit behavior stays **ring≤11**. Ring=12 is available only with
`--experimental-ring12`; explicit move budgets and header filtering let you try
one case without launching all 779 matching configurations.

![Ring-12 budget experiment: unknown partial coverage versus complete D0026 certificate](docs/images/ring12_trial.svg)

The first four selected ring-12 files (D0026–D0029) generated complete certificates
and passed a later verify-only run: **4/4 selected**, covering **88,576 boundary
classes**. The other **775 ring-12 files were not run**. The measured four-case
trial took about 52 seconds on Linux; checking those four again took about 6.4
seconds. This is a sample result, not full ring-12 or full-corpus certification.

Try only the first matching case after rebuilding:

```sh
./build/l4c_closure --limits
./build/l4c_closure --experimental-ring12 --limits
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-ring12-trial --experimental-ring12 --ring-size 12 --limit 1 --move-budget 100000000 --timeout 30
```

The filtered run reports `discovered=8200 matched=779 selected=1` and should
select D0026. The measured result is `complete=1` (exit 0). Machine-specific wall
limits may produce a timeout instead; that is not a mathematical counterexample.
Use `--verify-only` with the same experiment/filter/limit to reuse an existing
trial proof rather than searching again.

D0026 needs **57,440,935** candidates. The unchanged default 50-million budget
stops `unknown` with 15,986 of 22,144 classes covered by a valid partial proof.
Allowing 100 million completes all 22,144 in 16 rounds; it does not use the whole
allowance. Verification also needs the experiment flag, but no search budget is
consumed by proof checking. Defaults and the ordinary 292-case scope are not
expanded automatically.

```sh
./build/l4c_closure --experimental-ring12 --move-budget 100000000 examples/D0026.conf > /tmp/l4c-ring12.closure
./build/l4c_closure --experimental-ring12 --verify examples/D0026.conf /tmp/l4c-ring12.closure
```

Linux CTest **13/13** passed. Tests cover all 4,096 binary pair-membership profiles
on a 12-cycle against the Cartesian oracle, exact ordering/counts, early budget
stops with valid partial proofs, capability/CLI guards and filter scope. Template
tables are initialized lazily, so default cases do not build the 12-run table.
The old ring≤11 regressions remain, and four default prefix proofs retained their
old hashes. macOS validation of this new pilot is pending.

See [trial workflow, limitations and test argument](docs/ring12_trial.md),
[sample scope/identity report](docs/results/ring12_summary.json), and
[four selected case records](docs/results/ring12_sample.csv).
Regenerate the figure with `python docs/render_ring12_demo.py`.

The ring-12 pilot now has two bounded four-case batches: **8/779** configurations
passed standalone certificate verification; **771 remain untested**. The audit
driver supports `--offset` after ring filtering for disjoint windows. See the
[batch command and evidence](docs/ring12_trial.md#second-bounded-batch).

## v0.4: single-disk deletion and recovery

`disk_reduction.hpp` adds a low-level bridge from a validated `KempeCase` to a
smaller graph with compact vertex IDs (`reduce_colored_disk`). Color that graph
with the baseline `color` API, then call `recover_colored_disk` with its coloring
and a closure certificate. Recovery recomputes the mapping, checks the reduced
coloring and replays the certificate to obtain and verify a full host coloring.

The input still requires a valid spherical planar rotation and an already colored
exterior, as documented for `KempeCase`. This first bridge is therefore not an
automatic recursive solver: finding occurrences before coloring, validating
untrusted rotations, stacking reductions, and global proof composition remain
open work. The reduced graph is colored by the existing exponential baseline.
A partial certificate can only recover a boundary it actually certifies.

`disk_recovery` tests deletion and inverse IDs, baseline coloring of the smaller
graph, full-host recovery and edge checks, wrong-length color rejection and
rejection of an uncertified boundary. No O(n) or production-readiness claim is
introduced.

The next v0.4 increment removes precoloring from the new entry points:
`reduce_disk(configuration, host_rotation, mapping)` needs no colors, and
`recover_disk(configuration, host_rotation, mapping, reduced_colors, certificate)`
lifts the smaller graph's coloring and checks certificate recovery. Caller-supplied
rotations must still describe a simple spherical planar embedding; adjacency
indices, symmetry, loops and duplicates are checked before disk traversal.
The older colored-case APIs remain available. This permits deleting first and
coloring afterward, but automatic occurrence selection and recursive stacks are
not yet implemented. Tests compare both paths and reject malformed adjacency and
noninjective mappings.

### Multiple reduction layers

`reduction_stack.hpp` provides `ReductionStack`: construct with a valid spherical
host rotation, then `push(configuration, mapping, certificate)` using IDs in the
**current** graph. The returned `DiskReduction` translates surviving IDs for the
next layer. The stack owns snapshots and preserves cyclic order on deletion.
Each push requires a complete verified closure certificate; partial certificates
are rejected before mutation. `current_rotation()` exposes the smallest graph
for coloring, and `recover(colors)` restores all layers in reverse order using
checked single-disk recovery. Recovery is repeatable and does not consume the
stack. The empty stack validates and returns its input coloring.

The `reduction_stack` test deletes all three D0000 interiors in
`examples/three_disks.txt` (30 to 18 vertices), tests two deletion orders and
cross-layer renumbering, colors the smallest graph, and verifies the recovered
original graph. It also checks invalid smallest-graph colors, rejected partial
proofs without stack mutation, and empty-stack behavior. This disjoint example
is not evidence for interacting/nested occurrences or automatic unavoidability.
Snapshots and copied certificates can use substantial memory; no O(n) storage,
runtime, cancellation or production guarantee is made for this experimental API.

### Run the reduction stack

```sh
./build/l4c_reduce examples/D0000.conf examples/D0000.closure examples/three_disks.plan < examples/three_disks.txt
```

The plan starts with a layer count, followed by one configuration-to-host map per
layer, using **original graph IDs**. The CLI translates those IDs at each layer,
rejects deleted IDs, and checks each occurrence and complete certificate before
pushing. This prototype uses one configuration/certificate for every layer.
The graph format is the baseline `n m` and zero-based edge pairs. Output colors
use original IDs; progress goes to stderr:

```text
layer=1 vertices=26
layer=2 vertices=22
layer=3 vertices=18
verified=true layers=3 original=30 smallest=18
```

![Three disk deletions and verified reverse recovery](docs/images/reduction_stack.svg)

No output coloring is emitted if a plan or recovery fails. The CLI computes the
initial embedding, uses caller-directed occurrences, then colors the smallest
graph with the baseline. It is not automatic configuration discovery. The
`reduction_cli` integration test independently checks original edges and rejects
truncated plans, negative counts, trailing data and repeated/deleted occurrences.

### Connected two-disk regression

```sh
./build/l4c_reduce examples/D0000.conf examples/D0000.closure examples/connected_disks.plan < examples/connected_disks.txt
```

This 20-vertex graph consists of two D0000 disks joined by the boundary edge
`0 10`. It reduces to 16, then 12 vertices and reports
`verified=true layers=2 original=20 smallest=12`. Unlike the disconnected demo,
the surviving bridge constrains both disks' colors. The stack test checks both
deletion orders and all 24 global color permutations of each smallest-graph
coloring, then verifies every original edge. The CLI integration test checks the
same connected fixture. A stale mapping expressed in original IDs is rejected by
the current-ID stack API without modifying its saved state; the CLI translates
original IDs automatically.

This is a bridge-connected regression, not a nested/overlapping configuration
example. Global color permutations do not exhaust all smallest-graph colorings,
and the test does not assert that a Kempe swap crosses the bridge. More complex
exterior connectivity remains a separate coverage obligation.

### Recovery traces with nontrivial Kempe steps

`ReductionStack::recover_with_trace(colors)` returns final original-ID colors
and one `KempeSequence` per layer in **recovery order** (last pushed first).
Each sequence's vertex IDs belong to that layer's saved host, not necessarily the
original graph. These in-memory records expose the checked replay path; no new
serialized proof format is introduced. Retaining traces costs extra memory.

`stack_kempe` builds two copies of `kempe_case.txt` joined at their exterior hub
vertices, deletes both interiors (22 to 14 vertices), and supplies a deliberately
blocked proper smallest-graph coloring. Both recovery layers must execute
nonempty Kempe sequences (measured 2 and 1 steps). The test reconstructs each
lifted input, verifies each sequence, rejects a corrupted component and checks
the final original graph. This supplies explicit nontrivial recovery coverage;
it does not establish that a swap crosses the bridge or touches the other disk's
restored interior. Such interacting and nested cases remain open test coverage.

See [conditional stack correctness](docs/reduction_soundness.md) for the reverse
induction argument, its local soundness assumptions and remaining proof gaps.
Plain `recover` discards completed layer records; only `recover_with_trace`
retains all traces. Host snapshots and certificates are still stored per layer.

## v0.5: automatic certified occurrence discovery

`automatic_reduction.hpp` adds
`color_with_reduction(n, edges, configuration, certificate, max_layers=64)`.
It validates and embeds the graph, requires a complete verified certificate,
then repeatedly finds the first disk-certified occurrence of that configuration
and pushes it onto the reduction stack. No caller map or plan is needed.
After no match or the layer cap, it colors the remaining graph with the existing
baseline, recovers all layers, and verifies the original graph's colors/edges.

The result includes `colors`, `layers`, `smallest`, `baseline_stats` and `stop`
(`no_match` or `layer_limit`). At the cap, `layer_limit` is reported without
performing an additional search to prove exhaustion. A zero cap uses the baseline
on the original graph. Invalid/partial certificates fail even if no occurrence
exists; they are never silently ignored. Exceptions propagate without a result.

The first implementation accepts one configuration/certificate, not a corpus.
No-match means only this search found no disk-certified occurrence of this
configuration; it does not prove absence of all reducible configurations.
Matching repeats and certificate verification can be expensive. `max_layers`
is not a wall-time, memory or core-search budget. The explicit baseline fallback
can take exponential time; no unavoidability, O(n) or production claim is made.

The `automatic_reduction` test discovers three layers on `three_disks.txt` and
two on `connected_disks.txt`, checks original edges and remaining sizes, exercises
zero/one-layer caps and K4 no-match fallback, and rejects a partial certificate.

### Run automatic reduction without a plan

```sh
./build/l4c_auto examples/D0000.conf examples/D0000.closure < examples/three_disks.txt
./build/l4c_auto examples/D0000.conf examples/D0000.closure --max-layers 1 < examples/connected_disks.txt
```

The first reports `verified=true layers=3 original=30 smallest=18 stop=no_match`;
the second reports `verified=true layers=1 original=20 smallest=16 stop=layer_limit`.
Both also report `fallback=baseline`, `baseline_core` and
`baseline_search_nodes` on stderr. Colors on stdout use original vertex IDs.
`fallback=baseline` explicitly identifies the algorithm used on the residual
(even if that graph peels completely). It does not indicate failure.

`--max-layers` defaults to 64 and accepts a nonnegative integer. A cap of zero
runs baseline coloring on the original graph after certificate validation.
Malformed/partial proofs and invalid graphs/arguments fail without color output.
The CLI's layer cap is not a timeout or a memory bound; baseline search is still
potentially exponential. `automatic_cli` tests independently verify every input
edge for both fixtures, K4 fallback, zero/one-layer caps, malformed graphs,
invalid cap arguments and partial-certificate rejection.

### Ordered certified configuration catalogs

`color_with_reductions(n, edges, candidates, max_layers=64)` accepts an ordered
vector of `CertifiedConfiguration { configuration, certificate }` entries.
Every certificate is validated before matching, even with a zero layer cap.
At each round the scheduler scans from candidate zero, selects its first
 disk-certified occurrence, reduces once and restarts scanning. The result's
`selected_candidates` records a zero-based candidate index per layer in deletion
order. Duplicate candidates are permitted; earlier entries have priority.
The singular `color_with_reduction` API delegates to this path and remains
compatible. The current `l4c_auto` CLI still accepts one candidate only.

An empty catalog explicitly uses baseline coloring; `no_match` means no accepted
occurrence was found among the supplied candidates, not among an unavoidability
set. `layer_limit` still takes precedence at the cap. A catalog is neither an
unavoidability proof nor an implicit certification of configurations not supplied.
Copies, repeated matching and certificate checks retain the earlier resource
limitations. The `certified_catalog` regression uses two distinct configurations
(D0000 and a degree-three triangular disk), checks both are selected on a mixed
graph, determinism, ordering/caps, duplicates, empty fallback and invalid unused
candidate rejection. The small triangular certificate is generated in the test.

### Load a catalog from the command line

```sh
./build/l4c_auto --catalog examples/demo.catalog < examples/mixed_disks.txt
```

The demo mixes D0000 with a triangular disk. Expected summary includes
`layers=2 original=14 smallest=9 stop=no_match fallback=baseline` and
`candidates=2 selected=0,1,`. Indices refer to manifest entry order, not filenames.
The trailing comma terminates the simple selection list. Single-candidate CLI
usage remains supported and now reports candidate selection too.

A manifest starts with `L4C_CATALOG_V1 N`, then N pairs of configuration/proof
paths. Double-quoted paths support spaces. Relative paths resolve against the
manifest's parent directory, regardless of the working directory. Absolute paths
are allowed. This is a local file loader, not a sandbox for untrusted manifests.
Order and duplicate entries are preserved. N must be in 0..10000; zero requests
explicit baseline fallback. Missing files, truncated/trailing input and invalid
or partial proofs reject the whole catalog without output colors. Loading never
searches for or silently generates certificates. Header limits do not cap total
proof memory or execution time.

The demo's triangular certificate is a single checked base witness; D0000 keeps
its existing attributed fixture/proof. The `catalog_cli` integration test verifies
original edges, deterministic two-candidate selection, different working
directories, paths containing spaces, empty catalogs, bad headers, missing files,
truncated/trailing data and partial-proof rejection. Catalogs do not establish
coverage of the full upstream set or an unavoidability theorem.

## v0.6: cooperative baseline resource control

`color_controlled(n, edges, SolveLimits)` returns `ControlledResult` containing
`status` and `result` (colors/stats). Status is `success`, `node_limit`, or
`cancelled`. Non-success always clears colors; statistics reflect completed work.
Invalid graph input and exceptions thrown by the cancellation callback propagate.
The original `color` API retains unlimited behavior through the same engine.

`SolveLimits::search_nodes` caps DSATUR color assignments, including backtracking
assignments, not total operations. Zero prevents core assignments but permits a
graph which peels completely. Cancellation is checked first, before the next
assignment budget check. The default budget is the maximum uint64 value.
`SolveLimits::cancelled` is an optional callback returning true to stop; callbacks
can read a caller-owned atomic flag. The solver invokes them synchronously and
does not create threads. Captured objects must outlive the call and callers must
provide synchronization if another thread changes cancellation state.

Checkpoints occur before/after embedding, during peeling, each core search
iteration and between restored vertices. An already requested cancellation takes
precedence over graph validation. Embedding, individual neighbor scans, Kempe
traversals and final verification are not interruptible internally. This is
cooperative cancellation, not a hard wall-clock deadline or memory limit. The
automatic reduction API and CLIs are not yet connected to these controls.

`resource_control` checks zero/one/exact assignment budgets on the icosahedron,
success on a peelable graph with zero core budget, immediate/mid-run cancellation,
empty interrupted colors, callback exception propagation, invalid-input rejection
and compatibility with unlimited coloring.

### Controls across automatic reduction

`color_with_reductions_controlled(n, edges, candidates, limits, max_layers=64)`
returns `ControlledAutomaticColoring { status, result }`. The result retains
completed reduction metadata and baseline statistics. On node exhaustion or
cancellation it returns no colors; baseline interruption skips recovery entirely.
Existing unlimited APIs remain wrappers over this same path.

Cancellation is polled before/after embedding, between candidate validations,
before candidate matching, after successful pushes, through the controlled
baseline, between recovery layers and around final verification. Already-requested
cancellation precedes input validation; callback exceptions propagate. An
individual match, certificate verification or single-disk recovery is not
internally interruptible. The node budget applies only to residual baseline
DSATUR assignments, not matching, certificate verification or Kempe recovery.
This remains cooperative control, not a total runtime/memory bound. CLI controls
are not yet wired in.

`ReductionStack::recover_with_control(colors, callback)` returns a `StackRecovery`
whose `cancelled` flag is true on interruption, with empty colors and traces.
It does not consume or mutate the stack; normal return has `cancelled=false`.
The automatic-control test sweeps cancellation across all checkpoints of its
successful fixture path and checks no interrupted colors, residual-node budget
propagation, peelable zero-budget success and compatibility. Existing catalog
regressions remain.

### CLI node budgets and cancellation

```sh
./build/l4c_auto --catalog examples/demo.catalog --node-budget 100000 --max-layers 64 < graph.txt
```

Options follow the configuration/proof or catalog arguments, in either order.
`--node-budget N` caps residual baseline DSATUR assignments; default is uint64
maximum. Negative/overflowing values and duplicate/unknown options are rejected.
Exit codes: 0 successful verified coloring; 1 input/exception failure; 2 node
budget exhausted; 130 cooperative SIGINT cancellation. Codes 2/130 emit no
coloring on stdout and report `status=node_limit|cancelled verified=false` with
completed-layer and baseline-search counts on stderr. Zero budget can succeed
when the residual graph peels completely. This is not a budget for matching,
certificate checks, Kempe traversal, allocations or total runtime.

Ctrl+C sets a signal-safe flag. The controlled solver observes it at cooperative
checkpoints; expensive individual operations may delay exit. Catalog/input
reading is not itself cancellable, so pending cancellation is checked only after
successful parsing enters the solver; parse failures still return code 1.
Once a completed coloring begins writing, this handler does not retract output
or cancel publication. No hard deadline or guaranteed signal-response latency is
claimed. The library does not install process signal handlers.

`controlled_cli` checks icosahedron budget exhaustion at exactly zero/one nodes,
valid success with sufficient budget, peelable zero-budget success and malformed
limit options. A local SIGINT smoke run while awaiting graph input returned 130
with empty stdout; it is not a timing-dependent CTest requirement.

## v0.7: toward complete D-reducibility checking

The [reducibility implementation plan](docs/reducibility_plan.md) pins the actual
upstream checker, distinguishes it from cartwheel/discharging code, defines the
8,200-file target and lists required evidence gates. The first increment adds
planar noncrossing endpoint matchings and the XOR bridge between four vertex
colors and three edge colors. Catalan counts through 18 endpoints and complete
ring-class round trips through ring 12 are tested. This is a representation
foundation, not a completed D-reducibility engine or expanded certified coverage.

The next v0.7 primitive, `pairing_targets(edge_colors, fixed, matching)`, enumerates
all canonical boundary targets obtained by swapping unions of matched endpoint
pairs. Inputs must have zero boundary XOR and a noncrossing perfect matching of
exactly the endpoints whose colors differ from `fixed`. Invalid partner indices,
asymmetry, self-pairs and crossings are rejected before traversal. Targets are
sorted and deduplicated under global permutations of the three edge colors.

The implementation fixes the first pair unswapped: complementing every pair is
a global exchange of the two non-fixed colors and gives the same normalized
state. Empty endpoints yield the identity target. `pairing_targets` CTest checks
90,359 cases across all existing canonical boundary classes for ring sizes 3..10
and all three fixed colors, comparing against a separate full-subset/all-six-
permutations oracle. This checks target enumeration, not the fixed-point theorem,
upstream equivalence or additional corpus reducibility.

### Consistency fixed-point pilot

`consistency.hpp` provides canonical `edge_boundary_states(ring)` and
`consistency_closure(ring, seeds, limits)` for ring sizes 3..12. A state is promoted
when there exists a fixed color such that every planar endpoint matching has at
least one target already feasible in the **previous** round. Updates are
synchronous. Ranks are zero for caller seeds, positive for promoted states and
-1 for unresolved states. Seed order is the lexicographic edge-state order.

Statuses distinguish `complete`, `fixed_point`, `round_limit` and `budget_limit`.
The budget counts matching evaluations, not total work/time/memory. An interrupted
round is discarded; returned ranks include only completed rounds. An all-seeded
input is complete even with zero budgets. Seeds are caller assumptions: this
utility does not verify configuration extensions, emit a reducibility certificate
or establish upstream equivalence. `complete` means only closure of these seeds
under this finite rule. It is not yet connected to automatic solver catalogs.

The new `consistency_fixed_point` test checks every seed subset for rings 3..5
against a separate finite-lattice oracle: enumerate all rule-closed supersets and
intersect them. The oracle shares transition primitives (separately compared to
a full-subset/color-permutation oracle), but does not use iterative closure.
Zero-round/zero-pairing limits, all-seeded completion and bad seed sizes are tested.

### Configuration-seeded consistency diagnostic

```sh
./build/l4c_consistency examples/D0000.conf
```

The experimental ring≤12 diagnostic validates the configuration's abstract disk,
searches every edge-boundary class for an interior extension and checks every
successful witness against the boundary and configuration edges before seeding
closure. The extension node budget is shared across all states (default one
million); unknown is never converted to blocked. D0000 yields 31 states,
`base=16 blocked=15 unknown=0` and `closure=complete`. The summary is explicitly
marked `experimental=true`; this is not a serialized proof or an upstream
D-reducibility equivalence claim. The solver catalogs do not consume this result.

The library `check_configuration_consistency` returns individual extension
results, counts, total nodes and the finite closure ranks. A fixed point with
unknown initial states is inconclusive. Even complete closure still needs
independent strategy replay and mathematical/upstream comparisons before a
formal configuration-level certification claim. Exit 0 means diagnostic closure
complete, 1 input/error, 2 incomplete closure with unknown seeds, 3 other
incomplete closure (fixed/round/budget limits); no exit code proves non-reducibility.
Append `--pairing-budget N` to diagnostic or `--certify` commands to override
the default of one million matching evaluations. Verification is search-free.

`configuration_consistency` tests D0000's 16 checked witnesses and 15 blocked
states, malformed witness rejection, zero/one-node shared budgets, unknown
preservation and a zero-round closure limit. This is the first configuration
integration of the new engine; existing published coverage counts are unchanged.

### Ranked pair-strategy certificates (in memory)

`consistency_certificate.hpp` introduces `make_consistency_certificate` and
`verify_consistency_certificate`. Rows follow the canonical edge-boundary order.
Rank 0 carries a checked interior coloring; a positive rank carries a fixed color
and one reachable target per enumerated planar matching. Each target must have a
strictly lower nonnegative rank. Rank -1 makes no claim and must carry no data.
The verifier reconstructs full matching coverage and reachable targets, checks
all base witnesses, and never calls extension or fixed-point search.

The D0000 regression replays all 31 rows and rejects self-links, missing matching
coverage, invalid fixed colors, corrupted seed colors, rank/data mismatch and
wrong state count. An all-unresolved partial certificate is valid but proves no
coverage. This is in-memory proof replay, not yet a serialized standalone checker
or upstream equivalence. Generator and verifier share transition enumeration;
previous slow-oracle tests reduce but do not eliminate that common trust base.
No mathematical full D-reducibility or additional corpus coverage claim is added.

### Serialize and independently run certificate replay

```sh
./build/l4c_consistency --certify examples/D0000.conf > /tmp/D0000.consistency
./build/l4c_consistency --verify examples/D0000.conf /tmp/D0000.consistency
```

Expected verification: `experimental=true verified=true coverage=complete states=31 covered=31`.
Generation writes only the versioned proof to stdout and diagnostic counts to
stderr. Verification runs in a separate process and does not call either search
engine. Valid partial coverage returns code 2 and explicitly reports
`coverage=partial`; complete coverage returns 0; malformed or invalid proof returns
1 without a verification-success line. These are finite-model replay results,
not yet an upstream-equivalence or full D-reducibility theorem claim.

`L4C_CONSISTENCY_V1` records ring size, configuration vertex count and exact state
count, followed by rows in canonical edge-state order. Rank -1 has no payload;
rank 0 has one color per configuration vertex; positive rank has fixed color,
exact matching count and one target index per matching. Parsing bounds counts
before allocation, rejects missing/extra tokens and checks indices/ranges. Semantic
replay then checks every witness, transition and decreasing-rank dependency.
The header is not a cryptographic configuration binding: verification against the
supplied configuration and all its edges determines validity. Proof files and
the old `L4C_CLOSURE_V1` format are not interchangeable.

`consistency_cli` generates and verifies in distinct processes, tests partial
coverage without promoting it to complete, and rejects truncation, trailing data,
wrong/huge counts and a syntactically valid self-link. Replay remains dependent
on shared transition primitives; standalone process does not imply an
independently implemented mathematical checker. These certificates are not yet
consumed by the automatic coloring catalog.

### Pinned upstream comparison

The [D0000 planar comparison](docs/upstream_consistency_comparison.md) now runs
original pinned upstream functions in a separate executable. All 31 canonical
states, the 16 initial feasible states and the final 31-state set match exactly.
The checked-in report includes every state and reproducibility hashes. This is
one corroborating experiment, not full upstream equivalence or corpus coverage.
Comparison tools are opt-in external harnesses, outside production builds and
default CTest; instructions pin dependencies and generate only small planar tables.

## v0.8: bounded external comparison batches

`scripts/batch_compare_consistency.py` selects sorted configurations with at most
64 vertices. `--min-ring` and `--max-ring` select a window within ring 4..12 and
default to 4..8. `--offset` and `--limit` (default 4) apply within that window.
It checkpoints `batch.json`, retains individual state-set reports, and separates
equal, different, timeout, unknown, resource-limit, probe-error and invalid-output
statuses. Each batch requires a fresh output manifest. The timeout applies to
each probe invocation. Use `--pairing-budget N` to override the matching limit
in the local probe.

All **82** ring 4–10 configurations in the pinned corpus matched the upstream
planar initial and final state sets and passed separate certificate replay,
covering **161,452 states**. This includes all 15 ring 9 and 60 ring 10
configurations. The ring 11–12 pilot added four configurations and 59,050 states,
bringing the total to **86 of 8,200 configurations** and **220,502 states**.
See the [ring 4–8 batch](docs/results/ring8_comparison_batch.json),
[ring 9–10 pilot](docs/results/ring9_10_comparison_pilot.json) and
[ring 9–10 follow-up](docs/results/ring9_10_comparison_remainder.json), and the
[ring 11–12 pilot](docs/results/ring11_12_comparison_pilot.json).

After building the external probes as documented in the
[comparison instructions](docs/upstream_consistency_comparison.md):

```sh
python3 scripts/batch_compare_consistency.py /tmp/l4c-configs/D \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --output /tmp/l4c-ring8-comparison --limit 7
```

`comparison_batch` uses simulated probes to check selection denominators,
timeout/mismatch/error preservation and overwrite rejection without network
dependencies. Actual external comparison remains opt-in. Batch equality alone
is not a certificate replay: the published measurement additionally records
separate proof verification and proof hashes.
