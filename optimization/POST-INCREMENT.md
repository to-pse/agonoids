# Draft: eZ80 ADL post-increment load in a byte hash loop

**Status:** observed during benchmark development; not submitted upstream. This is a reconstruction of the original context, not a newly verified standalone reduction. The separate [signed division request](ISSUE.md) is about generated code cost, not correctness.

**Toolchain:** AgonDev 0.23, eZ80-Clang 15.0.7 (`c76386c0083e6a6236ff774275227e2389f85538`), ADL, `-Oz`.

**Expected:** `*p++` reads the current byte, then advances the pointer. The following loop and an indexed `p[i]` loop must process the same `n` bytes.

```c
static uint32_t hash_bytes(uint32_t hash, const void *data, size_t n) {
    const uint8_t *p = data;
    for (size_t i = 0; i < n; ++i)
        hash = (hash ^ *p++) * 16777619UL;
    return hash;
}
```

**Observed in the early game build:** `inc hl` appeared before `ld c,(hl)` and the read was one byte ahead. A field immediately following the simulation tick count could therefore affect the digest. A different frame count must not change the result of the same simulation. This observation is specific to the original loop and code generation context.

**Reproduction recipe:** start from `fd6c816fd758589a032fdfadadbbc8f6f7ed7cff` in an isolated checkout with full history. That commit already includes the workaround. In `src/main.c`, replace just `hash^p[i]` in `hash_bytes` with `hash^*p++` as above; keep the caller and build flags. Compare `make` and `ez80-none-elf-objdump -dr obj/main.o` against the indexed build. The independent check is `make -C optimization benchmark-test CEMU="$CEMU"` with the [regression prerequisites](STATUS.md#reproduction). Compare equal tick counts with different frame schedules. Preserve the exact source, assembly and target observations before filing any upstream report.

**Production workaround:** Stage 1 used indexed loads. From Stage 2, `state_hash` serializes each field explicitly in little-endian order after timing. [The regression](benchmark_test.py) computes its own reference from linked memory. No change to the compiler is required to build the game.
