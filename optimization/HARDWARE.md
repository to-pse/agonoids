# Console8: HIT LAB 01 gegen das CPU-Modell

[Status](STATUS.md) · [Messverfahren](CONSOLE8.md) · [Nächster Test: vollständiges Spiel](BENCHMARK.md)

**Auf der Console8 war die ADL-Variante im Feldprofil bei `-Oz` 11,42-mal so schnell wie die C-Referenz.** Das Modell erwartet für dieselbe Messschleife 11,36×. Selbst wenn alle Paare die Box passieren und an beiden Kanten gefaltet werden (`seams`), bleiben 8,79×. Das gilt für die Aufrufschleife des Benchmarks, nicht für die Bildrate des Spiels.

## Datengrundlage

Zwei vom Anwender bereitgestellte Bildschirmfotos, je **ein vollständiger Lauf** mit Mode 129. Beide zeigen `PASS hits=25058 Q8=3x128 incl. ADL` und `DONE`. Die jeweils 63 Felder wurden als `Ticks/Blöcke` übertragen, einschließlich der Leerkontrollen und Skalarproben. Jedes Feld enthält mindestens 240 Ticks, jeder Block 128 Aufrufe. MOS-/VDP-Version, separat kalibrierte Tickfrequenz und Wiederholungsstreuung sind für diese Aufnahmen nicht belegt.

| Stufe | Foto in `optimization/pics/` | Rohdaten | Auswertung inkl. Modell |
|---|---|---|---|
| `-Oz` | `ChatGPT Image Dec 16, 2026, 02_03_37 PM.jpg` | [TXT](results/console8-Oz.txt) | [CSV](results/console8-Oz.csv) |
| `-O2` | `ChatGPT Image Dec 16, 2026, 02_04_39 PM.jpg` | [TXT](results/console8-O2.txt) | [CSV](results/console8-O2.csv) |

Die CSV-Dateien verwenden einen Punkt als Dezimalzeichen. Da je Stufe nur ein Foto vorliegt, sind Minimum, Median und Maximum identisch. Keine Hardwarewerte für `-Os` oder `-O3`.

## Vergleich der Kollisionstests

Alle Zeitangaben in der nächsten Tabelle sind **MOS-Ticks pro 1.000 Aufrufe**, einschließlich Schleife, Datenzugriff, Aufruf und Prüfsumme. Die Quotienten beziehen sich auf die Referenz derselben Zeile. Die Modellspalte verwendet `batch_256` aus [cpu.csv](results/cpu.csv), nicht den isolierten Funktionsmittelwert.

| Stufe | Profil | ref | combo | adl | ref/ADL Console8 | ref/ADL Modell | Abweichung |
|---|---|---:|---:|---:|---:|---:|---:|
| `-Oz` | field | 16,363 | 2,756 | 1,433 | 11,419× | 11,358× | +0,54 % |
| | mixed | 17,224 | 4,087 | 1,647 | 10,456× | 10,419× | +0,35 % |
| | xmiss | 16,435 | 2,604 | 1,393 | 11,798× | 11,611× | +1,61 % |
| | ymiss | 16,732 | 4,337 | 1,808 | 9,252× | 9,227× | +0,27 % |
| | close | 19,387 | 6,747 | 1,968 | 9,853× | 9,839× | +0,15 % |
| | seams | 19,082 | 6,747 | 2,170 | 8,793× | 8,788× | +0,06 % |
| `-O2` | field | 16,240 | 2,626 | 1,432 | 11,339× | 11,250× | +0,79 % |
| | mixed | 16,927 | 3,964 | 1,642 | 10,308× | 10,304× | +0,04 % |
| | xmiss | 16,204 | 2,496 | 1,403 | 11,546× | 11,508× | +0,33 % |
| | ymiss | 16,486 | 4,225 | 1,808 | 9,116× | 9,093× | +0,26 % |
| | close | 19,097 | 6,646 | 1,968 | 9,706× | 9,713× | −0,07 % |
| | seams | 18,808 | 6,595 | 2,170 | 8,667× | 8,680× | −0,15 % |

Beispiel `-Oz / field`: `ref = 266/(127·128)`, `adl = 270/(1472·128)`. Die adaptive Kalibrierung lässt die viel schnellere Variante wesentlich mehr Blöcke bearbeiten. Der Quotient beträgt `266·1472/(270·127) = 11,419`. Im Modell sind es `643967/56697 = 11,358`. Die relative Abweichung ist `100·(Faktor_Hardware/Faktor_Modell − 1)`. Für diese Rechnung braucht man keine Annahme über Ticks pro Sekunde.

* **`-Oz` reicht aus:** Derselbe ADL-Code und derselbe Treiber benötigen im Feldprofil 1,433 bzw. 1,432 Ticks pro 1.000 Aufrufe. Der Unterschied ist aus zwei Einzelläufen nicht belastbar. Die Referenz und die C-Varianten werden dagegen je Stufe neu kompiliert.
* **Die portable Alternative bleibt nützlich:** `combo` erreicht im Feldprofil 5,94× (`-Oz`) bzw. 6,19× (`-O2`). Das frühe Verwerfen allein verbessert vor allem `xmiss`; in `close` und `seams` ist `early` praktisch gleich schnell wie `ref` oder geringfügig langsamer.
* **Skalarproben:** Signed 32-Bit-`/256` benötigt bei `-Oz` 7,305 Ticks pro 1.000 Aufrufe, der korrigierte Shift 3,190 (2,29×). Bei `-O2` sind es 7,153 und 3,038 (2,35×). Die Variante mit Vorzeichenrückgabe nach Betragsbildung ist hier langsamer als die Division. Rohes `>>8` liefert für negative Reste andere Ergebnisse.
* **Grenze der Aussage:** Gute Übereinstimmung der relativen Kosten dieser Schleifen belegt keine absolute Taktgenauigkeit. Namentlich die 19,60× des isolierten Modellkerns `field/-Oz` haben keinen direkt entsprechenden Hardwarewert. Eine Subtraktion von `empty` entfernt zusätzlich dessen Funktionskörper und ist keine exakte Kernmessung.

## Auswertung erneut erzeugen

Ab `optimization/`:

```sh
python3 -B measurements.py --model Oz results/console8-Oz.txt > results/console8-Oz.csv
python3 -B measurements.py --model O2 results/console8-O2.txt > results/console8-O2.csv
```

`model_cycles_per_call` ist `batch_256/256`. `median_raw_speedup` und `model_speedup` verwenden `ref` bzw. `sdiv` als Basis, `speedup_delta_pct` die obige Prozentformel. `empty` hat keinen Beschleunigungsfaktor. Die Spalte `median_net_per_1000` ist nur die Differenz zur normalisierten Leerkontrolle.
