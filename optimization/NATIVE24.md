# Stage 2 – native 24-Bit-Spielphysik

**Stage 2 abgeschlossen.** Im CPU-Modell benötigt die Simulation 3,75 % weniger Zyklen in Welle 1 und 3,43 % in Welle 10. Mit Rendering und Benchmarkschleife sind es 2,28 % und 2,16 %. Alle 7.200 verglichenen Zustände und Spielbilder stimmen bytegenau überein. NATIVE24 bleibt Standard: weniger CPU-Arbeit, bestätigte Spielzustände und unverändertes Körperlayout.

## Console8-Ergebnisse

Übermittelte Einzelmessungen, jeweils `-Oz`, Mode 129, FULL/FAST, Sound aus, 3.600 Simulationsticks und 59 vollständige Messfenster.

| Messwert | BASE W1 | NATIVE24 W1 | BASE W10 | NATIVE24 W10 |
|---|---:|---:|---:|---:|
| Frames | 2.719 | 2.727 | 2.175 | 2.190 |
| MOS-Ticks | 7.206 | 7.208 | 7.204 | 7.204 |
| AVG FPS | 45,2 | 45,3 | 36,2 | 36,4 |
| MIN FPS | 16,0 | 16,1 | 20,0 | 21,0 |
| MAX FPS | 61,0 | 61,0 | 60,0 | 59,0 |
| Game Overs | 0 | 0 | 0 | 0 |
| Seed | 123 | 123 | 4242 | 4242 |
| State Hash | `10A1CA66` | `10A1CA66` | `1B78125C` | `1B78125C` |

### Framezeit-Histogramme

| Abstand in MOS-Ticks | BASE W1 | NATIVE24 W1 | BASE W10 | NATIVE24 W10 |
|---:|---:|---:|---:|---:|
| 0 | 239 | 263 | 68 | 74 |
| 2 | 1.579 | 1.545 | 928 | 943 |
| 4 | 755 | 772 | 909 | 901 |
| 6 | 95 | 99 | 230 | 235 |
| 8 | 33 | 28 | 34 | 33 |
| 10 | 11 | 14 | 6 | 4 |
| 12 | 7 | 6 | 0 | 0 |
| 14 | 0 | 0 | 0 | 0 |
| 16+ | 0 | 0 | 0 | 0 |
| **Summe** | **2.719** | **2.727** | **2.175** | **2.190** |

Alle ungeraden Klassen sind null. Die Summen ergeben exakt die Framezahlen, die mit dem Abstand gewichteten Summen exakt die MOS-Ticks. Aus den Rohzählern folgen **+0,27 % in W1 und +0,69 % in W10** für die VDP-Übergaberate. Gemessen wird die Rückkehr aus dem Sendeaufruf, nicht der Scanout. Einzelmessungen erlauben keine statistisch abgesicherte Aussage über einen so kleinen Gewinn. Beide Hashes entsprechen in allen Läufen den erwarteten Werten.

## Console8: sechs Dateien

Aus [physics/](physics/) die beiden Spiele [ago-base.bin](physics/ago-base.bin) und [ago-n24.bin](physics/ago-n24.bin) sowie die vier `.txt`-Dateien ins Stammverzeichnis der SD-Karte kopieren. [SHA-256](physics/SHA256SUMS). Aus BASIC mit `*BYE` nach MOS. Jeweils **einen** Befehl ausführen:

| Startwelle | Seed | `ADL BASE` | `ADL NATIVE24` | `STATE HASH` |
|---:|---:|---|---|---|
| 1 | 123 | [`EXEC /basew1.txt`](physics/basew1.txt) | [`EXEC /n24w1.txt`](physics/n24w1.txt) | `10A1CA66` |
| 10 | 4242 | [`EXEC /basew10.txt`](physics/basew10.txt) | [`EXEC /n24w10.txt`](physics/n24w10.txt) | `1B78125C` |

Alle vier: ADL-Kollision, `-Oz`, Mode 129, 3.600 Spielticks, drei Leben, FULL/FAST, Sound aus. Die Kopfzeile enthält die Variante. Nach `DONE` die **ganze Seite** einschließlich Histogramm fotografieren, dann Esc. Erwartet: `SIM TICKS 3600`, `GAME OVERS 0`, Hash wie oben. Esc während der Messung bricht ab.

Die erwartete Differenz ist klein. Möglichst drei Paare je Welle in wechselnder Reihenfolge messen, auf demselben Gerät mit identischem Takt, MOS und VDP. Neben `MIN` und den Abständen ab acht MOS-Ticks die Rate aus den Rohzählern vergleichen: `Frames_N24 × MOS_BASE / (Frames_BASE × MOS_N24)`. Median und Spannweite der Paarquotienten angeben. Der 60-Hz-Scheduler kann bei gleicher Laufzeit mehr Frames zulassen. [Messverfahren, Zeitbasis und vier Stage-1-Fotos](BENCHMARK.md#console8-baseline--stage-1).

## Änderungen und Grenzen

Ausgangspunkt ist der lokal gesicherte Hardwarestand `fd6c816fd758589a032fdfadadbbc8f6f7ed7cff`. Der Standardbuild verwendet die neue Physik. BASE wird separat aus dem Commit gebaut. Die einzige Quelltextänderung an BASE ist die Beschriftung der Ergebnisseite von `ADL` zu `ADL BASE`.

AgonDev 0.23 nutzt im ADL-Modus `int` mit 24 Bit (−8.388.608…8.388.607), `int16_t` mit 16 Bit, `long` und `int32_t` mit 32 Bit. Ein Cast **nach** der Addition würde die breite Rechnung nicht verhindern. Deshalb werden die Operanden einschließlich der für andere Pfade weiterhin breiten Konstanten `Q`, `W`, `H` vor der Rechnung auf `int` gebracht.

* **Bewegung:** [`move()`](../src/main.c#L84-L98) addiert die vorzeichenbehaftete Geschwindigkeit zur normalisierten Q8-Position. Negative Summen werden beim Vergleich als `unsigned` größer als die Bildschirmspanne. Die Korrektur um genau eine Spanne verwendet das ursprüngliche Vorzeichen. Erst das normalisierte Ergebnis wird ohne Vorzeichenerweiterung im 32-Bit-Feld gespeichert. Selbst mit allen `int16_t`-Geschwindigkeiten liegen die Summen in `[-32.768,196.606]` bzw. `[-32.768,155.646]`. Beide Spannen sind größer als 32.768. Im Spiel erreicht der schnellste Schuss ±3.072, das Schiff ±1.024, die Asteroiden ±200, Partikel ±500, UFO-Schüsse ±1.280. Die beiden zusätzlichen Schritte ab der Schussmündung werden weiterhin einzeln gewrappt.
* **Wellen und Hyperspace:** `i ≤ 9`, also `(40 + i × 57) × 256 ≤ 141.568`. `i` ist unsigned und wird vor dem Produkt in `int` überführt. Die beiden Zufallskoordinaten erreichen 163.584 und 122.624. Die Reihenfolge der Zufallsaufrufe bleibt erhalten.
* **UFO:** [`update_ufo()`](../src/main.c#L120-L142) rechnet lokal vorzeichenbehaftet. Der X-Austritt von −1.088 bis 164.927 bleibt auch beim deaktivierten UFO im Zustand. Y liegt vor der Begrenzung zwischen 4.736 und 118.144; bei Überschreitung bleiben Grenzposition und Vorzeichenwechsel erhalten. Die Zielsuche subtrahiert zuerst die Q8-Werte und dividiert mit Vorzeichen durch 256 (Rundung gegen null). Erst danach gilt `|dot| ≤ (639 + 479) × 256 = 286.208`. Das Produkt mit ungekürzten Q8-Werten wäre zu groß. `INT_MIN` ersetzt die ungeeignete 32-Bit-Startmarke, `>` erhält die Wahl bei Gleichstand.
* **Beschleunigung und Dämpfung:** `dx/8` und `dy/8` ergeben höchstens ±32, vor dem Clamp also ±1.056. Bei der Dämpfung gilt `m+127 ≤ 1.151`. Der Compiler verwendet bereits `__sdivs` für die Beschleunigung bzw. `__sdivu` in `damp()`. Die 16-Bit-Geschwindigkeiten und diese Berechnungen bleiben erhalten. Bei der UFO-Erzeugung bewirkt `level` eine unsigned-Rechnung gleicher Breite; AgonDev übernimmt beim Speichern die unteren 16 Bit. Ein zusätzlicher signed-Cast ergab keinen Vorteil. Auch das gesonderte Kürzen der UFO-Start-Y-Rechnung änderte den kombinierten Code nicht.

Die [Bereichsanalyse](RANGES.md) und die Assertions in [hit.h](../include/hit.h) und `main.c` sichern die Voraussetzungen. `Body` bleibt 15 Bytes, X/Y an Offset 0/4, `Ship` 19 Bytes. ADL-Kern und Autopilot sind in beiden Builds objektgleich. Die portable C-Referenz und COMBO bleiben auswählbar. Kein neuer Assembler.

## Was der Compiler erzeugt

AgonDev eZ80-Clang 15.0.7, `-Oz`. Aus `ez80-none-elf-objdump -dr` und `ez80-none-elf-nm -S` der tatsächlich gelinkten `main.o`. Die Tabelle zählt **statische Aufrufstellen** mit `r_imm24 __l…`, keine dynamischen Aufrufe. `update()` und `update_ufo()` sind in `play_tick()` integriert.

| Funktion | Bytes BASE → NATIVE24 | 32-Bit-Stellen | Entfallene Helfer |
|---|---:|---:|---|
| `move` | 278 → 162 | 8 → 0 | 4 `__ladd`, 2 `__lcmpzero`, 2 `__lcmpu` |
| `play_tick` | 4.467 → 4.277 | 20 → 0 | 4 `__ladd`, 2 `__lsub`, 3 `__lcmps`, 2 `__lcmpu`, 2 `__ldivs`, 2 `__lmulu`, 4 `__lshl`, 1 `__lshrs` |
| `wave` | 169 → 165 | 2 → 0 | 1 `__ladd`, 1 `__lmulu` |

Beispiel X-Achse: BASE erweitert die Geschwindigkeit, lädt zusätzlich das vierte Positionsbyte und ruft `__ladd`. NATIVE24 lädt `de,(iy+0)` und `bc,(iy+8)`, erweitert die Geschwindigkeit aus 16 Bit und addiert mit `add hl,de`. Die Korrektur verwendet u. a. `sbc hl,bc`, `jr nc` und `add iy,de`. Das obere Positionsbyte wird mit null geschrieben. Zwei bedingte `__setflag`-Stellen bleiben in `move()`. In `play_tick()` treten unter anderem zwei `__idivs` und zwei zusätzliche `__imulu` an die Stelle der breiten UFO-Rechnung.

Isolierte Gegenproben mit identischem Aufrufer im CPU-Modell:

* `move()` ohne Wrap: 468 Zyklen in BASE, 388 mit zwei gleichzeitigen signed-Zwischenwerten, 322 mit unsigned-Bereichstest und Nullerweiterung, **249** bei nacheinander bearbeiteten Achsen. Der letzte Schritt vermeidet lokale Stackablagen (`__frameset0`).
* Nur UFO-Bewegung geändert: bei einem aktiven UFO ohne Schuss 12.281 → 12.090 Zyklen für einen kontrollierten Tick, beim Austritt 10.939 → 10.753. Nur Zielsuche geändert: bei einem kleinen feuernden UFO 69.047 → 46.751. Nur Hyperspace geändert: Rückkehrtick 24.109 → 24.011. Nur Wellenaufbau geändert: Aufruf mit zehn Asteroiden 32.953 → 31.156. Diese Einzelproben sind nicht additiv.

Im gesamten `main.o` sinkt die Zahl der breiten Stellen von 75 auf 47. Davon verbleiben 22 in `main` (u. a. Zeitmessung und Menüs), 14 in `render`, vier in `enter` für den Titel, drei in `award` und vier im neuen Hashhelfer statt vorher zwei. Die 65 Stellen in `autopilot.o` sind separat. Breite Runtime-Funktionen bleiben also weiterhin verlinkt.

## Modellzyklen und Zustandsvergleich

[CEmu-Profil](STATUS.md#5-ausführung-im-cpu-modell) mit synthetischer Uhr, ein Spieltick und eine Bildübergabe je Schritt, jeweils 3.600. [`cpu_adapter.c`](cpu_adapter.c) zählt vom Einsprung in `play_tick()` bis zur Rückkehr einschließlich Autopilot, Kollisionen und Runtime. Die gesamte Messschleife reicht vom ersten bis zum letzten Uhrzugriff, einschließlich Rendercode und Zählern, vor der Hashberechnung. Keine reale MOS-/VDP-Wartezeit.

| Startwelle | Abschnitt | BASE | NATIVE24 | weniger Zyklen |
|---:|---|---:|---:|---:|
| 1 | `play_tick` | 331.139.753 | 318.718.034 | 3,75 % |
| 1 | Messschleife | 555.451.031 | 542.813.297 | 2,28 % |
| 10 | `play_tick` | 403.352.934 | 389.514.873 | 3,43 % |
| 10 | Messschleife | 650.549.326 | 636.495.250 | 2,16 % |

[`physics_test.py`](physics_test.py) vergleicht bei jeder Übergabe direkt die gesamten `.data`- und `.bss`-Abschnitte von `main.o` (12 + 5.336 Bytes, 47 Symbole mit gleichen Offsets) und den tatsächlich gesendeten Befehlspuffer. Die SHA-256-Werte der verketteten Abschnittsdaten sind in beiden Builds gleich:

```text
123 / W1    f392272c6a9116587b5d11bd028736cd10441bcc0af337e8d7e7fc045eb83538
4242 / W10  7a5b1ed76a957f070687867ce659228f5c41d4622f6f18d953ed980810f7e549
```

### Vergleichbarer Benchmark-Hash

Stage 1 verarbeitete Körper und Schiff als gepackte ADL-Speicherbereiche. [Stage 2](../src/main.c#L336-L367) serialisiert nach Messende dieselben **913 Bytes** feldweise direkt in FNV-1a, niederwertigstes Byte zuerst, unabhängig von Padding und Feldanordnung. Negative Werte gehen modulo 2ⁿ für die jeweilige Bitbreite ein. Positionen 4 Bytes, Geschwindigkeiten 2, Leben/Typ/Variante je 1; danach beim Schiff Winkel, Cooldown, Schub und Schild je 1. Alle Plätze einschließlich inaktiver Körper bleiben enthalten. Tickzähler, Leben, Welle, Masse, Timer und Pilot-Zahlen je 3 Bytes, PRNG 2, Punkte und Bonus je 4, Bool-/Statuswerte je 1. Reihenfolge und Multiplikator wie in Stage 1. Die unabhängige Python-Prüfung liest weiterhin das alte Speicherformat. Die beiden Hardware-Hashes und der Neustartfall `EE70E643` bleiben erhalten.

### Größe und RAM

| Bytes laut Datei bzw. Linker-Map | BASE | NATIVE24 | Differenz |
|---|---:|---:|---:|
| MOS-Binary | 42.727 | 43.146 | +419 |
| `.text` | 37.425 | 37.840 | +415 |
| `.rodata` | 4.523 | 4.527 | +4 |
| `.data` | 286 | 286 | 0 |
| `.bss` | 5.750 | 5.750 | 0 |
| Ladebild einschließlich BSS | 48.477 | 48.896 | +419 |

Die drei Physikfunktionen sparen zusammen 310 Bytes. Die explizite Serialisierung kostet Platz: Hashhelfer zusammen 79 → 448 Bytes, `main` mit eingebettetem Hashaufrufer 8.818 → 9.172 Bytes. Der Reportname ist vier Bytes länger. Die 6.036 Bytes veränderlicher statischer Daten sind gleich. Lokale Frame-Reservierung laut Prolog: `move` 8 → 0, `play_tick` 41 → 39, `wave` 6 → 9 Bytes. Das ist keine Messung des maximalen Stackbedarfs. Kein zusätzlicher Zustandspuffer.

## Reproduktion und Regressionen

Ab Projektstamm, mit Stage 1 (`fd6c816`) und Stage 2 (`66e08e1`) in der lokalen Historie, AgonDev 0.23 und der [Runtime-Quelle](GAME.md#5-reproduktion-ab-projektstamm). Seit Stage 3 prüft `physics` beide Neubauten gegen die archivierten Dateien.

```sh
make -C optimization physics
make -C optimization -j4 all test
make -C optimization -j4 cpu trace benchmark-test physics-test CEMU=/absoluter/pfad/zu/CEmu/core
ez80-none-elf-objdump -dr optimization/build/base-obj/main.o
ez80-none-elf-objdump -dr optimization/build/n24-obj/main.o
```

* BASE: SHA-256 des neu gebauten Originals vor dem Umbenennen der Kopfzeile identisch mit der 42.722-Byte-Hardwaredatei. NATIVE24: sauberer Neubau bytegleich mit dem Standardspiel von Stage 2. `make comparison` vergleicht die Kollisionsvarianten mit aktueller Physik und schreibt seit Stage 3 nach `optimization/build/game/`.
* Grenztests je Build: 5.625 Bewegungen gegen Python-Modulo, einschließlich `INT16_MIN/MAX`, beider Nähte und Ecken. `move` im Mittel 498,33 → 246,23 Modellzyklen (−50,59 % in diesem Testgitter). Alle 2.049 Dämpfungseingaben von −1.024 bis +1.024 und 30 erzwungene UFO-Situationen mit Austritt, Höhenbegrenzung und Zielsuche geprüft.
* [Reguläre Regressionen](STATUS.md#4-ausgeführte-regressionen): vier Hoststufen und ASan/UBSan mit je 30.361.448 Kollisionsfällen, vier eZ80-Laborläufe mit je 25.058 Paaren, Q8-Proben, 63 Prüfsummen und Messablauf. AgonDev-/CEdev-Codegen und CPU-CSV stimmen mit den archivierten Ergebnissen überein. Hosttests für Autopilot, Textformat und Optionen bestanden.
* Interaktive Traces über jeweils 1.200 Ticks in beiden Szenarien bei REF, COMBO und ADL gleich. [Benchmarktests](benchmark_test.py) prüfen zusätzlich unterschiedliche Framefolgen, ESC, Neustart, Timerüberlauf, Ergebnispaket, FPS, Histogramm und Highscore-Sperre.
* Fab Agon CLI 1.2.6: `setflag` Revision 003 mit 256 + 243 Fällen, HIT LAB auf Console8 und Quark MOS, alle vier neuen `EXEC`-Skripte mit angehängtem `--version` auf Console8 MOS 2.3.3 und Platform MOS 3.0.2. Der CLI-VDP ersetzt keine grafische Hardwaremessung.
* [`audit.py`](audit.py): dieselben 106 Runtime-Archivmitglieder in Ausgangsbuild, BASE, NATIVE24 und den C-Varianten. Lokaler MIT-`setflag`, keine ausgeschlossenen Objekte, kein `nanoprintf`. Keine neue Runtime-Abhängigkeit.

**Folgestand:** [Stage 3](RENDERER.md) beseitigt die 14 breiten Divisionsstellen im Renderer. Die dortigen BASE-Werte sind eigene Wiederholungen mit der Physik von Stage 2. Prognoserechnung und Körperlayout bleiben getrennte offene Fragen.
