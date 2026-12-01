# Pinned planar upstream comparison: D0000

This experiment compares initial and final boundary-state sets, not just counts.
It does not prove full implementation equivalence, rule soundness or 8,200-file
coverage. Only D0000 was run. Existing certificate coverage totals are unchanged.

## Evidence

The exact 31 canonical three-edge-color strings agree between both programs.
All 16 initial feasible states agree individually. Every final feasible state
agrees (31/31); missing-state and differing-row sets are empty. See
[per-state evidence and hashes](results/D0000_upstream_comparison.json).
The upstream result is obtained through its original CheckColorability and
CheckDReducibility functions, explicitly with Planar mode. Our probe does not
reimplement the upstream fixed-point loop. The upstream uses some in-pass
updates; local ranks use synchronous updates, so round counts are not compared.

The local input adapter traverses actual faces of a computed embedding and
rejects nontriangular bounded faces and unexpected face counts. D0000 has 12
bounded triangular faces and ring size 6. Boundary edges are labeled first in
cyclic order; interior dual edges follow. This avoids a converter assumption
that every triangular cycle is a face. The upstream converter's extra header-line
handling is bypassed by creating the documented .dconf incidence format directly.

## Reproduce

Use a C++20 compiler for upstream code; the library/local probe remains C++17.
The probes are separate executables. No upstream sources are vendored, modified
or linked into the production library. Fetch dependencies and pin them:

```sh
git clone https://github.com/edge-coloring/reducibility_checker.git /tmp/l4c-reducibility
git -C /tmp/l4c-reducibility checkout 54726f6fc9611a4cd4a794a1d27dd51e3dcd778d
git clone https://github.com/gabime/spdlog.git /tmp/l4c-spdlog
git -C /tmp/l4c-spdlog checkout 6fa36017cfd5731d617e1a934f0e5ea9c4445b13

c++ -std=c++20 -O2 -DFMT_HEADER_ONLY \
  -I/tmp/l4c-reducibility -I/tmp/l4c-spdlog/include \
  tools/upstream_consistency_probe.cpp /tmp/l4c-reducibility/coloring.cpp \
  -o /tmp/l4c_upstream_probe
c++ -std=c++17 -O2 -Iinclude tools/local_consistency_probe.cpp \
  build/libl4c.a -o /tmp/l4c_local_probe
python3 scripts/compare_consistency.py examples/D0000.conf \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --output /tmp/D0000-upstream-comparison.json
```

Build the normal library first. On macOS, use `g++-15` for the upstream probe if
Apple Clang rejects the pinned logger's formatting of a `vector<bool>` proxy.
The ring 9–10 pilot used GCC 15.2 for upstream and Apple Clang for the local
probe. Expected output:
`states=31 base=16 final=31 equal=True`. Probes currently restrict rings to 4..14;
this is an experiment harness, not a hardened general dual converter.
The runner uses a fresh temporary directory for upstream tables, subprocess
30-second timeouts and explicit failure on unequal maps. Reproduction reports
contain binary/input/dual hashes and per-state data; the checked-in measurement
also records pinned revisions, compiler and probe/runner source hashes.
Upstream table order may vary; output is compared by canonical strings, not IDs.

The probes generate only the planar tables needed for the selected small ring;
they do not run the repository-wide preload script or launch a corpus audit.
The external check is deliberately not part of default CTest or network-dependent
CI. A successful comparison is corroborating evidence; concrete recovery for
new pair strategies and mathematical proof obligations remain outstanding.

## v0.8 complete eligible small-ring batch

The pinned corpus contains exactly seven configurations meeting the present
probe limits: D0000, D0001, D0002, D0003, D0004, D0007 and D0040. All seven
initial/final state maps agree individually with the pinned planar reference.
Their 1,492 local boundary states also have generated strategy files which
passed separate-process replay. The [batch report](results/ring8_comparison_batch.json)
records scope, input/probe/driver hashes, per-file counts and proof hashes;
per-state comparison files are alongside it. These are actual runs, not mocked
test results. This batch covered the ring 4–8 window.

The runner defaults to four files, so reproducing this measured scope requires
`--limit 7`. A new output directory is required. There is no semantic resume yet.
The report is a cross-check, not a proof of arbitrary input correctness or of
recovery in actual host graphs. Upstream and local model limitations still apply.

## Ring 9–10 pilot

| Ring | Eligible configurations | States per configuration | Maximum matchings for one state and fixed color | Matchings in one exhaustive pass |
| --- | ---: | ---: | ---: | ---: |
| 9 | 15 | 820 | 14 | 15,828 |
| 10 | 60 | 2,461 | 42 | 69,640 |

The pass totals sum the Catalan matching counts over all canonical states and
three fixed colors. The closure can stop a state or matching search early and
may run multiple passes. It retains the existing 64-round and million-matching
limits and shares a million extension nodes across the state census.

Run the first two filenames at each ring after rebuilding both probes:

```sh
for ring in 9 10; do
  python3 scripts/batch_compare_consistency.py /tmp/l4c-configs/D \
    --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
    --min-ring "$ring" --max-ring "$ring" --limit 2 \
    --output "/tmp/l4c-ring${ring}-pilot"
done

for name in D0005 D0006 D0010 D0011; do
  conf="/tmp/l4c-configs/D/${name}.conf"
  proof="/tmp/${name}.consistency"
  ./build/l4c_consistency --certify "$conf" > "$proof" &&
    ./build/l4c_consistency --verify "$conf" "$proof"
done
```

The [pilot report](results/ring9_10_comparison_pilot.json) records the four
exact state-map matches and complete replays, for 6,562 states. It records each
certificate hash and the SHA-256 of the state map serialized as lexicographically
sorted `state base final` lines with single spaces and LF line endings. The
batch runner writes the full maps to the specified output directories. The new
probe build also reproduced the seven previously published ring 4–8 maps.

## Complete ring 9–10 corpus window

The follow-up ran the remaining 13 ring 9 and 58 ring 10 configurations.
All 71 matched the upstream initial and final sets and passed separate-process
certificate replay, covering 153,398 additional states. The largest observed
searches used 17,584 extension nodes, 109,046 matching evaluations and 11 closure
rounds across these configurations. Each probe, certificate generator and replay
process had a 30-second timeout.

| Ring window | Configurations with both checks | Boundary states |
| --- | ---: | ---: |
| 4–8 | 7 | 1,492 |
| 9 | 15 | 12,300 |
| 10 | 60 | 147,660 |
| Total | 82 | 161,452 |

Reproduce the follow-up using the same probes and the pinned corpus. The
comparison manifest supplies the exact filenames for the two proof commands.

```sh
for ring in 9 10; do
  if [ "$ring" = 9 ]; then limit=13; else limit=58; fi
  output="/tmp/l4c-ring${ring}-remainder"
  python3 scripts/batch_compare_consistency.py /tmp/l4c-configs/D \
    --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
    --min-ring "$ring" --max-ring "$ring" --offset 2 --limit "$limit" \
    --output "$output" || exit 1
  python3 -c 'import json, sys; print(*json.load(open(sys.argv[1]))["selected_files"], sep="\n")' \
    "$output/batch.json" > "$output/selected.txt" || exit 1
  while IFS= read -r file; do
    conf="/tmp/l4c-configs/D/$file"
    proof="$output/${file%.conf}.consistency"
    ./build/l4c_consistency --certify "$conf" > "$proof" &&
      ./build/l4c_consistency --verify "$conf" "$proof" || exit 1
  done < "$output/selected.txt"
done
```

The [follow-up manifest](results/ring9_10_comparison_remainder.json) records the
per-file state counts, state-map and proof hashes, resource use and replay
summaries. Outside this completed window, 8,118 corpus configurations have rings
above 10.

## Ring 11–12 pilot

| Ring | Corpus configurations | States per configuration | Maximum matchings for one state and fixed color | Matchings in one exhaustive pass |
| --- | ---: | ---: | ---: | ---: |
| 11 | 210 | 7,381 | 42 | 305,767 |
| 12 | 779 | 22,144 | 132 | 1,366,399 |

The sample is the first two filenames in each ring. The default budget of
one million evaluations was sufficient for ring 11. At ring 12 it produced
verified partial certificates for 9,091 states on D0026 and 9,079 on D0027,
with the comparison runner reporting `resource_limit` for both.

Run the ring 11 comparison with the defaults and repeat the ring 12 comparison
with an explicit budget of five million evaluations and a 120-second timeout
per probe. The extension-node and round budgets stay at their defaults.

| Configuration | State-map comparison | Complete replay | Matching evaluations |
| --- | --- | ---: | ---: |
| D0017 | Equal | 7,381 states | 392,960 |
| D0018 | Equal | 7,381 states | 375,759 |
| D0026 | Equal | 22,144 states | 2,248,663 |
| D0027 | Equal | 22,144 states | 2,255,491 |

```sh
python3 scripts/batch_compare_consistency.py /tmp/l4c-configs/D \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --min-ring 11 --max-ring 11 --limit 2 --output /tmp/l4c-ring11-pilot
python3 scripts/batch_compare_consistency.py /tmp/l4c-configs/D \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --min-ring 12 --max-ring 12 --limit 2 --output /tmp/l4c-ring12-pilot \
  --pairing-budget 5000000 --timeout 120

for name in D0017 D0018 D0026 D0027; do
  case "$name" in D001*) budget=1000000 ;; *) budget=5000000 ;; esac
  conf="/tmp/l4c-configs/D/$name.conf"
  proof="/tmp/$name.consistency"
  ./build/l4c_consistency --certify "$conf" --pairing-budget "$budget" > "$proof" &&
    ./build/l4c_consistency --verify "$conf" "$proof" || exit 1
done
```

The [pilot report](results/ring11_12_comparison_pilot.json) preserves the default
budget outcomes and the four complete results with per-file hashes. Coverage
after the pilot was 86 configurations and 220,502 states.

## Resumable comparison and replay

`scripts/audit_consistency_corpus.py` runs both checks for each configuration and
saves a result after each file. Its run manifest binds the selected inputs,
budgets and executable hashes. Rerunning the same invocation skips saved
results. Use a fresh output directory for a retry with different budgets or
to keep both attempts. Worker count can change between invocations.

The local search packs swaps into two bits per edge color. The index maps all
six global relabelings to their canonical state. Certificate generation still
selects the first eligible target in lexicographic order. Replay checks the
claimed target directly by testing the six inverse relabelings and requiring
both endpoints of every matching pair to make the same swap. Replay validates
full matching coverage and decreasing ranks. The two ring 12 pilot certificates
and state maps kept their SHA-256 hashes after this change.

```sh
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 12 --offset 18 --limit 761 --workers 7 --pairing-budget 5000000 \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring12-audit
```

## Complete ring 11–12 corpus window

The follow-up covered the 208 ring 11 and 777 ring 12 configurations outside
the pilot. The ring 11 batch used the default million-evaluation budget. The
ring 12 batches used five million evaluations. All four subprocesses for a
configuration had individual 120-second timeouts.

| Ring window | Configurations with both checks | Boundary states |
| --- | ---: | ---: |
| 4–10 | 82 | 161,452 |
| 11 | 210 | 1,550,010 |
| 12 | 779 | 17,250,176 |
| Total | 1,071 | 18,961,638 |

The [follow-up report](results/ring11_12_comparison_remainder.json) records the
probe and certificate binary hashes, comparison and replay outcomes, counts and
per-file state-map and proof hashes. The corpus has 7,129 configurations above
this completed ring window.

## Ring 13 pilot

The pinned corpus contains 2,025 ring 13 configurations. Each has 66,430
canonical boundary states. A state and fixed color can have at most 132
noncrossing matchings, and an exhaustive pass across all states and three
fixed colors visits 6,128,486 matchings.

The consistency path enumerates edge colors directly in lexicographic order.
It introduces labels in order of first occurrence and uses the XOR of the
prefix to determine the final edge. Tests compare the entire ordered state
list against the previous vertex-boundary enumeration through ring 12.
The consistency path validates the embedded disk independently of the
vertex-partition enumeration limit.

Reproduce the first two configurations and the following 14 using the default
extension-node and round limits, a 25-million matching budget, and a 120-second
timeout for each subprocess. Both selections use filename order.

```sh
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 13 --limit 2 --workers 2 --pairing-budget 25000000 --timeout 120 \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring13-pilot
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 13 --offset 2 --limit 14 --workers 6 --pairing-budget 25000000 --timeout 120 \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring13-followup
```

Both batches matched the upstream state sets and passed complete certificate
replay. The 16 configurations cover 1,062,880 states. Their largest observed
searches used 405,380 extension nodes, 10,184,718 matching evaluations and 15
closure rounds. The D0026 and D0027 ring 12 regressions retained their previous
state-map and proof hashes. The [pilot report](results/ring13_comparison_pilot.json)
records all inputs, outcomes, tool hashes and per-file proof hashes.

## Complete ring 13 corpus window

The remaining 2,009 ring 13 configurations matched the upstream planar initial
and final state sets and passed complete certificate replay across 133,457,870
states. With the pilot, the ring 13 total is 2,025 configurations and 134,520,750
states. Across ring 13, the highest extension-node count was 614,575 on D5526,
the highest pairing count was 13,988,300 on D1690, and the highest round count
was 20 on D1858. The [follow-up report](results/ring13_comparison_remainder.json)
records every input and result hash.

The follow-up used the sources and default node budget from `50d7fb0` with the
following selection and limits.

```sh
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 13 --offset 16 --limit 2009 --workers 8 --pairing-budget 25000000 \
  --timeout 120 --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring13-remainder
```

## Ring 14 extension-node limit

The pinned corpus contains 2,799 ring 14 configurations and each has 199,291
canonical states. A state and fixed color can have 429 planar matchings, and
one exhaustive pass visits 27,759,681 matchings. D0039 and D0247 exhausted the
default million-node extension budget with 26,630 and 20,051 states still
unknown. The resulting certificates replayed with partial coverage of 163,953
and 186,163 states respectively. The local probe reported `unknown` and the
runner skipped upstream comparison for those attempts.

The diagnostic, certification CLI and audit drivers accept `--node-budget N`
to set the shared extension-search budget. Synchronous closure retains prefixes
of matchings already satisfied in an earlier round. Cached matches still count
against the configured pairing budget, preserving interruption and rank behavior.

```sh
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 14 --limit 2 --workers 2 --pairing-budget 100000000 --timeout 180 \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring14-default
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 14 --limit 2 --workers 2 --node-budget 2500000 \
  --pairing-budget 100000000 --timeout 180 \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring14-retry
```

With the higher ceiling, D0039 used 1,142,925 nodes and D0247 used 1,114,430
nodes. Both reached zero unknown states and matched the upstream initial and
final state sets across all 199,291 states each. Both certificates replayed
completely. The [ring 14 budget report](results/ring14_extension_budget_pilot.json)
preserves the partial attempts and successful retries.

## Complete ring 14 corpus window

The continuation used the verified retry budgets on the remaining 2,797
configurations and allows 240 seconds per subprocess. Each comparison and
replay is saved as soon as the configuration finishes.

```sh
python3 scripts/audit_consistency_corpus.py /tmp/l4c-configs/D \
  --ring 14 --offset 2 --limit 2797 --workers 7 --node-budget 2500000 \
  --pairing-budget 100000000 --timeout 240 \
  --local-probe /tmp/l4c_local_probe --upstream-probe /tmp/l4c_upstream_probe \
  --certificate-cli ./build/l4c_consistency --output /tmp/l4c-ring14-remainder
```

All 2,797 remaining configurations matched the upstream initial and final
state sets and passed complete replay. With the two pilot cases, ring 14 covers
2,799 configurations and 557,815,509 states. The largest observed counts were
1,889,140 extension nodes on D6734, 62,923,533 matching evaluations on D0609, and
20 rounds on D2044. The [follow-up report](results/ring14_comparison_remainder.json)
records the pinned tools and per-file input, state-map and proof hashes.
