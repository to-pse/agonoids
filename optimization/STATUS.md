# AGONOIDS 0.2.1 – Kollisionen und native Spielphysik

**Stage 2 abgeschlossen:** [Console8-Messwerte und Histogramme](NATIVE24.md#console8-ergebnisse) mit korrekten Hashes, +0,27 % bzw. +0,69 % Übergaberate in je einem Paar. Der Standardbuild kombiniert ADL-Kollisionen mit lokaler 24-Bit-Arithmetik. Die beiden Spiele und die vier MOS-Skripte liegen in [physics/](physics/).

**Stand: 16.12.2026 · Branch `optimization/0.2.1`.** Die Console8-Selbsttests und die beiden Messläufe sind abgeschlossen. Im Feldprofil war die ADL-Aufrufschleife bei `-Oz` **11,42×** schneller als die Referenz (CPU-Modell: **11,36×**), bei `-O2` **11,34×** (Modell: **11,25×**). [Alle 126 Messfelder und Vergleich mit dem Modell](HARDWARE.md).

**Stage 1 abgeschlossen:** [Vier Console8-Läufe über jeweils 3.600 Spielticks](BENCHMARK.md#console8-baseline--stage-1) mit korrekten Hashes und vollständigen Histogrammen. Die Übergaberate von ADL lag bei Startwelle 1 um 11,13 % und bei Startwelle 10 um 11,49 % über REF. ADL bleibt Standard. [Frühere Live-Diagnose](GAME.md#fotos-der-live-diagnose).

| Einstieg | Inhalt |
|---|---|
| [BENCHMARK.md](BENCHMARK.md) | Feste Tickzahl, Startskripte, Ergebnisfoto, Hash, Zeitbasis, Histogramm, Tests |
| [GAME.md](GAME.md) | Bisherige Live-Diagnose, Hardwarefotos, Integration, Trace-Vergleich und Lizenzprüfung |
| [CONSOLE8.md](CONSOLE8.md) | HIT LAB: Ablauf, Eingabeverteilungen, Kontrollen, Formeln, [Auswerteskript](measurements.py) |
| [CODEGEN.md](CODEGEN.md) | AgonDev und CEdev, Optimierungsstufen, LLVM-IR bis zur Runtime, Größen, Modellkosten und Feature-Vorschlag |
| [RANGES.md](RANGES.md) | Begründung der Kollisionssemantik, Grenzfälle, 24-Bit-Grenzen für Physik und Autopilot |
| [hit.c](hit.c) · [hit.h](../include/hit.h) · [hit_adl.asm](../src/hit_adl.asm) | Referenz, C-Alternativen, gemeinsame Annahmen und Produktions-ADL-Code |
| [lab.c](lab.c) · [vectors.py](vectors.py) · [main.c](main.c) | Regression, deterministische Testdaten und MOS-Messprogramm |
| [repro.c](repro.c) · [ISSUE.md](ISSUE.md) | Headerfreies Minimalbeispiel und **unveröffentlichter** englischer Issue-Entwurf |
| [results/](results/) | Compilerbefunde, CPU-Modell und separat benannte Console8-Messungen |

## 1. Ausgangszustand

Grundlage ist Version 0.2.0 (`3e9e8e968854905f44d5b5a6ca50c8e12a6d45d3`). Versionskennung beider Vergleichsprogramme: weiterhin `0.2.0`. Die folgenden Abschnitte dokumentieren das eigenständige HIT LAB; die Spielintegration ist in [GAME.md](GAME.md) beschrieben.

## 2. Bereitgestellte MOS-Programme

| Datei | Kerne | Bytes |
|---|---|---:|
| [hit-Oz.bin](bin/hit-Oz.bin) | `-Oz` | 47.128 |
| [hit-Os.bin](bin/hit-Os.bin) | `-Os` | 47.128 |
| [hit-O2.bin](bin/hit-O2.bin) | `-O2` | 47.163 |
| [hit-O3.bin](bin/hit-O3.bin) | `-O3` | 47.189 |

[SHA-256-Prüfsummen](bin/SHA256SUMS) geprüft. Ein Neubau in einem frischen Verzeichnis ohne `build/` lieferte dieselben vier Prüfsummen und identische AgonDev-CSV-Dateien. MOS-Header, ADL, Ladeadresse `0x040000`. Alle Programme enthalten alle Varianten und denselben Messaufbau. Die Größe des gesamten Testprogramms einschließlich Tabellen ist **keine** Schätzung einer Größenänderung am Spiel.

## 3. Nachgewiesene Befunde

* **Compiler:** Installiertes AgonDev 0.23, eZ80-Clang 15.0.7. Bei allen vier Stufen enthält `hit_ref` zweimal `__lsub` und zweimal `__ldivs`. Die allgemeine signed-Division bleibt auch für `/2`, `/16`, `/1024` und die untersuchten signed-Breiten erhalten, je nach Breite über `__sdivs`, `__idivs` oder `__ldivs`. Unsigned `/256` wird optimiert; ein Shift kann weiterhin einen Helfer kosten. Alle 188 Symbol-/Stufenkombinationen: [codegen.csv](results/codegen.csv).
* **Zweiter Compiler:** CEdev-Clang 22.1.8 zeigt in den fünf Repro-Funktionen bei allen Stufen die gleichen Helfer wie AgonDev. [AgonDev-Aufrufe](results/agon-repro.csv) · [CEdev-Aufrufe](results/ce-repro.csv). Versionen, Kommandos und Belege in [CODEGEN.md](CODEGEN.md).
* **Semantik:** Die Referenz aus [src/main.c](../src/main.c#L101) ist bis auf Namen und externe Bindung identisch; der Build prüft den Quelltext. Für gültige Spielpositionen in Q8 und `0 ≤ r ≤ 50` gilt `abs(trunc(d/256)) = floor(abs(d)/256)`. Erst danach wird an der Kante gefaltet. Rohes signed `>>8`, getrenntes Kürzen der beiden Positionen und Wrap vor Division wären nicht äquivalent. [Beweis und Gegenbeispiele](RANGES.md).
* **24 Bit:** Für normalisierte Koordinaten, Bewegungen und heutige Prognosegrenzen reichen signed 24 Bit einschließlich der geprüften Zwischenwerte. Für Q8-Quadrate und bestehende 32-Bit-Minimum-Marken gilt das nicht. Die lokalen Varianten verkleinern `Body` nicht. Ein Layoutwechsel allein würde auf dem Ziel 124 Bytes in den statischen Körpern sparen.

## 4. Ausgeführte Regressionen

| Umgebung | Umfang und Ergebnis |
|---|---|
| GCC 14.2.0, `-Oz/-Os/-O2/-O3` | **PASS je Stufe:** 30.361.448 Kollisionsfälle, 3 × 128 Q8-Vektoren und alle 65.536 16-Bit-Eingabemuster |
| GCC `-O1`, ASan + UBSan | **PASS**, derselbe vollständige Hostlauf |
| CEmu-CPU, vier gelinkte MOS-Binaries | **PASS je Stufe:** `verify()` mit 25.058 Paaren und 3 × 128 Q8-Vektoren, einschließlich beider ADL-Routinen |
| Einzelaufrufe und Messschleifen in CEmu | **PASS je Stufe:** alle sieben Kollisionsspalten × sechs Profile × 128 Paare, alle 39 C-Skalarproben × 128 Werte, alle 63 Prüfsummen für je zwei Blöcke; ADL-Division zusätzlich mit 128 Werten und 2.560 Rest-/Randkombinationen |
| Messablauf in CEmu | **PASS je Stufe:** gelinktes `main()` in einer RAM-Kopie mit simulierter Uhr, Tastatur und Textausgabe, alle 63 vollständigen Felder ≥240 synthetische Ticks und `DONE`. Diese Uhr dient ausschließlich dem Ablauf-Test. |
| Fab Agon CLI 1.2.6 | **PASS:** Alle vier Programme unter Quark MOS 1.04 sowie `hit-Oz.bin` und `hit-O2.bin` unter Console8 MOS 2.3.3 Rainbow: Laden, Start, 25.058 Paare, Q8-Selbsttest, Esc und Rückkehr zum MOS-Prompt. |

Die Hosttests durchlaufen bei allen 51 Radien jede mögliche gerichtete Q8-Differenz auf jeder Achse, alle akzeptierten Pixel-Boxkoordinaten direkt und gefaltet, Kreisgrenzen und zusätzlich eine Million reproduzierbare Positionspaare. Das ist keine vollständige Enumeration aller zweidimensionalen Q8-Paare. `int` auf dem Host ist breiter als auf dem Ziel. Die eZ80-Tests prüfen die echte 24-Bit-Arithmetik und das ADL-Layout.

Der Vergleich verwendet die Referenz sowie unabhängig generierte Python-Erwartungen für die sechs Datensätze, beide Argumentreihenfolgen und die Skalarproben. Negative Reste, exakte Vielfache, Halbdistanzen, beide Nähte, Ecken, Tangenten und Extremwerte sind enthalten. Bei `raw` wird die absichtlich abweichende Abrundung geprüft. `cpu_adapter.c` kontrolliert zusätzlich Rückkehradresse, Stack und IX.

## 5. Ausführung im CPU-Modell

**Modellzyklen pro Funktionsaufruf**, Mittel über jeweils 128 Eingaben, auf ganze Zyklen gerundet. Gemessen vom Eintritt bis zur Rückkehr einschließlich Runtime-Aufrufen, ohne aufrufende Schleife. CEmu-Kern mit flachem Speicher, ein Zyklus pro gelesenem bzw. geschriebenem Byte einschließlich Instruktionsabruf, ohne zusätzliche Wartezeiten, Interrupts, DMA, MOS und VDP. Das sind weder Stoppuhrwerte noch eine Vorhersage der Bildrate.

| Stufe / Profil | ref | bias | early | native | combo | adl |
|---|---:|---:|---:|---:|---:|---:|
| `-Oz` field | 2.417 | 1.155 | 1.341 | 1.456 | 327 | 123 |
| `-Oz` mixed | 2.540 | 1.270 | 1.950 | 1.573 | 530 | 155 |
| `-Oz` xmiss | 2.413 | 1.147 | 1.237 | 1.447 | 304 | 118 |
| `-Oz` ymiss | 2.481 | 1.206 | 2.489 | 1.512 | 567 | 181 |
| `-Oz` close | 2.878 | 1.586 | 2.874 | 1.903 | 945 | 204 |
| `-Oz` seams | 2.843 | 1.577 | 2.840 | 1.892 | 940 | 237 |
| `-Os` field | 2.417 | 1.155 | 1.341 | 1.456 | 327 | 123 |
| `-O2` field | 2.393 | 1.114 | 1.356 | 1.426 | 309 | 123 |
| `-O3` field | 2.393 | 1.113 | 1.356 | 1.426 | 305 | 123 |

[cpu.csv](results/cpu.csv) enthält Minima, Mittelwerte und Maxima aller Stufen und Profile. `batch_256` sind die **Gesamtzyklen für 256 Aufrufe** über die echte Messschleife einschließlich Aufrufer, Laden der Daten und Prüfsumme. Leer bei nicht auf dem Messbildschirm enthaltenen Proben. Beispiel `-Oz`, `field`: 643.967 Zyklen für `ref`, 108.865 für `combo`, 56.697 für `adl`, 35.359 für `empty`. Somit beträgt der modellierte Bruttofaktor **5,92× bzw. 11,36×** inklusive Schleife, gegenüber **7,39× bzw. 19,60×** im isolierten Kern. Bei `close` bleiben brutto 2,85× bzw. 9,84×. Der [Vergleich mit den MOS-Zeiten](HARDWARE.md) verwendet die Bruttofaktoren.

**Statische Abschätzung:** Bei der strukturellen Obergrenze von 347 Aufrufen pro Tick ergeben sich bis zu 694 signed 32-Bit-Divisionen mit 22.208 Divisionsteilrunden. `early` vermeidet nur die zweite Division bei X-Ablehnung und bringt bei `ymiss` oder `close` kaum etwas. `combo` und `adl` vermeiden beide. Der Zeitanteil im tatsächlichen Spiel hängt von Paarzahl, Verteilung und übriger CPU-/VDP-Last ab.

## 6. Reproduktion

Im Projektstamm mit aktiviertem AgonDev 0.23, GNU Make, GCC mit ASan/UBSan und Python 3:

```sh
make -C optimization -j4 all test
cd optimization
python3 -B codegen.py --ce /pfad/zu/ez80-clang
diff -u results/codegen.csv build/codegen.csv
diff -u results/agon-repro.csv build/agon-repro.csv
diff -u results/ce-repro.csv build/ce-repro.csv
```

`make all` baut die Programme, schreibt `bin/SHA256SUMS` und erzeugt AgonDev-Assembler, IR, Maschinen-IR, Disassemblies und CSV unter `build/`. CEdev ist nur für den separaten Vergleich nötig. Die archivierten CSV-Dateien unter `results/` werden beim Neubau nicht überschrieben. Auf dem lokalen ARM64-Host liefen die x86-64-Werkzeuge über QEMU-User mit passendem Linux-Loader und Bibliotheken.

**Optional, CPU-Regression** ab `optimization/`: [CEmu](https://github.com/CE-Programming/CEmu/tree/b0277d17dedca1dc9b3674a06591f98da6f05913/core) bei Commit `b0277d17dedca1dc9b3674a06591f98da6f05913`. Nur die Core-Quellen, kein ROM erforderlich. Beispiel mit frischem temporärem Verzeichnis:

```sh
tmp=$(mktemp -d)
curl -fLsS https://codeload.github.com/CE-Programming/CEmu/tar.gz/b0277d17dedca1dc9b3674a06591f98da6f05913 \
  | tar xz -C "$tmp" --strip-components=1 --wildcards '*/core/*'
make cpu CEMU="$tmp/core"
diff -u results/cpu.csv build/cpu.csv
```

**Optional, MOS-Starttest** ab `optimization/`: [Fab Agon Emulator 1.2.6](https://github.com/tomm/fab-agon-emulator/releases/tag/1.2.6), `agon-cli-emulator` aus dem Debian-13-Archiv. Das Skript setzt eine temporäre SD-Karte auf, lädt die jeweilige unveränderte Datei als `/lab.bin` und sendet nach `PASS` Esc.

```sh
fab=/pfad/zum/entpackten/fab-agon-emulator
python3 -B cli.py --autoexec --emu "$fab/agon-cli-emulator -u --mos $fab/firmware/mos_console8.bin" bin/hit-Oz.bin bin/hit-O2.bin
python3 -B cli.py --emu "$fab/agon-cli-emulator -u --mos $fab/firmware/mos_quark.bin" bin/hit-*.bin
```

Mit Console8 MOS 2.3.3 Rainbow funktionierte der Start über `autoexec.txt`; die frühe Tastatureingabe direkt nach dem Boot erreichte hier kein `RUN`. Quark MOS 1.04 akzeptiert die Eingabe per CLI. Der vereinfachte VDP meldet unbekannte Grafikpakete, u. a. für den Swap. `-u` hebt die Taktbegrenzung auf. Diese Tests bewerten ausschließlich Programmstart und Selbsttest. Für echte Zeitvergleiche [die grafische Variante verwenden](CONSOLE8.md).

## 7. Integrationsentscheidung

Die Hardwarevorteile des ADL-Kerns zeigen sich in allen sechs Profilen und im [Spielbenchmark](BENCHMARK.md#console8-baseline--stage-1). Deshalb ist ADL auf AgonDev der Standard, `HIT=ref` die unveränderte Referenz und `HIT=combo` die C-Alternative. Der Compiler-Issue-Entwurf ist weiterhin lokal.
