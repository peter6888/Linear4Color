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

Build the normal library first. Expected output:
`states=31 base=16 final=31 equal=True`. Probes currently restrict rings to 4..8;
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
test results. The 8,193 unsupported larger configurations were not run.

The runner defaults to four files, so reproducing this measured scope requires
`--limit 7`. A new output directory is required. There is no semantic resume yet.
The report is a cross-check, not a proof of arbitrary input correctness or of
recovery in actual host graphs. Upstream and local model limitations still apply.
