# Q8 collision equivalence and arithmetic bounds

[Reference and alternatives](hit.c) · [ADL](../src/hit_adl.asm) · [Assertions](../include/hit.h) · [Native physics](NATIVE24.md)

## Collision contract

Normalized Q8 positions satisfy `0 ≤ x < 640×256` and `0 ≤ y < 480×256`. Integer radius `r` is 0–50, at most 28 + 22 for large asteroid versus large UFO. The UFO hull is tested only while its position is valid. All variants use `int (const Body *, const Body *, int)` with the same layout. Do not pass unfolded predictions.

For one axis with span `S` pixels and directed Q8 difference `d`, [the reference](../src/main.c#L101) calculates `q = trunc(d / 256)` before correcting by ±S outside `[-S/2, S/2]`. Only the magnitude and square matter after that.

1. `t = floor(abs(d)/256) = abs(q)` even for negative remainders.
2. `0 ≤ t < S`. The folded magnitude is `min(t,S-t)`. At half span either sign gives the same square.
3. The axis passes exactly when `t ≤ r` or `S-t ≤ r`. Since `r ≤ 50 < S/2`, these cannot both hold. ADL checks the direct distance first.
4. If X fails, Y cannot rescue the pair. Both accepted components are 0–50, so `x²+y² ≤ 5,000`. Three `MLT` instructions with byte operands suffice. Equality with `r²` counts as a hit.

`bias` uses `(d + (d < 0 ? 255 : 0)) >> 8` on a target with arithmetic right shift. `native` narrows operands before subtraction and uses `/256`, not `/256L`.

| Q8 difference | Truncate before folding | Raw arithmetic `>>8` | Interpretation |
|---:|---:|---:|---|
| −257 | −1 | −2 | Negative remainder |
| −256 | −1 | −1 | Exact multiple |
| −255 / −1 | 0 | −1 | Negative subpixel distance |
| 0 / 255 | 0 | 0 | Within a pixel |
| 256 / 257 | 1 | 1 | Positive |
| 161,152 (629.5 px) | 629 | 629 | Folded X is −11, not −10 |

In the last example `dy=0, r=10` misses. Folding Q8 first would give `trunc(−10.5) = −10`, a hit. Truncating both positions separately also loses fractional carry. The exact unfurled Q8 acceptance intervals would be `abs(d) < (r+1)×256` or `abs(d) ≥ (S-r)×256`, with different endpoint inclusion.

## Physics

Signed ADL `int` spans −8,388,608 to 8,388,607. These conservative bounds assume current game-generated inputs, not arbitrary objects. Units are Q8 unless stated otherwise.

| Operation | Bound |
|---|---|
| World and movement | W=163,840, H=122,880; maximum differences 163,839 / 122,879. With a ±3,072 shot step, pre-wrap X is [−3,072,166,911] and Y [−3,072,125,951]. One wrap suffices. Each extra muzzle advance calls `move` separately. |
| Spawn, burst, wave, respawn | Asteroids ±200, particles ±500. Wave X ≤ `(40+9×57)×256=141,568`, Y ≤ `420×256=107,520`. Respawn (81,920, 61,440). Fragments inherit normalized positions. |
| Player | Direction components ≤256 in magnitude. Before clamping, at most 1,024+32=1,056; afterwards ±1,024. Damping numerator ≤1,151. Shot ≤1,024+8×256=3,072. Hyperspace ≤639×256 / 479×256. |
| UFO | Small X speed ≤448+64×10=1,088, large ≤576. Y speed ≤384. Shots ±1,280. X before removal −1,088 to 164,927. Clamp Y to 5,120–117,760. See [spawn promotions](NATIVE24.md#changes-and-bounds). |
| Small UFO aim | Divide the **unfolded** Q8 difference by 256 first. Then `abs(dot) ≤ (639+479)×256=286,208`. Full Q8 products would exceed signed 24 bits. |
| Title | Direction × speed ≤256×120=30,720 before division. Same wrapping as gameplay. |
| Renderer | All signed 32-bit Q8 values map to signed 24-bit pixels. Correct a negative high part by +1 only with a nonzero remainder. [Details](RENDERER.md#arithmetic). |
| Squared distances | Pixel half-spans give `320²+240²=160,000`. In Q8 even `81,920²` exceeds signed 32 bits and `50²×256²=163,840,000` exceeds signed 24 bits. Truncate first. |

## Autopilot

[The planner](../src/autopilot.c) folds **in Q8**. A type-only change must preserve that order.

| Operation | Intermediate bounds |
|---|---|
| `wrap`, `magnitude` | Half spans 81,920 / 61,440 inclusive. `max + min/2` ≤440 on folded pixel values, ≤1,536 for current ship speeds. No absolute value reaches `INT24_MIN`. |
| `aim` | Relative speeds ≤2,112 / 1,408. Initial time ≤440/8=55. Cap at 85 before every product. Products ≤179,520 / 119,680, sums ≤261,440 / 181,120. |
| Aim refinement | After division ≤1,021 / 707 pixels; norm ≤1,374; next uncapped time ≤171. `abs(dot) ≤ (1,021+707)×256=442,368`. UFO bonus 48 and `best=32767` fit. |
| `assess` | Relative speed ≤1,280+1,024=2,304 per axis including enemy shots. Step ≤34,560. Horizon ≤90, product ≤207,360. Rejection bound `r+24+810 ≤870` pixels for conservative `r≤36`. |
| Last iteration | The update **after** the 90-tick sample reaches 105 ticks. Maxima `81,920+105×2,304=323,840` / `61,440+105×2,304=303,360`. Folding can only reduce the magnitude. Short-lived shots use a shorter horizon. |
| Costs and emergencies | Norm ≤440, `t/4 ≤22`. Axis checks precede squares (`r≤36`, sum ≤2,592). Avoidance vector within ±320 / ±240 pixels; fallback relative speed divided by 16 ≤144, then fallback 1. |
| `evade_plan`, `auto_control` | Avoidance dot magnitude ≤143,360. Do **not** narrow `dotbest=-2147483647L` in `aim` or `evade_plan` unchanged. Stage 2 uses `INT_MIN` for UFO targeting. |

## Layout and limits

Local 24-bit intermediates do not change the ABI. ADL expects 32-bit X/Y at offsets 0 and 4; pixel conversion copies three bytes starting one byte into each field. A hypothetical packed layout change would save two bytes per body, at most 124 bytes for `28+4+16+2+1+6+5=62` bodies. It would require new assembly offsets and traces. Host `int` does not model 24-bit overflow. Audit signedness, unsigned horizons and `long` constants separately. These bounds do not cover score or independent timers. Recheck them for new forces, speeds, field sizes or prediction horizons.
