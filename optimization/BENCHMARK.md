# AGONOIDS – Spielbenchmark 01 auf der Console8

[Status](STATUS.md) · [Dateien für die SD-Karte](game/) · [SHA-256](game/SHA256SUMS) · [Bisherige Diagnosefotos](GAME.md#fotos-der-live-diagnose)

**Stage 3 abgeschlossen:** [BASE/RENDER mit Console8-Zählern und Histogrammen](RENDERER.md#console8-ergebnisse) · [SD-Dateien](renderer/).

**Für den Physikvergleich BASE/NATIVE24** die [Stage-2-Anleitung](NATIVE24.md) und die sechs Dateien in [physics/](physics/) verwenden. Die Skripte unten vergleichen die Kollisionskerne. Die historischen Messwerte beziehen sich auf Commit `fd6c816`. Die Dateien unter `game/` im heutigen Baum enthalten bereits die Physik aus Stage 2.

## Direkt starten

1. Für den **exakten Stage-1-Stand** im Projektstamm `git archive fd6c816fd758589a032fdfadadbbc8f6f7ed7cff optimization/game | tar -x -C "$ZIEL"` in ein leeres Verzeichnis extrahieren. Dort in `optimization/game/` mit `sha256sum -c SHA256SUMS` prüfen. `ago-ref.bin`, `ago-adl.bin` und die vier Skripte **mit `b` am Anfang** ins Stammverzeichnis der SD-Karte kopieren. Die früheren Skripte ohne `b` starten die Live-Diagnose.
2. Aus BASIC mit `*BYE` nach MOS. Jeweils einen der folgenden Befehle ausführen. Die Skripte laden vor jedem Lauf die passende Datei. Alle vier verwenden `-Oz`, 3.600 Spielticks, drei Leben, FULL/FAST und keinen Sound.
3. Nach etwa einer Minute oder länger erscheint `DONE`. Die ganze Seite einschließlich Kopfzeile und Histogramm fotografieren. Sie bleibt bis **Esc** stehen. Esc während des Laufs bricht ohne Ergebnis ab.

| Startwelle | Seed | Referenz | ADL | Erwarteter `STATE HASH` |
|---:|---:|---|---|---|
| 1 | 123 | [`EXEC /bref1.txt`](game/bref1.txt) | [`EXEC /badl1.txt`](game/badl1.txt) | `10A1CA66` |
| 10 | 4242 | [`EXEC /bref10.txt`](game/bref10.txt) | [`EXEC /badl10.txt`](game/badl10.txt) | `1B78125C` |

Die Hashes aus dem CPU-Modell wurden für beide Varianten auf der Console8 bestätigt. Erwartet werden jeweils `SIM TICKS 3600` und `GAME OVERS 0`. **Frames und Laufzeit dürfen sich unterscheiden.** Bei abweichendem Hash zuerst Konfiguration und Binärdateien prüfen. Die acht [Live-Diagnosefotos](GAME.md#fotos-der-live-diagnose) stammen aus der vorherigen Messung.

Pro Fall möglichst drei Paare auf demselben Gerät messen, Reihenfolge REF/ADL, ADL/REF, REF/ADL. MOS, VDP, Takt, Laufnummer und Besonderheiten notieren. `AVG`, `MIN`, lange Frames und Gesamtdauer paarweise vergleichen; danach den Median der Paare bilden. Emulatorwerte separat führen. Für das Verhältnis der Übergaberaten genügen die ungerundeten Zähler: `(Frames_ADL · MOS_REF) / (Frames_REF · MOS_ADL)`.

## Console8-Baseline – Stage 1

Vier abgeschlossene Hardwareläufe vom 16.12.2026 mit `BENCHMARK 01`, Mode 129, `-Oz`, FULL/FAST, drei Leben, ohne Sound, UFO/Dämpfung/Hyperspace aktiv. Je ein Lauf pro Konfiguration, alle mit `DONE`, 59 vollständigen FPS-Fenstern und dem erwarteten Endzustand. Die zwei W10-Dateinamen sind vertauscht: Für die Zuordnung zählen **Kopfzeile, Startwelle und Seed im Bild**. Originale unverändert unter [pics/](pics/), Präfix `ChatGPT Image Dec 16, 2026, `.

| Messwert | REF W1 | ADL W1 | REF W10 | ADL W10 |
|---|---:|---:|---:|---:|
| Foto (Zeit und Suffix) | `03_44_25 PM_bref1.jpg` | `03_44_31 PM_badl1.jpg` | `03_44_43 PM_badl10.jpg` | `03_44_37 PM_bref10.jpg` |
| Seed | 123 | 123 | 4242 | 4242 |
| AVG FPS | 40,8 | 45,3 | 32,4 | 36,2 |
| MIN FPS | 5,8 | 14,0 | 13,7 | 21,0 |
| MAX FPS | 60,0 | 60,0 | 57,0 | 60,0 |
| Frames | 2.481 | 2.726 | 1.950 | 2.174 |
| MOS-Ticks | 7.290 | 7.208 | 7.204 | 7.204 |
| Simulationsticks | 3.600 | 3.600 | 3.600 | 3.600 |
| Game Overs | 0 | 0 | 0 | 0 |
| State Hash | `10A1CA66` | `10A1CA66` | `1B78125C` | `1B78125C` |

### Framezeit-Histogramme

Anzahl Frames pro Abstand in MOS-Ticks. Jede ungerade Klasse von 1 bis 15 war in allen vier Aufnahmen null.

| MOS-Ticks | REF W1 | ADL W1 | REF W10 | ADL W10 |
|---:|---:|---:|---:|---:|
| 0 | 204 | 243 | 53 | 67 |
| 2 | 1.359 | 1.581 | 660 | 916 |
| 4 | 722 | 754 | 878 | 934 |
| 6 | 110 | 100 | 272 | 215 |
| 8 | 42 | 31 | 69 | 37 |
| 10 | 9 | 12 | 14 | 5 |
| 12 | 7 | 4 | 4 | 0 |
| 14 | 8 | 1 | 0 | 0 |
| 16+ | 20 | 0 | 0 | 0 |
| **Summe** | **2.481** | **2.726** | **1.950** | **2.174** |

Alle vier Summen stimmen mit `FRAMES` überein. Ohne Überlaufklasse reproduziert die gewichtete Summe die exakten MOS-Ticks. Bei REF W1 entfallen auf die 20 Frames der Klasse `16+` zusammen 402 Ticks, also 82 mehr als bei der Klassenuntergrenze. Aus den ungerundeten Zählern ergibt sich für ADL **+11,13 % Übergaberate in W1 und +11,49 % in W10**. Abstände ab acht Ticks gingen von 86 auf 48 bzw. von 87 auf 42 zurück. Das sind Einzelmessungen. Die ADL-Kollision bleibt Standard und bildet die Basis des Physikvergleichs.

## Kommandozeile

```text
LOAD /ago-adl.bin
RUN . --benchmark=3600
```

Der Punkt bezeichnet die MOS-Standardadresse. `--benchmark=N` akzeptiert dezimal **1 bis 1.000.000**. Die Obergrenze hält die Framezähler und das Produkt `Frames · 1200` im jeweiligen Ganzzahlbereich. Ohne weitere Optionen gelten Seed 123, Welle 1, drei Leben, `--auto=full --auto-timing=fast --no-sound`. Explizite Optionen haben unabhängig von ihrer Position Vorrang. Beispiel mit Sound und anderem Profil:

```text
RUN . --seed=4242 --auto=fire --benchmark=3600 --start-wave=10 --auto-timing=slow --sound
```

`--auto=off` wird respektiert: Das Schiff erhält dann keine Steuerbefehle. Auch bei teilautomatischen Profilen bleiben manuelle Eingaben neutral. Nur Esc ist aktiv. Im Benchmark sind Live-Diagnose und Highscores auch bei `--diag` bzw. `--highscore` gesperrt. Weder `hs_load()` noch die Initialen- und Speicherpfade werden aufgerufen. `--no-ufo`, `--no-damping` und `--no-hyperspace` sind weiterhin möglich. Die Ergebnisseite nennt alle Einstellungen; `1` bedeutet ein, `0` aus.

## Was gemessen wird

* **Simulation:** [`run_benchmark()`](../src/main.c) startet direkt im Spiel. Der gemeinsame `play_tick()` führt die normale Autopilotentscheidung, Physik, Kollisionen und gegebenenfalls Sound aus. Wie im Spiel wird pro zwei MOS-Ticks ein Spielschritt fällig. Pro Frame werden höchstens acht Schritte nachgeholt, überschüssige Zeit wie bisher verworfen. Der letzte Block ist auf die noch fehlenden Schritte begrenzt. Es zählen ausschließlich ausgeführte Spielschritte.
* **GAME OVER:** Der Verlust des letzten Lebens zählt genau einmal. Vor dem nächsten Spielschritt startet `start_game(true)` mit denselben Optionen und demselben Seed. Die normale Menüwartezeit entfällt. Endet die Messung mit dem letzten Leben, bleibt dieser Endzustand erhalten. Zähler, Zeitfenster und Histogramm laufen über alle Runden weiter.
* **Bildausgabe:** Unverändertes `render()` mit Vektor-HUD und Double Buffering in Mode 129. Ein Aufruf von `mos_puts` pro Frame inklusive Swap. Kein Benchmarktext, keine zusätzlichen VDP-Abfragen und keine Momentaufnahmen während der Messung. `--sound` schaltet die regulären Audiobefehle zu.
* **Zeitgrenzen:** Start nach Initialisierung, Spielaufbau und der vorhandenen VDP-Synchronisation. Zeitstempel jeweils direkt nach Rückkehr aus `mos_puts`, einschließlich des letzten Spielszenenbildes. `MOS TICKS` ist die Differenz zwischen letztem Zeitstempel und Start. Unsigned 32-Bit-Differenzen funktionieren auch über einen Zählerüberlauf, solange die Messdauer unter 2³² MOS-Ticks liegt. Der letzte Swap kann noch im VDP ausstehen. Gemessen wird die **Übergaberate** an den VDP, nicht der physische Scanout.
* **Histogramm:** Zeit seit dem vorigen abgeschlossenen Sendeaufruf in MOS-Ticks; für das erste Bild seit Messbeginn. Wartezeit, Nachholschritte, Rendering und Übertragung gehen ein. `0` bis `15` sind Einzelklassen, `16+` fasst längere Abstände zusammen. `0` ist bei grober Zeitauflösung möglich. Die Summe aller 17 Häufigkeiten muss `FRAMES` entsprechen.

### Zeitbasis und FPS

Die [vorhandene Kalibrierung](../HANDOVER.md#empirical-performance-results) ergab in Mode 129 auf der Console8 etwa 50 Sekunden für 6.000 MOS-Ticks, also **120 Ticks/s**. Beim damaligen Emulator waren es etwa 53,9 Sekunden. Keine neue Frequenzmessung. Zur Nachkalibrierung ein langes bekanntes MOS-Intervall gegen eine unabhängige Uhr messen: `f = MOS-Ticks / Sekunden`. Auf einem Gerät mit anderer Frequenz gilt `FPS = Frames · f / MOS-Ticks`. Die Console8-Anzeige enthält den Faktor 120 bereits.

[`benchmark_frame()`](../src/benchmark.c) schließt ein Fenster nach dem ersten Frame mit mindestens 120 verstrichenen MOS-Ticks. Das nächste Fenster beginnt genau an dieser Grenze, ohne Überschneidung. Der Nenner ist die tatsächliche Dauer einschließlich einer möglichen Überschreitung.

* `AVG`: alle Frames des Laufs geteilt durch die gesamte Dauer, einschließlich des Restfensters.
* `MIN` / `MAX`: kleinste und größte Rate der vollständigen Fenster. `FULL WINDOWS` nennt deren Zahl. Ein kürzeres Restfenster beeinflusst die Extremwerte nicht. Gibt es kein vollständiges Fenster, erscheint `SHORT RUN` und beide Werte entsprechen `AVG`.
* Alle Anzeigen: `Zehntel-FPS = floor(Frames · 1200 / MOS-Ticks)`. Ausgabe mit einer Nachkommastelle, ohne Gleitkomma.

Die Simulation ist auf nominell 60 Schritte/s getaktet. 3.600 Ticks können deshalb in beiden Varianten ungefähr gleich lange dauern. Mehr gerenderte Bilder bei gleicher Simulationsarbeit und weniger lange Frameabstände sind dann aussagekräftiger als die Gesamtdauer allein.

### Endzustand und Aufwand

Erst **nach** dem letzten Zeitstempel berechnet `state_hash()` einmal FNV-1a mit 32 Bit (Start `0x811C9DC5`, Multiplikator `16777619`, modulo 2³²). Enthalten sind Tick- und GAME-OVER-Zahl, PRNG, Punkte, Bonus, Leben, Welle, Masse, End- und Hyperspace-Zustand, Spielerschiff, alle Körperarrays einschließlich inaktiver Plätze, UFO-Timer und Autopilotfelder. Reihenfolge siehe [Quelltext](../src/main.c), Byteformat AgonDev ADL Little Endian. Uhr, Framezahl, Rendering, Audio und Codeadressen gehen nicht ein. Der Hash dient dem Endzustandsvergleich; der separate Spiel-Trace prüft auch Zwischenzustände.

Eine erste Schleife mit `*p++` las im erzeugten AgonDev-0.23-Code bei `-Oz` um ein Byte versetzt: `inc hl` vor `ld c,(hl)`. Dadurch wurde etwa nach dem Tickzähler ein Byte der Framezahl erfasst. Die indizierte Fassung `p[i]` in Stage 1 wurde gegen eine unabhängige Python-Auswertung der verlinkten Speicherbereiche und unterschiedliche Framefolgen geprüft. Seit Stage 2 entsteht die gleiche Bytefolge durch [explizite Serialisierung](NATIVE24.md#vergleichbarer-benchmark-hash).

Im Messpfad fallen pro Frame eine zusätzliche Zeitabfrage, Zähler, eine Histogrammaktualisierung und ein Fenstervergleich an. Eine Ganzzahldivision zur FPS-Berechnung erfolgt nur am Fensterende. Es gibt keinen Verlaufspuffer. Im [CPU-Modell](STATUS.md#5-ausführung-im-cpu-modell) kostete der isolierte Aufruf von `benchmark_frame()` bei festen Abständen von 2, 4, 10 und 16 MOS-Ticks in je 120 Aufrufen regulär 452–454 Modellzyklen, mit Fensterabschluss bis zu 1.661. Das schließt die Uhrabfrage, den Aufrufer und reale MOS-/VDP-Wartezeiten nicht ein. Der Benchmark überspringt dafür die normale Abfrage von Steuerung und Umschalttasten. Weder ein konstanter Korrekturabzug noch eine direkte Gleichsetzung mit den alten `--diag`-Fotos wäre gerechtfertigt.

## Build und Prüfung

Ab Projektstamm mit AgonDev 0.23 und der [lokalen Runtime-Quelle](GAME.md#5-reproduktion-ab-projektstamm):

```sh
make comparison
make HIT=combo
make -C optimization -j4 all test
make -C optimization cpu trace benchmark-test CEMU=/absoluter/pfad/zu/CEmu/core
```

`make comparison` erzeugt beide Dateien mit identischem internem Programmnamen und ihre SHA-256-Werte seit Stage 3 unter `optimization/build/game/`. Die Skripte und [archivierten Prüfsummen](game/SHA256SUMS) liegen in `optimization/game/`. `make` baut ADL, `make HIT=ref` bzw. `make HIT=combo` die C-Versionen. Die Ergebniszeile übernimmt die Optimierungsstufe aus den Compilerflags. Stage 1 mit `-Oz`: REF 42.916 Bytes, ADL 42.722 Bytes, COMBO 42.790 Bytes. Ein sauberer Neubau reproduzierte beide damaligen A/B-Dateien bytegenau. Stage 2 mit nativer Physik: REF **43.331 Bytes**, ADL **43.146 Bytes**, COMBO **43.205 Bytes**.

### Testergebnisse vom 16.12.2026

* **Benchmark bestanden:** [`benchmark_test.py`](benchmark_test.py) startet die gelinkten Binaries mit den Skriptargumenten und liest die VDU-Ausgabe aus dem RAM. Pro Fall 3.600 Aufrufe von `play_tick()` für REF, ADL und COMBO. Die synthetische Uhr erzwingt bewusst 3.600 Frames bei REF und COMBO und 1.139 bei ADL (Folge 2, 4, 8, 2, 18, 6 MOS-Ticks). Identische Renderbefehle bei gemeinsamen Ticknummern, identische End-Hashes gemäß Tabelle. Diese Framezahlen sind **Testvorgaben, keine Hardwareleistung**.
* **Grenzfälle bestanden:** Eine einzelne Simulation, Abbruch nach drei Frames, Uhrüberlauf, Acht-Tick-Grenze, gekürzter Schlussblock, Intervalle, Histogramm, statische Seite mit einem Swap, kein Highscore-Zugriff. Mit Seed 123, Welle 10, einem Leben, OFF/SLOW und Sound trat bei 3.600 Ticks ein GAME OVER mit Neustart auf (`EE70E643`). CLI-Hostprüfung: Standardwerte, Optionsreihenfolge, Grenzwerte und ungültige Zahlen.
* **Ohne Benchmark:** Der [reguläre Trace](game_trace.py) stimmte für beide Szenarien über je 1.200 Ticks in allen drei Varianten überein. Beim direkten Vergleich mit dem ursprünglichen 0.2.0-Build waren auch alle 47 nach Symbolnamen zugeordneten veränderlichen Datenbereiche von `main.o` inklusive Renderpuffer und die übergebenen Befehlslängen tickgleich. Die Speicherreihenfolge einzelner Symbole hat sich geändert.
* **Regressionen bestanden:** Autopilot, Textformatierung, `setflag` Revision 003 mit 256 + 243 Fällen im Fab Agon CLI, je 30.361.448 Kollisionsfälle bei vier GCC-Stufen und mit ASan/UBSan, vier eZ80-Labortests inklusive Q8, Prüfsummen und Messablauf. [Testumfang](STATUS.md#4-ausgeführte-regressionen).
* **Runtime bestanden:** [`audit.py`](audit.py) fand im Original und in allen Varianten dieselben 106 Runtime-Archivmitglieder, lokalen `setflag`, keine ausgeschlossenen Objekte und kein `nanoprintf`. Keine neue Runtime-Abhängigkeit.
* **MOS-Start:** Vier `EXEC`-Skripte mit angehängtem `--version` im Fab Agon CLI 1.2.6 auf Console8 MOS 2.3.3 und Platform MOS 3.0.2 geprüft. Vier vollständige Console8-Ergebnisfotos belegen die Messung mit ausgeschaltetem Sound. Abbruch während der Messung und Soundabschaltung sind darin nicht abgebildet.
