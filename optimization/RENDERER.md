# AGONOIDS 0.2.1 – Stage 3: Renderer-Arithmetik

**Stage 3 abgeschlossen.** Auf der Console8 lag die Übergaberate in je einem Vergleichspaar um **1,67 % / 2,76 %** höher (Startwelle 1 / 10). Gegen den Stage-2-Commit `66e08e11445eee0c013c2fd658cdaf029713ada7` benötigt `render()` im eZ80-Modell **56,25 % / 56,65 % weniger Zyklen**. Die ganze Messschleife spart **22,66 % / 21,50 %**. Alle 7.200 Zustände und Spielpakete im Modell sind bytegleich. Die Datei wächst um 338 Bytes, veränderlicher statischer Speicher und beobachtete Stacktiefe bleiben gleich.

## Console8-Ergebnisse

Quelle: übermittelte Zähler und Anzeigewerte der vier Hardwarefotos. Gleiche Konfiguration wie unten, jeweils 3.600 Simulationsticks, 59 vollständige Messfenster, 0 Game Overs. Dies sind vier **Einzelmessungen**, keine statistisch gesicherte Effektgröße. BASE ist eine neue Messung des Stage-2-Codes; die [früheren NATIVE24-Läufe](NATIVE24.md#console8-ergebnisse) bleiben separat.

| Messwert | BASE W1 | RENDER W1 | BASE W10 | RENDER W10 |
|---|---:|---:|---:|---:|
| Seed | 123 | 123 | 4242 | 4242 |
| Frames | 2.733 | 2.778 | 2.176 | 2.236 |
| MOS-Ticks | 7.208 | 7.206 | 7.204 | 7.204 |
| Übergaben/s aus Rohzählern | 45,499445 | 46,261449 | 36,246530 | 37,245974 |
| AVG FPS (Anzeige) | 45,4 | 46,2 | 36,2 | 37,2 |
| MIN FPS (Anzeige) | 18,0 | 19,0 | 22,0 | 22,6 |
| MAX FPS (Anzeige) | 61,0 | 61,0 | 60,0 | 60,0 |
| State Hash | `10A1CA66` | `10A1CA66` | `1B78125C` | `1B78125C` |

`Rate = 120 × Frames / MOS-Ticks`, hier auf sechs Stellen gerundet. Die Anzeige **schneidet** auf Zehntel ab (`floor(1200 × Frames / MOS-Ticks) / 10`). Aus den ungekürzten Paarquotienten `Rate_RENDER / Rate_BASE − 1` folgen **+1,674754 %** (45 zusätzliche Übergaben) und **+2,757353 %** (60 zusätzliche Übergaben).

### Framezeit-Histogramme

| MOS-Ticks | BASE W1 | RENDER W1 | BASE W10 | RENDER W10 |
|---:|---:|---:|---:|---:|
| 0 | 263 | 264 | 68 | 65 |
| 2 | 1.572 | 1.611 | 906 | 1.002 |
| 4 | 741 | 777 | 955 | 940 |
| 6 | 105 | 82 | 207 | 200 |
| 8 | 31 | 30 | 35 | 25 |
| 10 | 15 | 12 | 5 | 4 |
| 12 | 6 | 2 | 0 | 0 |
| 14 | 0 | 0 | 0 | 0 |
| 16+ | 0 | 0 | 0 | 0 |
| **Summe Frames** | **2.733** | **2.778** | **2.176** | **2.236** |
| **Gewichtete Summe MOS-Ticks** | **7.208** | **7.206** | **7.204** | **7.204** |

Alle ungeraden Klassen 1…15 sind null. Für alle vier Spalten geprüft: `Σ Anzahl = Frames` und `Σ (Abstand × Anzahl) = MOS-Ticks`; die Überlaufklasse ist leer. Abstände ab acht Ticks: 52 → 44 und 40 → 29.

Zeitstempel folgen der Rückkehr aus `mos_puts`. Zwei Rückgaben können denselben MOS-Zeitstempel haben (Klasse 0), obwohl Arbeit dazwischen liegt. MIN/MAX beruhen auf Fenstern von mindestens 120 MOS-Ticks. Durch die Lage der Übergaben an den Fenstergrenzen, unterschiedlich lange Übertragungen und die grobe Uhr kann ein Fenster z. B. 61 Übergaben in 120 Ticks enthalten. **61,0 bedeutet weder 61 physische Bildwechsel noch einen schnelleren Simulationstakt.** [Messverfahren](BENCHMARK.md#zeitbasis-und-fps).

## Reproduktion der vier Läufe

Aus [renderer/](renderer/) beide Dateien [rbase.bin](renderer/rbase.bin) und [render.bin](renderer/render.bin) sowie die vier unten verlinkten TXT-Dateien ins **Stammverzeichnis** der SD-Karte kopieren. [SHA-256](renderer/SHA256SUMS) vor dem Kopieren prüfen. Aus BASIC mit `*BYE` nach MOS. Pro Lauf einen Befehl ausführen, nach `DONE` die **gesamte Seite mit Kopfzeile und Histogramm** fotografieren, dann Esc. Esc während der Messung bricht ab.

| MOS-Befehl | Datei / Ergebniszeile | Startwelle | Seed | Soll-Hash |
|---|---|---:|---:|---|
| [`EXEC /rbase1.txt`](renderer/rbase1.txt) | `rbase.bin` · `ADL N24 BASE` | 1 | 123 | `10A1CA66` |
| [`EXEC /render1.txt`](renderer/render1.txt) | `render.bin` · `ADL N24 RENDER` | 1 | 123 | `10A1CA66` |
| [`EXEC /rbase10.txt`](renderer/rbase10.txt) | `rbase.bin` · `ADL N24 BASE` | 10 | 4242 | `1B78125C` |
| [`EXEC /render10.txt`](renderer/render10.txt) | `render.bin` · `ADL N24 RENDER` | 10 | 4242 | `1B78125C` |

Alle vier: ADL-Kollision, [NATIVE24](NATIVE24.md), `-Oz`, Mode 129, `SIM TICKS 3600`, drei Leben, AUTO FULL/FAST, SOUND 0, UFO 1, DAMPING 1, HYPERSPACE 1. Erwartet: `GAME OVERS 0`. Programmversion weiterhin `0.2.0`. Beispiel für RENDER W1; der Punkt nach `RUN` ist nötig:

```text
LOAD /render.bin
RUN . --benchmark=3600 --seed=123 --start-wave=1 --lives=3 --auto=full --auto-timing=fast --no-sound
```

Die vier Fotos genügen für diesen Abschluss. Für spätere Vergleiche die Paare und deren Reihenfolge protokollieren, neue Wiederholungen getrennt ausweisen und nur Läufe mit übereinstimmenden Einstellungen und Hashes vergleichen.

## Messung am gelinkten Spiel

[CEmu-Core und Aufbau](STATUS.md#6-reproduktion), je ein Simulationsschritt pro Frame, synthetische Uhr (+2 MOS-Ticks), je ein Zyklus pro Busbyte, ohne reale Wartezeiten, Interrupts oder VDP-Durchsatz. [Host-Proben](cpu_adapter.c) beobachten Instruktionsabrufe in der RAM-Kopie. [renderer_test.py](renderer_test.py) ordnet direkte ADL-`CALL`s über Opcode, Ziel und Rückkehr-PC zu und überprüft den Stack bei Rückkehr. Funktionskosten vom Eintritt bis zurück zum Aufrufer **inklusive** Unteraufrufen. Die Schleife reicht vom ersten bis zum letzten Uhrabruf in [run_benchmark](../src/main.c#L368-L393); Start, Endhash und Ergebnisformatierung liegen außerhalb. Keine zusätzlichen Zähler im MOS-Binary.

| Startwelle | Abschnitt, Zyklen für 3.600 Ticks | BASE | RENDER | Ersparnis |
|---:|---|---:|---:|---:|
| 1 | `vectorfont_append`, 7.200 Aufrufe | 36.275.727 | 30.688.527 | 15,40 % |
| 1 | `render` gesamt | 218.635.349 | 95.650.167 | 56,25 % |
| 1 | `play_tick` gesamt | 318.718.034 | 318.718.034 | 0 % |
| 1 | Messschleife | 542.813.297 | 419.828.115 | 22,66 % |
| 10 | `vectorfont_append`, 7.200 Aufrufe | 38.658.108 | 33.038.508 | 14,54 % |
| 10 | `render` gesamt | 241.520.463 | 104.689.928 | 56,65 % |
| 10 | `play_tick` gesamt | 389.514.873 | 389.514.873 | 0 % |
| 10 | Messschleife | 636.495.250 | 499.664.715 | 21,50 % |

Pro gerendertem Frame sinkt der Mittelwert von 60.732 auf 26.569 bzw. von 67.089 auf 29.081 Zyklen. Die Differenz der Schleife entspricht in beiden Fällen exakt der Renderer-Differenz. Auf Hardware können mehrere Simulationsschritte vor einer Übergabe liegen. Die CPU-Prozente lassen sich deshalb nicht auf FPS übertragen.

### Die 14 breiten Divisionen

BASE, `main.o`, Offsets der **CALL-Opcodes** in `.text` hexadezimal, Relokation jeweils +1. X und Y eines Pfads laufen gleich oft. Zyklen je Achse sind Summen für den jeweiligen Lauf. Die Reihenfolge im Objekt ist keine Zeichenreihenfolge.

| Pfad | X / Y | W1 Aufrufe je Achse | W1 Zyklen X / Y | W10 Aufrufe je Achse | W10 Zyklen X / Y |
|---|---|---:|---:|---:|---:|
| Asteroiden | `3844 / 3851` | 28.907 | 27.091.116 / 27.118.458 | 42.308 | 39.662.370 / 39.682.143 |
| Spielerprojektile | `3912 / 3922` | 5.297 | 4.966.749 / 4.966.812 | 2.452 | 2.298.420 / 2.299.707 |
| Schiff | `39ae / 39bf` | 3.523 | 3.304.566 / 3.304.785 | 3.523 | 3.300.933 / 3.301.902 |
| Schubflamme | `3a00 / 3a11` | 946 | 887.478 / 887.148 | 1.115 | 1.044.642 / 1.044.819 |
| Partikel | `3a78 / 3a85` | 17.078 | 16.007.631 / 16.011.561 | 14.196 | 13.305.807 / 13.316.217 |
| UFO | `3b19 / 3b2a` | 507 | 475.179 / 475.962 | 147 | 138.156 / 137.451 |
| Gegnerprojektile | `3b8c / 3b99` | 368 | 344.616 / 345.117 | 71 | 66.435 / 66.519 |

Damit **113.252 / 127.624** `__ldivs` (31,46 / 35,45 pro Frame) mit **106.187.178 / 119.665.521** Zyklen, im Mittel rund 938 pro Aufruf. Das sind 48,57 % / 49,55 % von `render`. Asteroiden und Partikel stellen 81,21 % / 88,55 % der Aufrufe. Die internen `__ldivu` (99.845.066 / 112.518.577 Zyklen) sind darin bereits enthalten. RENDER: **0 statische und 0 dynamische `__ldivs` in `render`**. Vier weitere Stellen in `main.o` außerhalb von `render` bleiben erhalten.

### Auswahl der C-Fassung

Separate `-Oz`-Versuchsbuilds, jeweils dieselben 3.600 Schritte und beide Soll-Hashes. Zyklen **für `render`**; ab der Zeile „obere drei Bytes“ sind die Änderungen kumulativ. Die Reihenfolge beeinflusst Registerbelegung und Einsparung.

| Variante | W1 | W10 |
|---|---:|---:|
| BASE | 218.635.349 | 241.520.463 |
| Nur `(int)q / 256` auf dem Spielfeld | 166.182.909 | 182.833.419 |
| Obere drei Bytes mit Restkorrektur | 113.415.555 | 122.885.069 |
| + laufende Reservekoordinaten | 103.660.562 | 113.587.652 |
| + Schiff und Flamme mit gemeinsamem Ursprung | 103.289.871 | 113.326.904 |
| + schmaler Asteroiden-Zeilenoffset | 101.237.367 | 110.309.528 |
| + konstanter Vorschub für Größe 12 = RENDER | 95.650.167 | 104.689.928 |

Die einfache 24-Bit-Division erzeugte 14 zusätzliche `__idivs` und setzt passende Eingabewerte voraus. Ein ungeprüftes unsigned `>>8` liefert für negative Koordinaten falsche Werte; auch für positive blieben je nach Cast `__ishru` bzw. `__lshru`. Die gewählte Fassung kommt ohne neue Assemblerroutine und ohne zweite Produktionsversion von `render()` aus.

## Arithmetik und Maschinencode

* **Alle sieben X/Y-Paare:** `Body.x/y` sind signed `int32_t`, `Q` ist `256L`, also signed 32-Bit-Division vor der Übergabe an `int` (ADL: 24 Bit). Ein kleinerer Zieltyp allein verkürzt die Division nicht. Aktive Spielpositionen X 0…163.839, Y 0…122.879 in Q8 ergeben 0…639 bzw. 0…479 Pixel. Das UFO wird beim Verlassen inaktiv; sein gespeicherter Austrittswert kann negativ sein. [Grenzen](RANGES.md).
* **Vorzeichen:** Für jedes `int32_t q` gilt `q = 256·h + r`, mit `0 ≤ r ≤ 255` und `−8.388.608 ≤ h ≤ 8.388.607`. Im Little-Endian-Zweierkomplement ist `r` Byte 0, `h` der signed Wert der Bytes 1…3. [render_pixel](../src/main.c#L183-L199) kopiert diese Bytes per `__builtin_memcpy` in ein natives `int`. Für `h < 0 && r != 0` ist das C-Ergebnis `h+1`, sonst `h`. Beispiel: −257 → −1, −256 → −1, −255 → 0. Auch `INT32_MIN` kommt ohne Negation aus. Kein Rechtsverschieben negativer Werte, kein typfremder oder unaligned `int*`-Zugriff. `_Static_assert` hier und in [hit.h](../include/hit.h) prüfen Q, Breiten, Ausrichtung der Felder, Bytefolge und Wertebereich. Außerhalb AgonDev gilt die C-Division.
* **Asteroiden:** `uint8_t kind` wird für `*3` zu signed `int` promoviert. Aus `wave` kommt 0, `kill_rock` erhöht nur unter 2; `variant` ist 0…2. Somit Zeilenoffset 0/3/6, `uint8_t` verlustfrei, nach Promotion IDs 5000…5008. Das Schiff verwendet dieselben Pixel für den direkt folgenden Flammenaufruf. [plot und object](../src/main.c#L28-L30) schreiben weiterhin die unteren 16 Bits jeder Koordinate, Low-Byte zuerst. Relative Vektoren, Clipping, Farben, Zeichenfolge, Puffer und Swap bleiben gleich.
* **Reserveanzeige:** vorher unsigned 24-Bit `i%30` und `i/30`, `i=0…98`. Der Compiler berechnete den Quotienten auch für den Abbruchtest: `__idivu` direkt in `render` 19.066 / 18.000 Mal, 8.541.568 / 8.064.000 Zyklen. Jetzt Start (18,30), X-Schritt 14, beim Zwischenwert 438 auf 18 und Y um 16 erhöhen. Dies ergibt exakt `(18+14·(i mod 30), 30+16·⌊i/30⌋)` mit X ≤ 424 und Y ≤ 78. Keine Division oder dauerhafte HUD-Daten. Die signed `/2` für `GAME OVER` bleibt (`__idivs`, in beiden Profilen 0 Aufrufe).
* **[Vektorschrift](../src/vectorfont.c#L15-L31):** `size*5/6+2` mit unsigned 24-Bit-Operanden, Produkt 60…240, Schritt 12/18/28/42. Bei HUD-Größe 12 faltet der Compiler `advance(12)` zu 12; der Schritt passt in signed `int`. Für andere Größen gilt weiterhin die Slot-Auswahl mit Rückfall auf 12. Der allgemeine `__idivu` bleibt statisch, lief vorher 7.200 Mal (3.225.600 Zyklen je Szenario), jetzt 0 Mal. Die 32-Bit-Dezimalformatierung ist ein eigener Pfad.

Beispiel Asteroiden-X aus `ez80-none-elf-objdump -dr` (gekürzt, Symbole aus Relokationen):

```asm
; BASE
ld hl,(iy+0)
ld e,(iy+3)
ld bc,0x0100
xor a,a
call __ldivs
; RENDER
ld iy,(iy+1)
lea hl,iy+0
ld bc,0x0000
or a,a
sbc hl,bc
call pe,__setflag
jp p,0x386a      ; nichtnegativ: Restkorrektur überspringen
```

Y entsprechend ab Offset 5. `__builtin_memcpy` wird zum Registerladen. Zwölf bedingte `__setflag`-Stellen nach Inlining; die Flamme braucht keine weitere Umrechnung. Beim Asteroidenoffset ersetzt `mlt bc` den `call __imulu`. Direkt in `render` entfallen beide `__imulu` (zusammen 40.240 / 53.108 Aufrufe), beide `__idivu` und `__ishl`. In der Schrift bleiben Multiplikationen, dynamisch 50.400 / 54.000 statt 64.800 / 68.400.

## Gleichheit und Ressourcen

Der Vergleich prüft bei jedem `mos_puts` des Spiels die vollständigen 5.348 veränderlichen Bytes aus `main.o` (`.data` 12, `.bss` 5.336, alle 47 Symboloffsets gleich), einschließlich inaktiver Körper, PRNG, Autopilot und Kommandopuffer. Zusätzlich werden Paketlänge und tatsächliche Bytes pro Tick verglichen, einschließlich abschließendem `17 00 c3` (hex). Die Ergebnispage wird separat auf Beschriftung, Einstellungen, Zeiten, FPS, Histogramm und den unabhängig berechneten [913-Byte-Hash](NATIVE24.md#vergleichbarer-benchmark-hash) geprüft.

| Startwelle | Zustände / Pakete | VDP-Bytes je Build | SHA-256 der Zustandsfolge beider Builds |
|---:|---:|---:|---|
| 1 | 3.600 / 3.600 | 1.337.508 | `f392272c6a9116587b5d11bd028736cd10441bcc0af337e8d7e7fc045eb83538` |
| 10 | 3.600 / 3.600 | 1.460.544 | `7a5b1ed76a957f070687867ce659228f5c41d4622f6f18d953ed980810f7e549` |

Grenztests am gelinkten `render()` je Build: 53 direkt eingesetzte Q8-Paare auf **allen sieben Pfaden**, unabhängig gegen Python-Betragsdivision mit Vorzeichen und gegen BASE. Enthalten sind negative Bruchteile, Vielfache von 256 mit Resten ±1/±255, beide Bildkanten, 16-Bit-Übergänge und `INT32_MIN/MAX`. Dazu 103 Lebensstände 0…102 einschließlich Zeilenwechsel, Deckel, `EXTRA` und `GAME OVER`; sieben Schriftgrößen einschließlich Ersatzgröße und unbekanntem Zeichen.

| Bytes | BASE | RENDER | Δ |
|---|---:|---:|---:|
| MOS-Datei | 43.146 | 43.484 | +338 |
| `.text` | 37.840 | 38.176 | +336 |
| davon `render` | 1.822 | 2.159 | +337 |
| davon `vectorfont_append` | 332 | 331 | −1 |
| `.rodata` | 4.527 | 4.529 | +2 |
| `.data` / `.bss` | 286 / 5.750 | 286 / 5.750 | 0 |
| Ladebild einschließlich BSS | 48.896 | 49.234 | +338 |
| Lokale Frames `render` / `vectorfont_append` / `play_tick` | 107 / 19 / 39 | 107 / 18 / 39 | 0 / −1 / 0 |
| Größte beobachtete SP-Absenkung in `render` | 194 | 194 | 0 |

Statische veränderliche Daten 6.036 Bytes. Die zwei zusätzlichen konstanten Bytes stammen vom Namen. Stackmessung bei Instruktionsabrufen ab Eintritt in `render`, einschließlich Unteraufrufen, ohne eigene Rücksprungadresse; beide Szenarien gleich, keine allgemeine Obergrenze für Interrupts oder MOS.

## Herkunft und Reproduktion

Mit AgonDev 0.23, eZ80-Clang 15.0.7 (`c76386c0083e6a6236ff774275227e2389f85538`), [Runtime-Quellen](GAME.md#5-reproduktion-ab-projektstamm) und [CEmu](STATUS.md#6-reproduktion) ab Projektstamm auf dem Stage-3-Stand. `renderer` vergleicht die Neubauten unter `optimization/build/` mit beiden archivierten SD-Dateien und prüft deren SHA-256. Abweichende Versuchsbuilds separat ablegen.

```sh
make -C optimization renderer
(cd optimization/renderer && sha256sum -c SHA256SUMS)
make -C optimization -j4 all test cpu trace benchmark-test physics-test renderer-test CEMU=/absoluter/pfad/zu/CEmu/core
ez80-none-elf-objdump -dr optimization/build/rbase-obj/main.o
ez80-none-elf-objdump -dr optimization/build/adl-obj/main.o
git diff --no-ext-diff --no-color --abbrev=7 66e08e11445eee0c013c2fd658cdaf029713ada7 6b7fb32480b5751f1a02e388a7b26fce526b5f4c -- src/main.c src/vectorfont.c | sha256sum
```

* **BASE:** [Makefile](Makefile) entpackt `Makefile include src` per `git archive` aus `66e08e11445eee0c013c2fd658cdaf029713ada7`. Vor dem Umbeschriften bytegleich mit [ago-n24.bin](physics/ago-n24.bin), SHA-256 `275969c2ba17e34ac25c0f0005d497d7b590f796d51d8ceac283bdf8c1630d71`. Nach dem Neubau prüft der Build, dass ausschließlich `ADL NATIVE24` durch `ADL N24 BASE` ersetzt wurde. `rbase.bin`: `a454d1f568a0c875e7abf4829c18e8d1175a96115552aff8df7b7a3489b69928`.
* **RENDER:** Stage-3-Standardbuild, Produktionsdiff laut obigem Befehl `5dd22e0ae24d29b551fa812280e3c38d4bf0063f3de60934be189c587dff5f99`. `render.bin`: `fc9ed6f16835bc2de94c9b86b15b20ca72446eede56bf61edd56e34b5601a653`, bytegleich mit sauberem Standardbuild. Nur `main.o` und `vectorfont.o` unterscheiden sich. Insbesondere `benchmark.o`, `hit_adl.o` und `autopilot.o` sind identisch.
* **Regressionen bestanden:** [HIT LAB](STATUS.md#4-ausgeführte-regressionen), vier Hoststufen und ASan/UBSan, vier eZ80-Stufen mit 63 Prüfsummen und synthetischem `DONE`, archivierte Codegen-/CPU-CSV, Host-Autopilot und Textformat. Interaktive REF-/COMBO-/ADL-Traces je 1.200 Ticks gleich. Benchmark inklusive Timerüberlauf, Nachholen, ESC, Neustart (`EE70E643`) und Highscore-Sperre. [Physikvergleich](NATIVE24.md) gegen beide eingefrorenen Builds bestanden. `make comparison` schreibt nach `optimization/build/game/`; die älteren SD-Verzeichnisse bleiben reproduzierbar.
* **MOS:** Fab Agon CLI 1.2.6, HIT LAB unter Quark und Console8, lokales `setflag` Revision 003 mit 256 + 243 Fällen. Alle vier neuen Skripte von temporärer SD mit angehängtem `--version` unter Console8 MOS 2.3.3 und Platform MOS 3.0.2 bis `AGONOIDS 0.2.0` getestet. Die vollständigen Läufe mit den verifizierten Originalargumenten erfolgten im CPU-Modell. Der CLI-VDP prüft keine grafische Ausgabe.
* **Runtime:** [audit.py](audit.py) gegen AgonDev-Tag `v0.23` (`6d22823679b8d0efadc62e47b75fa669fd8ace0b`): in Ausgangs-, Vergleichs- und Standardbuilds exakt dieselben 106 `libagon.a`-Mitglieder, lokaler MIT-`setflag`, keine ausgeschlossenen Mitglieder und kein `nanoprintf`. `__ldivs` bleibt für andere Spielpfade gelinkt.

## Verbleibendes Potenzial

`text_uint` kostet unverändert 24.332.030 / 27.790.576 Zyklen, davon 16.174.862 / 18.607.696 in 18.197 / 20.920 unsigned 32-Bit-Divisionen durch 10. Das ist rund ein Viertel der verbleibenden Renderzeit für die gesamte Zahlenformatierung. Der Score kann 32 Bit benötigen. Eine engere Rechnung bräuchte dafür einen eigenen Nachweis. Die Schrift beansprucht weitere 30,69 / 33,04 Mio. Zyklen. Den größten Teil der Modellschleife belegt nun `play_tick`. Die Diskrepanz zur wesentlich kleineren Änderung der realen Übergaberate ist offen: Das Modell rendert jeden Tick und simuliert keine Wartezeiten. Die Histogramme trennen CPU, Übertragung und VDP nicht und belegen keinen VDP-Flaschenhals.
