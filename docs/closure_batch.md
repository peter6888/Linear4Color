# Resumable closure corpus audit

The batch driver is a Python 3 standard-library script for macOS/Linux. It invokes
the C++ closure generator and its separate `--verify` path. It does not implement
a second mathematical closure verifier; the existing independent oracle tests
remain the cross-check on that implementation.

## Start small, then extend scope

From the project root, build the tools and use the pinned corpus:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --limit 4
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --resume --timeout 30
python3 scripts/audit_closure.py /tmp/l4c-configs/D --output /tmp/l4c-closure-audit --verify-only --timeout 30
```

The first command selects the first four sorted filenames, not four arbitrary
supported cases. It reports `discovered=8200 selected=4` and should finish with
`complete=4`. `--resume` without a limit selects all discovered files, independently
reverifies complete saved proofs, and generates/retries all other supported cases.
The full current run reports `complete=292 unsupported=7908`. Its exit code is
**2**, intentionally indicating that the selected scope was not fully certified.
That is expected for the current ring≤11 limit, not an unexpected process crash.

`--verify-only` performs no extension or closure search. Missing certificates,
invalid certificates and valid partial certificates are separate results. It
must report the same 292 complete proofs after the full search succeeds. Cached
manifest flags are never trusted as evidence of completeness.

## Scope and provenance

The input directory is scanned nonrecursively for `.conf` files and sorted by
filename. `--limit N` selects only the first N names; it never changes the claimed
full-corpus denominator. The manifest records discovered, selected and processed
counts separately, along with mode, source Git commit when available, input-file
SHA-256 hashes, tool/script SHA-256 hashes and verified certificate hashes. The engine-reported limits and their source
(`reported` or conservative `legacy_fallback`) are explicit in the manifest.
A source Git commit alone is not a claim that local files match that commit;
the per-file hashes identify the actual inputs. Each configuration is hashed
again after processing; changes during its check invalidate that row's result.

The output directory contains:

- `<filename>.closure`: generator output, which may be partial or unverified after
  an interrupted verification; the suffix alone never establishes validity.
- `manifest.json`: the current invocation's explicitly scoped results/checkpoint.
- `last_search.json`, `last_resume.json`, `last_verification.json`: final snapshots
  of the latest completed invocation in each mode. A verification run does not
  overwrite the saved search statistics.

A later invocation with a different limit replaces the current manifest scope;
it does not claim that an old wider run was rechecked. Earlier proof files remain
available for semantic revalidation. Missing/incomplete/invalid cached proofs
are retried in resume mode; a complete proof is reused only after the current
verifier accepts it with `certified == orbits > 0`. This also applies when the
executable has changed. Hashes are provenance, not a signature or formal proof.

The ring-11 summary and supported-case CSV committed under `docs/results/`
describe the current measured pinned run; earlier ring-10 reports remain historical
comparison data. Full generated proof sets are not bundled; regenerate them
with the commands above. The CSV includes each supported configuration's input
hash, proof hash and verified coverage, plus generator statistics.

## Status meanings

| Status | Meaning |
|---|---|
| `complete` | Standalone verification accepted every boundary class |
| `partial` | A valid certificate covers only some classes |
| `unknown` | The generator hit a node/move budget; its partial proof was still checked |
| `unsupported` | Header is outside the engine-reported ring / vertex limits (currently ring≤11 / vertices≤64) |
| `search_timeout` | Generation exceeded the per-process wall limit |
| `verification_timeout` | Proof checking exceeded the per-process wall limit |
| `invalid_input` | Malformed header or generator rejection |
| `invalid_certificate` | The verifier rejected the saved/generated proof |
| `missing_certificate` | Verify-only mode found no saved proof |
| `input_changed` | Input content changed during its check |
| `error` | Other tool execution failure |

Exit 0 means every selected file is complete; exit 2 means incomplete coverage
(including unsupported cases), and exit 130 means interruption. Invalid CLI
arguments also use argparse's exit 2. A completed scan is not equivalent to
complete certification.

`--timeout` defaults to 30 seconds **per subprocess**, separately for generation
and verification. This complements, rather than replaces, the C++ node/move
budgets. It does not bound the full invocation. A timeout is not a mathematical
failure. Current input sizes outside the C++ limits are classified before search.

## Checkpoints and output ownership

Results are saved atomically after each supported attempt and after each block
of 100 unsupported entries, then at completion/interruption. The last few cheap
unsupported classifications may need repeating after a hard kill. A POSIX advisory
lock prevents two audits from writing the same output directory concurrently;
locks release automatically when the process exits. An unrelated or malformed
`manifest.json` is not overwritten: choose a separate output directory.

## Measured pinned coverage

Corpus commit: `c2ce7a96e35256201526e2abb51a39d04a588b53`.
All 8,200 files were classified. All 292 supported cases generated complete proofs
and passed a subsequent verify-only invocation. No supported case timed out or
remained partial. These include all 210 ring-11 configurations. The 7,908 larger-
ring cases remain outside scope; this is not full-corpus reducibility certification.
Every one of the original 82 proof files remained byte-identical.

| Ring size | Configuration count | Current result |
|---:|---:|---|
| 6 | 1 | Complete |
| 7 | 1 | Complete |
| 8 | 5 | Complete |
| 9 | 15 | Complete |
| 10 | 60 | Complete |
| 11 | 210 | Complete |
| 12 | 779 | Unsupported |
| 13 | 2,025 | Unsupported |
| 14 | 2,799 | Unsupported |
| 15 | 1,695 | Unsupported |
| 16 | 526 | Unsupported |
| 17 | 69 | Unsupported |
| 18 | 15 | Unsupported |

See [ring-11 implementation and benchmark](closure_ring11.md) and the measured
[summary](results/closure_ring11_summary.json) / [case list](results/closure_ring11_supported.csv).

Validation includes real-generator integration tests for scope changes, semantic
resume, corrupt-certificate detection/repair, forged manifest flags, valid
zero-coverage proofs, verify-only behavior, search/check timeouts, output locking
and protection of unrelated manifests. Python is optional at CMake configure time;
when found on a POSIX platform, `closure_batch` is registered in CTest (12 total tests in the current measured
Linux run). The driver itself requires Python 3 and POSIX `fcntl`.


## Phase timing and faster existing-proof checks

The current reader uses exact DP counts and the full checker expands cyclic-run
templates in the unchanged canonical order. Existing proof files can be checked
with `--verify-only`; regeneration is not required. Every proof is still checked.

Progress lines include `seconds`, `generation` and `verification`. Manifest rows
use `generation_seconds` / `verification_seconds` for the two entire subprocess
phases, and optional nested `closure_search_seconds`, `self_check_seconds`,
`proof_read_seconds`, `proof_check_seconds` from the C++ tool. Rejected-cache
verification time is included if resume subsequently regenerates a proof.
`phase_totals` aggregates them; `elapsed_seconds` includes surrounding hashing,
classification and checkpoint work. Do not add nested phases to their enclosing
subprocess times. See [timing definitions and measurements](closure_latency.md).

The current Linux suite has 12 CTest entries (including the Python batch suite),
and the latest case-by-case validation preserves all 292 old proof hashes.


## Opt-in sample selection

`--experimental-ring12` forwards the explicit engine trial flag to capability
queries, generation and verification. It fails early if the executable cannot
report ring-12 support. `--move-budget N` forwards an explicit nonnegative uint64
candidate limit; default generation budgets remain unchanged.

`--ring-size N` selects matching well-formed headers before `--limit`. Additional
manifest fields are `matched`, `filter_ring_size`, `filter_invalid_headers`,
`engine_flags`, and the explicit `ring_filter` / `ring_filter_prefix` scope.
Invalid headers excluded by this filter are named in the manifest, not silently
counted as validated. The default unfiltered audit remains ring≤11. See the
[limited ring-12 pilot](ring12_trial.md); only four of 779 ring-12 files were tested.

## Bounded windows

`--offset N` skips N sorted matching filenames after `--ring-size` filtering
and before `--limit`. Offset defaults to zero. Nonzero offsets are reported as
`filename_window` or `ring_filter_window`; the manifest records
`selection_offset` and `selection_limit`. A window does not claim coverage of
previous windows. Use the same selection flags for `--resume` and `--verify-only`.
Separate output directories retain each batch's manifest.
