# carp-slab

Payload-agnostic, GPU-uploadable (`Array Uint32`) memory pool allocators and Dawn/Tint-strict WGSL atomic pool & telemetry generators for Carp, with zero knowledge of trees, voxels, SDFs, or materials:

- **`SlabPool` (`slab_pool.carp`)**: Variable-run (`1 .. max_class`) bucketed `Uint32`-word slab allocator parameterized strictly by `(stride_words, max_class, init_slot_cap)`. Uses `O(1)` intrusive free-lists inside freed slot word `0` (`0` heap allocations during `alloc!` / `free!` / `insert-slot-in-run!` / `remove-slot-in-run!`), reserves slot `0` as a zeroed NULL sentinel, and exposes `raw-ptr` / `upload-byte-size` for 1-call GPU SSBO uploads.
- **`RingPool` (`ring_pool.carp`)**: Fixed-stride power-of-two ring free-list pool matching the lock-free GPU compute SSBO ring layout (`head`, `tail`, `free_ring[cap_pow2]`, `words[cap_pow2 * slot_words]`), plus `RingPool.quantize-q12`, `RingPool.accumulate-split52!`, and `RingPool.reconstruct-split52` for exact IEEE-754 52-bit CPU reconstruction of split-word GPU atomic telemetry.
- **`SlabWGSL` (`slab_wgsl.carp`)**:
  - `SlabWGSL.ring-allocator-wgsl` — Backward-compatible lock-free `head`/`tail` ring-allocator snippet.
  - `SlabWGSL.cas-directory-allocator-wgsl` — Contention-safe 3-state `EMPTY_SLOT (0xFFFFFFFFu) -> CLAIM_SLOT (0xFFFFFFFEu) -> slot` `atomicCompareExchangeWeak` directory claim helper gated by a dedicated `alloc_used` counter + `pool_full` flag (preventing `atomicSub` head-rollback races under heavy contention), plus pre-scrubbed barrier-safe slot release (`cslab_release_scrubbed_slot`).
  - `SlabWGSL.split52-telemetry-wgsl` — 52-bit split-word (`& 4095u`, `>> 12u`) GPU `atomic<u32>` Q12 telemetry helpers.

## Usage

```clojure
(load "../carp-slab/carp-slab.carp")
```
