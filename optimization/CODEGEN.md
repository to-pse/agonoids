# Signed division by powers of two on eZ80

[Results](STATUS.md) · [Hardware](HARDWARE.md) · [Division reproducer](repro.c) · [Draft optimization request](ISSUE.md) · [Separate post-increment issue](POST-INCREMENT.md)

## Compiler evidence

AgonDev 0.23 eZ80-Clang 15.0.7 `c76386c0083e6a6236ff774275227e2389f85538`, ADL, no LTO. Kernels were built at `-Oz`, `-Os`, `-O2`, `-O3`; the driver always used `-Oz`. Widths are parameter and return widths; C promotions still apply. The original C collision code subtracts signed 32-bit values and divides before narrowing to 24 bits. `delta` in the reproducer yields:

```llvm
%3 = sub nsw i32 %0, %1
%4 = sdiv i32 %3, 256
%5 = trunc i32 %4 to i24
```

After the Z80 pre-legalizer combiner, `build/agon-Oz.mir` still contains `G_SDIV` with constant 256. After legalization it contains `CALL24 &_ldivs`. Unsigned division becomes `lshr` in IR, then `G_LSHR` and `CALL24 &_lshru`. Assembly adds another underscore. See the [legalizer](https://github.com/AgonPlatform/agon-llvm-project/blob/c76386c0083e6a6236ff774275227e2389f85538/llvm/lib/Target/Z80/GISel/Z80LegalizerInfo.cpp#L183-L185) and [libcall mapping](https://github.com/AgonPlatform/agon-llvm-project/blob/c76386c0083e6a6236ff774275227e2389f85538/llvm/lib/Target/Z80/Z80ISelLowering.cpp#L127-L136). General signed helpers remain at all four levels, including divisors 2, 16 and 1024. This does not establish compiler authors' intent or an arithmetic error.

CEdev-Clang 22.1.8 `ea221f883da3af00c187694da75b4b5ba62c2dd6` targeting `ez80` emitted the same helper lists for all five probes at all four levels: [AgonDev](results/agon-repro.csv), [CEdev](results/ce-repro.csv), [CEdev lowering](https://github.com/CE-Programming/llvm-project/blob/ea221f883da3af00c187694da75b4b5ba62c2dd6/llvm/lib/Target/Z80/GISel/Z80LegalizerInfo.cpp#L275-L283). The [nightly](https://github.com/CE-Programming/llvm-project/releases/tag/nightly) Linux archive `ez80-clang-link_ubuntu_nightly.zip` dated 2026-11-21 had SHA-256 `ce9e1e8262fc5654005956d40f16d959707750ccf139d1ca9141d4c6dfc15a0a`. The x86-64 executable ran under QEMU user mode on ARM64 for assembly output only. The game uses no CEdev objects or runtime.

## Static cost

Bytes in `-Oz / -Os / -O2 / -O3` order, excluding shared helpers. [All 188 symbol/level combinations](results/codegen.csv).

| Variant | Bytes | Main calls |
|---|---:|---|
| `hit_ref` | 351 / 351 / 336 / 336 | 2× `__lsub`, 2× `__ldivs`, up to 3× `__imulu` |
| `hit_bias` | 437 / 437 / 426 / 443 | per axis `__lsub`, `__lcmpzero`, `__ladd`, `__lshru` |
| `hit_early` | 338 / 338 / 356 / 356 | second division only if X passes |
| `hit_native` | 332 / 332 / 318 / 318 | 2× `__idivs` |
| `hit_combo` | 223 / 223 / 227 / 228 | per tested axis `__ixor`, `__ishru`; up to 3× `__imulu` |
| `hit_adl` | 174 / 174 / 174 / 174 | none; three `MLT` for the circle test |
| `s16_div` | 18 / 18 / 19 / 19 | `__sdivs` |
| `s24_div` | 18 / 18 / 19 / 19 | `__idivs` |
| `s32_div` | 22 / 22 / 23 / 23 | `__ldivs` |
| `s32_bias` | 68 / 68 / 73 / 73 | `__lcmpzero`, `__ladd`, `__lshrs` |
| `s32_adl` | 30 / 30 / 30 / 30 | none |

`__ldivs` normalizes signs and calls `__ldivu` → [__ldvrmu](https://github.com/AgonPlatform/agondev/blob/v0.23/src/lib/libclang/ldvrmu.src#L19-L40). No fast path for 256. Its inner loop runs 32 times with 10 fixed and up to 3 extra instructions: 320–416 instructions, not cycles, before call, register and sign costs. The 24- and 16-bit paths run 24 and 16 rounds. Long shifts by eight run eight steps; native shifts have a special case for at least eight bits.

In the `-Oz` lab map `ldivs.o`, `ldivs_lrems_common.o`, `ldivu.o`, `ldvrmu.o`, `lneg.o` use 24, 17, 16, 36, 13 text bytes (106 total). `lshru.o` and `lshrs.o` share 43 bytes. Removing one call does not remove a helper still referenced elsewhere. The structural upper bound `4×28 + 4 + 28 + 6×28 + 1 + 6 + 28 = 347` pairs means up to 694 long divisions and 22,208 inner rounds per tick, not an observed typical load.

## Model probes

Mean [model cycles](results/cpu.csv) per call over 128 inputs:

| Level / bits | Signed `/256` | Unsigned `/256` | Raw signed `>>8` | Unsigned `>>8` | Bias | Magnitude with sign restored |
|---|---:|---:|---:|---:|---:|---:|
| `-Oz` 16 | 439.37 | 46 | 133 | 46 | 160.97 | 150.52 |
| `-Oz` 24 | 577.47 | 119 | 114 | 119 | 150.06 | 271.97 |
| `-Oz` 32 | 1,013.01 | 299 | 294 | 299 | 380.99 | 1,287.99 |
| `-O2` 16 | 415.37 | 22 | 109 | 22 | 134.00 | 100.02 |
| `-O2` 24 | 553.47 | 95 | 90 | 95 | 121.55 | 246.94 |
| `-O2` 32 | 989.01 | 275 | 270 | 275 | 355.99 | 1,272.99 |

The negative control `-1 >> 8` yields −1 here, while `-1 / 256` yields 0. Arithmetic right shift of negatives is implementation-defined in C11. Bias adds 255 only for negative inputs, without overflow. `mag` uses unsigned negation to handle the minimum value. Sign restoration at 32 bits can cost more than division (`__lshrs` by 31); COMBO keeps a positive 24-bit magnitude.

At `-Oz`, signed long division by 2, 16, 256, 1024 averages about 1,003, 1,007, 1,013, 1,016 cycles versus 124, 199, 299, 349 unsigned. The 30-byte lab-only [s32_adl](hit_adl.asm) takes 27–43 cycles, mean 33.77, by reading upper bytes of an argument already on the stack. This does not generalize to intermediates already in registers.

## Reproduction

From the project root run `make -C optimization all`. See [model setup](STATUS.md#reproduction) and [draft](ISSUE.md) for IR and assembly commands. Optionally, from `optimization/`:

```sh
python3 -B codegen.py --ce ez80-clang
diff -u results/ce-repro.csv build/ce-repro.csv
ez80-none-elf-objdump -dr build/hit-Oz.o
ez80-none-elf-nm -S build/hit-Oz.o
```

Any future strength reduction must preserve truncation toward zero for all widths, negative remainders and minimum inputs. Evaluate speed and size separately. No compiler modification is part of the game.
