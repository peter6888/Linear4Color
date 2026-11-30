# Conditional correctness of a supplied reduction stack

This note composes the single-disk recovery contract. It is not a complete
four-color theorem proof, nor a proof of completeness of configuration search.

## Objects and assumptions

Let G_0,...,G_k be the saved graph sequence. Layer i deletes exactly the mapped
configuration interior from G_i, obtaining G_(i+1), with surviving vertices
renumbered by an injective order-preserving map. Ring and exterior edges remain.
The caller supplies a valid simple spherical planar rotation at the first layer.
Deleting vertices preserves the cyclic order of surviving neighbors. No graph
contraction, identification or added edge is performed.

Each accepted occurrence passes the disk checker. Each accepted closure proof
passes verification and covers every enumerated canonical boundary coloring.
The required local mathematical assumption is that the abstract exterior model
covers every actual exterior encountered, and that the ranked recovery rule is
sound under the disk hypotheses. These are the model/soundness obligations
listed in the release contract; computational replay does not replace them.

## Induction over recovery

Assume a proper four-coloring of G_k is supplied. Recovery checks its size,
color range and every edge before attempting any lift.

Suppose G_(i+1) is properly colored. The inverse compaction map gives a proper
coloring of G_i minus the deleted interior: the reduced graph has exactly those
vertices and edges. Assign -1 only to the deleted interior. The saved occurrence
and its exterior now meet the concrete recovery input contract.

Under the local soundness assumption, complete closure coverage supplies a
ranked strategy for this boundary. Each Kempe operation swaps a whole actual
exterior two-color component; rank decreases between strategy rows. A base row
supplies a checked extension to the interior. The implementation recomputes
components and validates the final coloring against all host edges. Consequently
a successful layer returns a proper coloring of G_i, including any vertices
restored at later indices. Their colors need not be preserved, only propriety.

Applying this step for i=k-1 down to 0 yields a proper coloring of G_0. There is
no requirement that disks be independent in this conditional composition; each
occurrence must be valid in its own saved graph. The present tests do not cover
all such interacting occurrences.

## What success and failure establish

Even without trusting the abstract existence argument, a returned coloring can
be checked directly on G_0. The CLI performs this final independent edge check.
If certificate instantiation fails, no coloring is emitted; this is a failure
of this execution path, not a counterexample to the four-color theorem.

The stack terminates if its finite local replays terminate. It does not show
that a suitable occurrence exists for every residual graph, that all needed
configurations have complete certificates, or that baseline core search has
practical resource bounds. Those require unavoidability, reducibility coverage,
full algorithm integration and complexity arguments.

## Resource and API limits

The stack copies host snapshots and certificates. Their total size can grow
quadratically or worse with input/depth and proof sizes; no linear storage claim
is made. Plain recover discards each completed layer record, while
recover_with_trace retains records in reverse layer order. Both run the same
checks. Neither provides a cancellation or hard process-memory limit.

The low-level constructor assumes a valid spherical rotation. It is not an
untrusted-input parser. The CLI obtains its initial embedding through the
validated graph embedding path. Stable packaging and stronger public input and
resource contracts remain product-release requirements.
