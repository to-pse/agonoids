Draft only — not submitted. Suggested component: AgonPlatform/agon-llvm-project, Z80 GlobalISel. The same reproducer also applies to CE-Programming/llvm-project.

# [eZ80/ADL] Consider strength reduction for signed division by constant powers of two, especially 256

## Summary

On eZ80 in ADL mode, signed division by 256 still lowers to a general-purpose division libcall at `-Oz`, `-Os`, `-O2` and `-O3`. I use Q8 positions in collision tests; the hot expression is the difference of two signed 32-bit coordinates divided by 256, truncated to a signed 24-bit pixel delta. This is a missed optimization request, not a wrong-code report.

## Reproducer

Save as `repro.c` (no headers or libraries needed):

```c
long div256(long x) { return x / 256L; }
int delta(long a, long b) { return (int)((a - b) / 256L); }
unsigned long logical(unsigned long x) { return x / 256UL; }
int native(int x) { return x / 256; }
long bias(long x) { return (x + (x < 0 ? 255L : 0L)) >> 8; }
```

```sh
for opt in Oz Os O2 O3; do
  ez80-none-elf-clang -"$opt" -S repro.c -o "agon-$opt.s"
  ez80-clang -"$opt" -S repro.c -o "ce-$opt.s"
done
ez80-none-elf-clang -O2 -S -emit-llvm repro.c -o -
ez80-none-elf-clang -O2 -S -mllvm -print-after=z80-prelegalizer-combiner \
  -mllvm -print-after=legalizer repro.c -o /dev/null
```

Tested compilers, independently:

* AgonDev 0.23, Clang 15.0.7, AgonPlatform/agon-llvm-project `c76386c0083e6a6236ff774275227e2389f85538`, target `ez80-none-unknown-elf`.
* CEdev nightly, Clang 22.1.8, CE-Programming/llvm-project `ea221f883da3af00c187694da75b4b5ba62c2dd6`, target `ez80`.

## Actual result

Both compilers emit the following calls at all four levels, plus `__frameset0` at `-Os/-Oz`:

| Function | Calls |
|---|---|
| `div256` | `__ldivs` |
| `delta` | `__lsub`, `__ldivs` |
| `logical` | `__lshru` |
| `native` | `__idivs` |
| `bias` | `__lcmpzero`, `__ladd`, `__lshrs` |

For example, AgonDev `-O2` emits:

```asm
_div256:
    ld iy, 0
    add iy, sp
    ld hl, (iy + 3)
    ld bc, 256
    xor a, a
    ld e, (iy + 6)
    call __ldivs
    ret
```

The AgonDev IR for `delta` contains `sub nsw i32`, `sdiv i32 …, 256`, `trunc i32 … to i24`. `G_SDIV` with a `G_CONSTANT i32 256` operand survives the Z80 pre-legalizer combiner. After legalization I see `CALL24 &_ldivs`. See the [Agon fork](https://github.com/AgonPlatform/agon-llvm-project/blob/c76386c0083e6a6236ff774275227e2389f85538/llvm/lib/Target/Z80/GISel/Z80LegalizerInfo.cpp#L183-L185) and the [CE fork](https://github.com/CE-Programming/llvm-project/blob/ea221f883da3af00c187694da75b4b5ba62c2dd6/llvm/lib/Target/Z80/GISel/Z80LegalizerInfo.cpp#L275-L277). AgonDev's [32-bit division loop](https://github.com/AgonPlatform/agondev/blob/v0.23/src/lib/libclang/ldvrmu.src#L19-L40) always runs 32 iterations.

## Suggested optimization

Would a target-specific pre-legalizer combine be appropriate for positive constant divisors `2^k`, `0 < k < bitwidth-1`? Preserve truncation **towards zero**. For a signed value `x`, either use

```text
ashr(x + select(x < 0, (1 << k) - 1, 0), k)
```

or use the arithmetic quotient and increment it only when `x < 0` and any discarded bit is set. For `sdiv exact` or known nonnegative inputs, no such correction is needed. A plain arithmetic shift would map `-1` to `-1`, not `0`. No signed `abs(INT_MIN)` is required.

In particular, for `k=8` a byte extract plus correction may beat both a divide and a variable-count shift helper. If the result is truncated to 24 bits, the upper sign byte need not be materialized. For the standalone stack-argument `div256`, this illustrative ADL sequence assembled to 30 bytes with AgonDev:

```asm
    ld iy,0
    add iy,sp
    ld hl,(iy+4)   ; input bytes 1..3
    ld a,(iy+6)
    rlca
    sbc a,a
    ld e,a         ; sign extension for E:UHL
    ret z
    ld a,(iy+3)
    or a,a
    ret z
    ld bc,1
    add hl,bc
    ret nc
    inc e          ; propagate carry for -255..-1
    ret
```

This sequence assumes the value is already in its stack slot. The register case needs separate costing. At `-O2` the current wrapper is 23 bytes excluding shared library code. In a CEmu CPU-only model (one cycle per byte access, no interrupts or peripherals), the two versions averaged about 34 vs. 989 model cycles over the same 128 values, including extrema. These are **not hardware measurements**. Keeping the libcall at `-Oz` may still make sense when already linked. A specialized shared helper for signed `/256` could also be useful if inlining is too costly.

Suggested tests: i16/i24/i32, positive powers of two and unsigned controls, exact division and truncating users, `INT_MIN`, `INT_MIN+1`, `-257`, `-256`, `-255`, `-1`, `0`, `1`, `255`, `256`, `257`, `INT_MAX`. Check both value equivalence and absence of general division helpers where profitable. Would you prefer a change in the shared backend or a target-specific runtime helper first?
