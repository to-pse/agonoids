# Messanleitung: Console8 und Fab Agon Emulator

[Status](STATUS.md) · [Console8-Messwerte und CPU-Modell](HARDWARE.md) · [Binärdateien](bin/) · [Prüfsummen](bin/SHA256SUMS)

Für `-Oz` und `-O2` liegt je ein vollständiger HIT-LAB-Lauf auf der Console8 vor. Die folgenden Schritte dienen der Wiederholung des Mikrobenchmarks. Für die Messung der Spiel-FPS siehe [A/B-Test mit Autopilot](BENCHMARK.md).

## Ein Durchlauf

1. Die vier Dateien `hit-Oz.bin`, `hit-Os.bin`, `hit-O2.bin`, `hit-O3.bin` aus `optimization/bin/` ins Stammverzeichnis der SD-Karte kopieren. Das **O ist ein Buchstabe**. Optional vor dem Kopieren im Verzeichnis `optimization/bin/` mit `sha256sum -c SHA256SUMS` prüfen. Nur die jeweilige `.bin` ist zum Start erforderlich, ohne Spiel oder zusätzliche Daten.
2. SD-Karte sicher auswerfen, Console8 starten. Aus BASIC mit `*BYE` nach MOS. Für den ersten Lauf:

   ```text
   LOAD /hit-Oz.bin
   RUN
   ```

3. Die Kopfzeile muss `AGONOIDS  HIT LAB  01  -Oz` und `MODE 129` zeigen. `Checking all kernels ...` abwarten. Der Selbsttest läuft vor jeder Messung und prüft auch den ADL-Code. Erwartet:

   ```text
   PASS hits=25058  Q8=3x128  incl. ADL
   ```

   `hits` ist die Zahl geprüfter **Paare**, nicht die Zahl positiver Kollisionen. Bei `FAIL` bitte den ganzen Bildschirm mit Index und Kernel fotografieren. Die Messung ist dann gesperrt. Mit Leertaste oder Esc zurück zu MOS.
4. Bei `PASS` **einmal Leertaste drücken und loslassen**. Bis `DONE` keine Taste drücken. Zeilen erscheinen nach jeweils sieben Messungen. Für 63 Zellen mit mindestens 240 Ticks sind es mindestens 15.120 Ticks plus Probeläufe und Selbsttest. Bei angenommenen 120 Ticks/s sind das gut zwei Minuten **allein für die gültigen Intervalle**. Mehrere Minuten pro Datei einplanen. Zum Abbruch Esc bis zum nächsten Intervallwechsel halten.
5. Bei `DONE. Photo please.` den ganzen Bildschirm einschließlich Kopfzeile und der drei unteren Zeilen fotografieren. Die Tabelle bleibt stehen. Leertaste oder Esc kehrt in Modus 0 zu MOS zurück. Das Programm schreibt keine Messdatei auf die SD-Karte.
6. Jeweils neu laden und starten:

   ```text
   LOAD /hit-Os.bin
   RUN
   ```
   ```text
   LOAD /hit-O2.bin
   RUN
   ```
   ```text
   LOAD /hit-O3.bin
   RUN
   ```

Für einen ersten Vergleich reicht ein Foto pro Datei. Für belastbare Ergebnisse möglichst drei vollständige Durchgänge je Stufe, Reihenfolge beim zweiten Durchgang umkehren. Gerät, MOS, VDP, CPU-Takt bzw. Taktänderungen, Laufnummer und Auffälligkeiten mitgeben. Werden nur zwei Läufe möglich, sind `-Oz` und `-O2` besonders interessant. Die Spielgeschwindigkeit wird hier nicht gemessen.

## Was steht auf dem Bildschirm?

Jede Zelle zeigt **MOS-Ticks / Anzahl 128er-Blöcke**, rechts immer fünf Ziffern mit führenden Nullen. Die Felder stehen dicht beieinander. Die Blockzahl ist für jede Zelle individuell. Kleinere Tickzahlen allein bedeuten daher nicht schnelleren Code.

| Obere Tabelle | Bedeutung |
|---|---|
| `empty` | gleicher Aufruf mit zwei Zeigern und Radius, liefert immer 0 |
| `ref` | Original mit zwei signed 32-Bit-Divisionen |
| `bias` | dieselben Differenzen mit Rundungskorrektur vor `>>8` |
| `early` | Y erst nach bestandenem X-Test, Divisionen wie im Original |
| `native` | beide Differenzen und Divisionen als signed 24-Bit-`int` |
| `combo` | 24-Bit-Differenz, Betrag, logischer Shift, Wrap, frühe X-Ablehnung |
| `adl` | eZ80-Assembler, Byteauswahl und drei `MLT` im Kreistest |

Die nachstehende Verteilung ist aus den generierten Daten **ausgezählt**. Jede Zeile enthält exakt 128 Kandidaten. „X aus“ und „Y aus“ beziehen sich auf die logische Reihenfolge nach dem Wrap, „Kreis aus“ bedeutet beide Achsen innerhalb der Box, aber kein Treffer.

| Reihe | X aus | Y aus | Kreis aus | Treffer | Zweck |
|---|---:|---:|---:|---:|---|
| `field` | 118 | 9 | 0 | 1 | Unabhängige Positionen, typische Radien, viele weite Paare |
| `mixed` | 64 | 32 | 11 | 21 | 50 % X-Ablehnung, 25 % Y-Ablehnung, 25 % Kreistest |
| `xmiss` | 128 | 0 | 0 | 0 | Bestfall für frühe X-Ablehnung |
| `ymiss` | 0 | 128 | 0 | 0 | Beide Achsen erforderlich, kein Kreistest |
| `close` | 0 | 0 | 28 | 100 | Immer Kreistest; höchste Rechenlast ohne Wrap |
| `seams` | 0 | 0 | 40 | 88 | Beide Achsen über Kanten gefaltet, immer Kreistest |

`field` ist ein synthetisches Modell für die dominierenden Asteroidenpaare, kein aufgezeichneter Spielverlauf. Der Zyklus aus zehn Schuss-, einem Schiffs- und einem UFO-Paar orientiert sich an vier Spieler- und sechs Feindschüssen. Die Asteroidenradien sind 28/19/10, die Zuschläge 0, 8 oder 11/22. Bei 128 Eingaben endet der letzte Zyklus vorzeitig. `close` und `seams` erzwingen den langen logischen Pfad, nicht zwingend das absolute Taktmaximum für jedes Datenwort.

Die **untere Tabelle** misst `/256` getrennt für 16, 24 und 32 Bit. `empty` reicht den signed-Eingabewert durch. `sdiv` und `udiv` sind signed bzw. unsigned Division, `raw` ist der absichtlich anders rundende signed-Shift, `ushift` der logische Shift, `bias` die korrigierte signed-Fassung, `mag` Betrag mit Vorzeichenrückgabe. Die unsigned-Werte sind die gleichen Bitmuster. `raw` und `udiv` sind keine semantisch gleichwertigen Ersatzfunktionen für `sdiv`. Weitere Teiler und der separate ADL-Divisionsvorschlag stehen in den [lokalen CPU-Ergebnissen](results/cpu.csv).

## Messverfahren und Auswertung

* Übersetzungseinheiten für Treiber und Kerne getrennt, kein LTO. Der Treiber bleibt `-Oz`, der ADL-Code bleibt identisch. Eingaben, Reihenfolge und direkter Funktionsaufruf sind innerhalb einer Testgruppe gleich. Der Treiber summiert die Rückgabewerte unsigned und schreibt das Resultat nach dem Zeitstempel in eine `volatile`-Variable.
* `getsysvar_time()` vor und nach dem gesamten Blocklauf, Differenz als `uint32_t`. Ein Pilot mit 16 Blöcken wird stets verworfen. Die adaptive Wiederholungszahl zielt auf 270 Ticks. Zu kurze Läufe werden ebenfalls verworfen. Je Zelle zählt **ein zusammenhängender Lauf ≥240 Ticks**. Maximal 65.535 Blöcke; eine abgebrochene bzw. unvollständige Tabelle ist kein Ergebnis. Während des Intervalls gibt es keine Bildschirmausgabe, Tastaturabfrage oder Datenerzeugung durch den Benchmark.
* Bei `T` Ticks und `B` Blöcken: `p = T / (128 · B)` Ticks pro Aufruf, `1000 · p` Ticks pro 1.000 Aufrufe. Brutto-Beschleunigung `p_ref / p_variante`, unten `p_sdiv / p_variante`. Für eine Schätzung ohne Kontrollkosten erst **jede Zelle einzeln normalisieren**, dann `p_variante − p_empty` derselben Zeile. Nicht die Roh-Ticks voneinander abziehen. Das Leerkontrollprogramm hat selbst Kosten; kleine bzw. negative Differenzen nicht als exakte Kernlaufzeiten interpretieren.
* Mit **separat kalibriertem** `f` in MOS-Ticks pro Sekunde: `µs/Aufruf = p · 1.000.000 / f`. Für relative Vergleiche auf derselben Maschine ist `f` unnötig. [HANDOVER.md](../HANDOVER.md#empirical-performance-results) dokumentiert aus einem früheren Versuch ca. 120 Ticks/s auf der Console8 in Mode 129. Das ist keine neue Kalibrierung. Insbesondere nicht pauschal 100 Ticks/s oder den Hardwarewert für den Emulator annehmen.

**Optionales Auswerteskript** in `optimization/`: pro Foto eine Textdatei mit genau neun Datenzeilen `field`, `mixed`, `xmiss`, `ymiss`, `close`, `seams`, `16`, `24`, `32`. Hinter dem Zeilennamen die sieben Felder `Ticks/BBBBB` wie angezeigt übernehmen, getrennt durch Leerzeichen. Keine Überschriften; mit `#` beginnende Zeilen dürfen Metadaten enthalten. Nur Wiederholungen derselben Datei auf derselben Plattform zusammenführen:

```sh
python3 -B measurements.py oz-1.txt oz-2.txt oz-3.txt > oz.csv
python3 -B measurements.py --model Oz results/console8-Oz.txt
```

Das Skript prüft Vollständigkeit, Tick-Untergrenze und Blockzahl. Die vier Spalten ab `ticks_per_1000_min` zeigen Minimum, Median, Maximum und kontrollbereinigten Median in Ticks pro 1.000 Aufrufe. `median_raw_speedup` ist der Median der paarweise berechneten Brutto-Verhältnisse. `--hz` mit kalibriertem Wert ergänzt die Bruttozeit in µs pro Aufruf.

## Fab Agon Emulator

Dieselben vier Dateien in das SD-Verzeichnis des **grafischen** Emulators kopieren. Standardtakt, keine unlimitierte CPU, keine Pausen während der Messung. MOS-Befehle, Tasten und Fotos wie oben. Emulatorversion, Host, MOS, VDP und Taktmodus getrennt notieren. Die [Projektreferenz](../HANDOVER.md#environment-and-deployment) ist Fab Agon Emulator 1.3.0-beta1 unter Windows mit MOS 3.2.0 beta1 und VDP 2.16.0. Der lokale CLI-Test mit vereinfachtem VDP prüft nur Start und Selbsttest, keine vergleichbaren Bildschirm- oder Zeitwerte.
