# Console8: HIT LAB 01 versus the CPU model

In the `-Oz field` collision **loop**, ADL ran 11.42× as fast as REF on Console8, versus 11.36× in the model. This does not predict the whole game's frame rate. See [game measurements](STATUS.md) and the [lab procedure](CONSOLE8.md).

## Inputs

One complete Mode 129 run per level. Both [photos](pics/) show `PASS hits=25058`, `Q8=3x128 incl. ADL` and `DONE`. Each transcription contains 63 `ticks/batches` cells. With one run the minimum, median and maximum are equal. No hardware runs for `-Os` or `-O3` are claimed.

| Level | Photo in `optimization/pics/` | Raw data | Summary with model |
|---|---|---|---|
| `-Oz` | `ChatGPT Image Dec 16, 2026, 02_03_37 PM.jpg` | [TXT](results/console8-Oz.txt) | [CSV](results/console8-Oz.csv) |
| `-O2` | `ChatGPT Image Dec 16, 2026, 02_04_39 PM.jpg` | [TXT](results/console8-O2.txt) | [CSV](results/console8-O2.csv) |

## Results

Times are **MOS ticks per 1,000 calls** including loop, input reads, calls and checksum. Ratios compare methods in the same row. The last column compares the measured ratio with the modeled batch ratio.

| Level | Profile | ref | combo | adl | REF/ADL Console8 | REF/ADL model | Difference |
|---|---|---:|---:|---:|---:|---:|---:|
| `-Oz` | field | 16.363 | 2.756 | 1.433 | 11.419× | 11.358× | +0.54 % |
| | mixed | 17.224 | 4.087 | 1.647 | 10.456× | 10.419× | +0.35 % |
| | xmiss | 16.435 | 2.604 | 1.393 | 11.798× | 11.611× | +1.61 % |
| | ymiss | 16.732 | 4.337 | 1.808 | 9.252× | 9.227× | +0.27 % |
| | close | 19.387 | 6.747 | 1.968 | 9.853× | 9.839× | +0.15 % |
| | seams | 19.082 | 6.747 | 2.170 | 8.793× | 8.788× | +0.06 % |
| `-O2` | field | 16.240 | 2.626 | 1.432 | 11.339× | 11.250× | +0.79 % |
| | mixed | 16.927 | 3.964 | 1.642 | 10.308× | 10.304× | +0.04 % |
| | xmiss | 16.204 | 2.496 | 1.403 | 11.546× | 11.508× | +0.33 % |
| | ymiss | 16.486 | 4.225 | 1.808 | 9.116× | 9.093× | +0.26 % |
| | close | 19.097 | 6.646 | 1.968 | 9.706× | 9.713× | −0.07 % |
| | seams | 18.808 | 6.595 | 2.170 | 8.667× | 8.680× | −0.15 % |

For `-Oz field`, `ref = 266/(127×128)` and `adl = 270/(1472×128)` ticks per call. Adaptive calibration assigns more batches to faster methods. The two field ADL costs (1.433 and 1.432) use identical assembly and driver; one run per level cannot distinguish them reliably. Retain `-Oz` for the game.

Portable COMBO achieved 5.94× / 6.19× on `field`. Early rejection alone helps most on `xmiss`, not `close` or `seams`. At `-Oz` signed 32-bit `/256` cost 7.305 versus 3.190 ticks per 1,000 calls for the corrected shift (2.29×); at `-O2`, 7.153 versus 3.038 (2.35×). Similar **relative** costs do not establish cycle accuracy. The isolated model result of 19.60× excludes the caller.

## Reproduce the CSV comparison

From `optimization/`, with `build/` present:

```sh
for level in Oz O2; do
  python3 -B measurements.py --model "$level" "results/console8-$level.txt" > "build/console8-$level.csv"
  diff -u "results/console8-$level.csv" "build/console8-$level.csv"
done
```
