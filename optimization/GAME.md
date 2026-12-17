# AGONOIDS 0.2.1 – Spielvergleich auf der Console8

[Status](STATUS.md) · [Hardwaremessungen des Kollisionskerns](HARDWARE.md) · [Spiele und Startskripte](game/) · [Prüfsummen](game/SHA256SUMS)

## 1. Bisheriger A/B-Test mit Live-Diagnose

**Für neue Vergleichsläufe den [Benchmark über 3.600 Ticks](BENCHMARK.md) verwenden.** Die folgenden vier älteren Skripte ohne Präfix `b` starten weiterhin den normalen Endlosmodus mit Diagnose. Die beiden `.bin`-Dateien und diese vier `.txt`-Dateien aus `optimization/game/` ins Stammverzeichnis der SD-Karte kopieren. Beide Spiele melden die Version `0.2.0`; zur Zuordnung **Dateiname und Laufnummer** notieren. Aus BASIC mit `*BYE` nach MOS.

| Fall | Referenz A | ADL B | Seed | Startwelle |
|---|---|---|---:|---:|
| Normaler Einstieg | `EXEC /ref1.txt` | `EXEC /adl1.txt` | 123 | 1 |
| Höhere Anfangslast | `EXEC /ref10.txt` | `EXEC /adl10.txt` | 4242 | 10 |

Jeweils **einen** Befehl ausführen, nach dem Messfenster mit Esc zu MOS zurückkehren. Die Skripte laden das jeweilige Spiel vor jedem Lauf neu. Bei manueller Eingabe z. B. für den zweiten Fall:

```text
LOAD /ago-ref.bin
RUN . --auto=full --auto-timing=fast --diag --no-sound --seed=4242 --start-wave=10 --lives=3
```

```text
LOAD /ago-adl.bin
RUN . --auto=full --auto-timing=fast --diag --no-sound --seed=4242 --start-wave=10 --lives=3
```

Der Punkt hinter `RUN` steht für die Standardadresse `0x040000`. Ohne diesen Platzhalter kann MOS die erste Option als Adresse behandeln. Beide Läufe müssen direkt in `PLAY` starten und nach dem ersten Messintervall `AUTO FULL/FAST` anzeigen. Die Schalter für Seed, Welle und Leben sperren die Highscore-Speicherung. Sound ist für den Zeitvergleich aus; UFO, Dämpfung und Hyperspace bleiben in der Voreinstellung aktiv.

### Protokoll

1. Console8, MOS-/VDP-Version, CPU-Takt und Aufnahmeverfahren notieren. Möglichst Video ab Start aufnehmen. Beide Varianten auf derselben Konsole in Mode 129 ausführen. Keine Steuer- oder Umschalttasten während des Laufs.
2. Pro Fall zunächst A und B, dann mit umgekehrter Reihenfolge B und A messen. Für eine dritte Wiederholung nochmals A und B. Je Lauf ab erstem sichtbaren Spielfeld **60 Sekunden** beobachten. Bei `GAME OVER` Zeitpunkt und Punktestand notieren. Der automatische Neustart verwendet wieder denselben Seed; die Diagnose wird dabei zurückgesetzt. Getrennte Runden separat auswerten.
3. Die Diagnose aktualisiert sich etwa alle 120 MOS-Ticks. Je Intervall `FPS`, `MIN`, `A/S/P/U/E`, `TXMAX`, Welle und Score erfassen. Bei unveränderter Anzeige ist ein Foto allein kein Zeitverlauf. Mindestens den ersten vollständigen Abschnitt bis 20 Sekunden oder bis zum früheren Rundenende vergleichen; längere Abschnitte mit UFO-Aktivität markieren. Als kompakte Rückmeldung genügen Video oder Zeitpunkte mit Diagnose und den beobachteten Einbrüchen.
4. Pro Lauf Median der Intervall-FPS und schlechtestes Intervall ermitteln, pro Fall die gepaarten Laufwerte vergleichen. `MIN` ist das bisherige Minimum seit dem letzten Diagnosereset; die `MIN`-Spalte nicht über alle Bilder mitteln. `A/S/P/U/E` zählen aktive Asteroiden, Spielerschüsse, Partikel, UFO und Feindschüsse zum Ablesezeitpunkt. `TXMAX` ist das Maximum der pro Bild gesendeten Spielbefehlsbytes im Intervall, einschließlich Swap, ohne Diagnose und Audio. Bei Einbrüchen Spielereignisse mit ähnlichen Objektzahlen und `TXMAX` vergleichen.
5. `FPS` misst die geschätzte Übergaberate an den VDP, nicht den Monitor-Scanout. Bei einer Begrenzung auf etwa 60 FPS kann zusätzliche CPU-Reserve ohne sichtbaren FPS-Gewinn bleiben. Gleicher Seed garantiert die gleiche Simulation bei gleichen Eingaben und **gleicher Ticknummer**. Unterschiedliche Auslastung, mehrere Ticks pro Frame und das bestehende Limit von acht Nachhol-Ticks können Positionen zur gleichen Wandzeit verschieben.

Beispiel für eine leere Protokollzeile:

```text
Gerät,MOS,VDP,Datei,Seed,Startwelle,Lauf,Runde,Sekunde,FPS,MIN,A,S,P,U,E,TXMAX,Welle,Score,Notiz
```

### Fotos der Live-Diagnose

Acht Console8-Aufnahmen vom 16.12.2026 aus [pics/](pics/), vor Einführung von `--benchmark`. Dateinamen beginnen mit `ChatGPT Image Dec 16, 2026, `; Zuordnung nach Suffix. Jeweils **ein sichtbares Diagnoseintervall** und das bis dahin erreichte Minimum. Die Dateinamen belegen keine Ticknummern oder unabhängigen Wiederholungen.

| Dateiende | FPS | MIN | A | S | P | U | E | TXMAX |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `03_14_18 PM_ref1.jpg` | 24,5 | 22,2 | 9 | 3 | 6 | 0 | 0 | 529 |
| `03_14_25 PM_ref1.jpg` | 12,0 | 12,0 | 14 | 0 | 10 | 1 | 0 | 553 |
| `03_14_30 PM_adl1.jpg` | 39,0 | 28,5 | 4 | 1 | 0 | 0 | 0 | 409 |
| `03_14_34 PM_adl1.jpg` | 29,0 | 28,5 | 12 | 2 | 10 | 0 | 0 | 541 |
| `03_15_35 PM_ref10.jpg` | 51,0 | 16,7 | 1 | 2 | 6 | 0 | 0 | 337 |
| `03_15_42 PM_ref10.jpg` | 13,0 | 12,0 | 15 | 1 | 12 | 0 | 0 | 553 |
| `03_15_48 PM_adl10.jpg` | 24,0 | 16,7 | 15 | 1 | 12 | 0 | 0 | 565 |
| `03_15_55 PM_adl10.jpg` | 25,7 | 12,0 | 12 | 0 | 0 | 0 | 0 | 361 |

Die beiden Bilder mit 15 Asteroiden, einem Schuss und 12 Partikeln zeigen 13,0 FPS für REF und 24,0 für ADL. Selbst hier unterscheiden sich `TXMAX` und möglicherweise die Last im vorherigen Intervall. Bei Startwelle 10 ist das niedrigste abgebildete `MIN` für beide Varianten 12,0. Aus den Momentaufnahmen lässt sich kein belastbarer Gesamtfaktor ableiten. Die neue Messung vergleicht dieselbe Anzahl Spielschritte und zeigt den Endzustands-Hash.

### Zusätzlich auf Hardware prüfen

* In beiden Fassungen gleiche Trefferfolge, Punkte, Fragmentierung, Schildende, Kollisionen mit UFO und Feindschüssen, Verlust von Leben und Neustart vergleichen. Bei Abweichung Seed, Welle, Bild vor und nach dem Ereignis sichern.
* Mit `LOAD /ago-adl.bin` und `RUN` auch den manuellen Betrieb mit Sound prüfen: Kollisionen über X-/Y-Kante und Ecke, Schüsse kurz vor dem Wrap, Hyperspace, Wiedereintritt, Steuerung, Esc und Rückkehr zu MOS. Vollständige [manuelle Checkliste](../tests/README.md) einschließlich beider Joysticks, Tastatur, Highscores und Diagnose auf Gerät bzw. grafischem Emulator.
* Die Fotos von HIT LAB belegen die isolierten Kerne. Die [vier Benchmarkseiten](BENCHMARK.md#console8-baseline--stage-1) belegen das vollständige Spiel mit Autopilot. Die manuelle Spielregression ist separat zu prüfen.
* Im grafischen Fab Agon Emulator dieselben Skripte und Messfenster mit Standardtakt verwenden. Emulator-, MOS- und VDP-Version festhalten. Die Ergebnisse wegen der abweichenden Zeitbasis getrennt von der Console8 auswerten.

## 2. Implementierung

Basis `autopilot` bei `3e9e8e968854905f44d5b5a6ca50c8e12a6d45d3`, lokaler Branch `optimization/0.2.1`. AgonDev 0.23 mit dem bisherigen `-Oz`, ADL. Die nachfolgenden Größen und Modellwerte dokumentieren den **Integrationsstand vor dem Benchmark**. Die [Spiel-Binaries](game/) enthalten bereits `--benchmark` und die Physik von Stage 2. [Stage-1-Dateien reproduzieren](BENCHMARK.md#direkt-starten) · [Alle Stufen](STATUS.md).

| Variante | Auswahl | Spielgröße | Kern |
|---|---|---:|---:|
| Referenz | `HIT=ref` | 41.204 Bytes | 351 Bytes |
| ADL | Standard, `HIT=adl` | 40.885 Bytes | 174 Bytes |
| Kombiniertes C | `HIT=combo` | 41.076 Bytes | 223 Bytes |

Die damalige Referenz war bytegleich zum lokalen Neubau des Ausgangscommits. Der ADL-Build war bytegleich mit `bin/agonoids.bin`. Beide Vergleichsdateien wurden intern mit demselben Programmnamen `agonoids.bin` erstellt und danach kopiert. Ein Neubau aus einem frischen Verzeichnis reproduzierte beide SHA-256-Werte. Die Objektdateien werden in der bisherigen Reihenfolge gelinkt, unabhängig von der Dateisystemreihenfolge des AgonDev-`find`.

* [`src/main.c`](../src/main.c) enthält weiterhin die ursprüngliche statische Referenz. Die sieben Kollisionsstellen rufen im Standardbuild direkt `_hit_adl` auf. Die Auswahl erfolgt zur Übersetzungszeit. Die gesamte `.text`-Sektion ist 319 Bytes kleiner: 177 Bytes Differenz der Kerne und weitere 142 Bytes im vom Compiler erzeugten `_main`. `.rodata`, `.data` und `.bss` haben gleiche Größen.
* [`src/hit_adl.asm`](../src/hit_adl.asm) ist die gemeinsame Quelle für Produktion und HIT LAB. Nur das Labor ergänzt `s32_adl`. Der Neubau aller vier HIT-LAB-Dateien lieferte dieselben Prüfsummen wie vor der Integration.
* [`include/hit.h`](../include/hit.h) enthält die portable C-Alternative für mindestens 24-Bit-`int`, die bisherigen Radiusformeln und die statischen Prüfungen. `Body` bleibt bei 15 Bytes auf dem Ziel; `x` und `y` sind 32-Bit-Werte an Offset 0 und 4. Geprüft werden u. a. Little Endian, Byte-, `int`-, `long`- und Zeigerbreite, Q8, Weltgröße, Differenzen, Radien und Quadratgrenzen. Die Endpunkte der linearen Asteroidenformeln decken die Typen 0 bis 2 ab.
* Die Routine sichert IX, verwendet sechs lokale Stackbytes und erwartet nach dem gesicherten IX die Rückkehradresse, dann `a`, `b`, `r` an IX+6/+9/+12. Rückgabe ist 0 oder 1 in UHL. Die tatsächliche Parameterübergabe und Positionen zur Laufzeit lassen sich nicht allein mit C-Assertions belegen. Diese prüfen die eZ80-Tests und Spiel-Traces zusätzlich.
* Ausschließlich normalisierte Positionen und Radien 0…50. Der Betrag der gerichteten Differenz wird **vor** der toroidalen Faltung um die acht Nachkommabits gekürzt. Daher bleibt z. B. `−255 / 256 = 0`. Bei X-Ablehnung entfällt Y. Die drei `MLT` arbeiten nur auf Werten bis 50, Tangenten bleiben Treffer. [Äquivalenz und Grenzen](RANGES.md). Die Reihenfolge der Spielereignisse und der Autopilot sind unverändert.

## 3. Lokale Spielregression vor dem Benchmark

[`game_trace.py`](game_trace.py) startet das gelinkte `main()` in einer RAM-Kopie im CEmu-CPU-Modell. Die Optionen stammen aus den vier MOS-Skripten. Eingabe, Uhr, VDP-Schnittstelle und das Laden der Highscores sind simuliert. Pro Frame schreitet die virtuelle Uhr um zwei MOS-Ticks fort; es erfolgt genau ein Simulationsschritt. CLI-Parser, Autopilot, Spielmechanik und Erzeugung der Renderbefehle laufen als echter Zielcode.

Beim Eintritt in `mos_puts` werden je Tick die veränderlichen `.data`- und `.bss`-Daten von `main.o` einschließlich PRNG, Körpern, Autopilot-Zustand, Punkten, Diagnose und Renderpuffer gehasht sowie die übergebene Länge verglichen. **Alle 1.200 Zustandsvergleiche je Fall stimmten zwischen Referenz, ADL und kombiniertem C überein.** Die Argumentprüfung an den insgesamt 40.266 ADL-Aufrufen fand keine unnormalisierten Koordinaten oder ungültigen Radien.

| Seed / Welle | ADL-Aufrufe | Modellzyklen ref | Modellzyklen ADL | Modellzyklen combo | Einsparung ADL |
|---|---:|---:|---:|---:|---:|
| 123 / 1 | 14.969 | 194.864.258 | 160.866.429 | 163.817.103 | 17,45 % |
| 4242 / 10 | 25.297 | 303.041.470 | 245.455.845 | 250.580.307 | 19,00 % |

Zeitfenster: erster bis letzter `mos_puts`-Eintritt, also 1.199 Abstände über 1.200 geprüfte Frames. Das CPU-Modell hat keine echten Wartezeiten für VDP, Eingabe oder Massenspeicher. Die Prozente sind CPU-Modellwerte für diese zwei Ausschnitte; aus ihnen folgt keine entsprechende FPS-Zunahme auf Hardware.

Trace-SHA-256 über die Folge der Zustandsdigests und dreibytebreiten Befehlslängen, jeweils für alle drei Varianten:

```text
123/1    db5e8071060c333113b8ddf7228aaa9629c5fe8776adc895831e36ee6d560950
4242/10  cddc041bed0d4ab3b02e4cd51a5a2534fdea444b66ff3eecb1c93babd24e4d81
```

## 4. Weitere Tests und Runtime-Lizenzprüfung

* **PASS:** Hosttests für Autopilot und Textformatierung. Vollständige Kollisionsregression bei `-Oz`, `-Os`, `-O2`, `-O3` und zusätzlich mit ASan/UBSan, je 30.361.448 Fälle. Vier eZ80-Selbsttests, Einzelproben, Batch-Prüfsummen und synthetischer Messablauf bis `DONE` bestanden. [Testumfang](STATUS.md#4-ausgeführte-regressionen).
* **PASS:** `setflag` Revision 003, 256 Flag-/Registerproben plus 243 Vergleichsfälle im Fab Agon CLI 1.2.6 mit Console8 MOS 2.3.3. Quell- und Objektdatei identisch mit der Spielversion. Erneute HIT-LAB-Starttests: `-Oz/-O2` auf Console8 MOS 2.3.3, `-Os/-O3` auf Quark MOS 1.04.
* **PASS:** Beide Spiele mit `RUN .` und A/B-Optionen plus `--version` sowie mit `--help` im CLI-Emulator auf Console8 MOS 2.3.3 und Platform MOS 3.0.2. Auf 3.0.2 wurden auch die vier `EXEC`-Skripte mit angehängtem `--version` geprüft. Der vereinfachte CLI-VDP beantwortet die synchrone Pixelabfrage des Spiels nicht; für den vollständigen Spielablauf wurde das oben beschriebene CPU-Modell verwendet.
* **PASS:** [`audit.py`](audit.py) prüft wie die Runtime-Prüfung in `scripts/release.sh` den Installationspfad, die vier Lizenzdateien, den Tag `v0.23` (`6d22823679b8d0efadc62e47b75fa669fd8ace0b`) und die Maps. 59 markierte Quelldateien gemäß bestehender Zilog-Suche. Für Ausgangsbuild, Referenz, ADL und C-Alternative **dieselben 106 Runtime-Archivmitglieder**; kein Treffer aus der Ausschlussliste, kein `nanoprintf.o`, kein `libagon.a(setflag.o)`. Der lokale MIT-Helfer ist eingebunden. Der ADL-Kollisionskern trägt GPL-3.0-or-later. Die Map-Prüfung ist keine vollständige Herkunftsprüfung. [Lizenzhinweise](../THIRD-PARTY-NOTICES.md).

## 5. Reproduktion ab Projektstamm

AgonDev 0.23 aktivieren. Für die Runtime-Prüfung wird der AgonDev-Quellbaum in `../agondev-license-review` oder unter `AGONDEV_SOURCE` benötigt. Für CEmu siehe [CPU-Setup](STATUS.md#6-reproduktion).

```sh
make
make comparison
make HIT=combo
make -C optimization -j4 all test
make -C optimization cpu trace CEMU=/absoluter/pfad/zu/CEmu/core
cc -std=c11 -O2 tests/autopilot-test.c src/autopilot.c -o optimization/build/autopilot-test
optimization/build/autopilot-test
cc -std=c11 -O2 tests/textformat-test.c src/textformat.c -o optimization/build/textformat-test
optimization/build/textformat-test
./tests/setflag/build.sh
python3 -B optimization/audit.py optimization/build/ref/agonoids.map bin/agonoids.map bin/ago-combo.map
```

`make comparison` schreibt seit Stage 3 nach `optimization/build/game/`, Maps und getrennte Objektverzeichnisse nach `optimization/build/`. `make HIT=ref` und `make HIT=combo` sind auch einzeln verfügbar; diese Varianten tragen im Header ihren eigenen Dateinamen. `tests/setflag/build.sh` baut das eigenständige Testprogramm; [Ausführung auf dem Ziel](../tests/setflag/README.md). Für den archivierten A/B-Vergleich die oben verlinkten Dateien aus `game/` verwenden.
