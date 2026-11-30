# Proof and library release contract

The project has two deliverables: a complete, reviewable mathematical argument
with reproducible computational evidence, and a library whose public guarantees
are documented and enforced. Passing sample tests alone establishes neither.

## v0.3 merge scope

v0.3 is a research milestone: finite boundary extension and ranked Kempe closure
certificates under the model in [the certificate specification](closure_certificate.md).
The baseline coloring API remains separate from this certificate pipeline.
The normal closure CLI supports ring sizes up to 11; ring 12 is opt-in.
No stable ABI, production latency bound or complete new proof is promised.

| Merge gate | Evidence required |
|---|---|
| Reproducible correctness | Release CTest on Linux and macOS; Linux Debug with AddressSanitizer and UndefinedBehaviorSanitizer |
| Certificate trust boundary | Independent verification, malformed/corrupted records rejected, unknown/partial/timeout never counted as complete |
| Corpus provenance | Pinned source revision, configuration/proof hashes and precise selection scope |
| Honest coverage | Preserve published 292-case default subset and the separate 8/779 ring-12 sample; do not require all 779 to merge this milestone |
| Reviewability | Document hypotheses, quantifiers, ranked dependencies and remaining proof obligations |

The checked-in workflow implements the platform and sanitizer gates. A workflow
file is not evidence of a successful run: inspect the actual checks on the PR
before merging. The locally reported Mac tests and corpus measurements are
separate evidence. Keep the PR in draft until required checks pass and review
findings are resolved. Failure of an experimental sample is investigated and
reported; it is not silently removed from the denominator.

## Mathematical completion gates

1. Specify the graph class, embedding, configuration occurrence, exterior model,
   allowed transformations and the exact theorem each certificate proves.
2. Prove soundness of the verifier rules and their relationship to actual planar
   exteriors, including all preconditions; bounded experiments do not replace
   this argument. The verifier currently shares low-level enumeration routines
   with generation, so replay is not an independently implemented oracle.
3. Supply verified reducibility coverage for every configuration used by the
   chosen unavoidable set, or a justified replacement set. Unknown is a missing
   result, not a proof of non-reducibility.
4. Supply the unavoidability/discharging argument and its reproducible checks.
5. Prove reduction terminates, preserves the required graph/embedding properties,
   and permits coloring recovery; compose local lemmas into a global theorem.
6. For an O(n) claim, provide the complete algorithm, data structures, and
   worst-case or amortized analysis for every stage, including input handling.

An executable verifier and a written soundness argument are the planned proof
artifacts. Proof-assistant formalization is a separate possible deliverable;
none is currently claimed. The baseline still relies on the established
four-color theorem to justify existence of a coloring for its exhaustive core.

## Product library gates

| Area | Required before a production-ready claim |
|---|---|
| API | Versioned contracts, validated public entry points, explicit preconditions for low-level primitives, installation and downstream consumer tests |
| Resource control | Documented time/memory behavior; enforceable budgets/cancellation for potentially unbounded searches; explicit failure results |
| Correctness | Independent edge verification for every returned coloring; adversarial, randomized and representative graph tests |
| Reliability | Sanitizer/fuzz coverage, malformed-input limits, reproducible builds, dependency/license audit |
| Operations | Supported platforms, release/version policy, performance data across graph families and documented limitations |

The current baseline can take exponential time in its residual DSATUR search and
has no public cancellation/budget contract. Low-level Kempe primitives assume
valid caller-supplied structures. Do not treat them as hardened untrusted-input
interfaces. The closure search move budget is not a process memory or total
wall-time cap; the batch driver's timeout is per subprocess.

After v0.3, prioritize missing reducibility mechanisms and reduction/recovery
integration, while building these library guarantees alongside them. Expanding
successful sample counts alone is not progress toward the remaining global proof.
