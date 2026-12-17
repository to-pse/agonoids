# Nach Stage 3: offene Fragen und Reihenfolge

[Messstand](STATUS.md) · [Hardware und CPU-Profil](RENDERER.md) · [Wertebereiche](RANGES.md) · [Übergabe](../HANDOVER.md)

**Nächster Auftrag: die Zeitanteile eines realen Frames bestimmen.** Erst nach dieser Messung einen einzelnen Engpass auswählen. Für alle folgenden Kandidaten ist der Gewinn auf der Console8 **unbekannt**. Gemessene Funktionskosten sind keine Einsparprognosen.

## 1. CPU, Übertragung und VDP auseinanderhalten

**Befund.** Die Stage-3-Schleife spart im Modell 22,66 % / 21,50 % Zyklen. Die vier Hardwarefotos zeigen im jeweiligen Einzelpaar +1,67 % / +2,76 % Übergaben/s. Das Modell erzeugt 3.600 Pakete, die Hardware im RENDER-Lauf 2.778 / 2.236. Bei festem Simulationstakt können mehrere Updates vor einem Frame stehen. Diese Unterschiede belegen weder ein CPU- noch ein VDP-Limit.

**Messplan für einen separaten Versuch:**

1. In [`run_benchmark()`](../src/main.c#L368-L393) die Abschnitte Scheduler/Leerlauf, `play_tick` einschließlich Nachholschritten, `render` und `mos_puts` getrennt erfassen. Anzahl Updates pro Übergabe, Paketbytes und lange Abstände mitführen. Erst Auflösung und Eigenkosten des Zeitgebers bestimmen. Bei grober Uhr über viele Frames aggregieren, keine laufende Textausgabe.
2. Sendezeit gegen Paketgröße und Zeichenaufwand vergleichen. Bei konstanter Geometrie die Transfermenge, bei gleicher Bytezahl den VDP-Aufwand variieren, jeweils nur im Labor. UART-Übertragungszeit und mögliches Blockieren bei voller Warteschlange (Backpressure) sind unterschiedliche Größen. Rückkehr aus `mos_puts` markiert nicht das Ende der VDP-Arbeit.
3. Buffer-Swap `23,0,0xC3`, VBLANK und mögliche Überlappung mit der nächsten CPU-Phase getrennt betrachten. [`fence()`](../src/main.c#L55) liegt regulär vor der Messung. Zusätzliche Synchronisation kann Überlappung zerstören; ein eigener Kontrolllauf mit Fence zeigt diese Empfindlichkeit, keinen physischen Scanout. Bei Bedarf externe UART-/Videosignale zeitlich zuordnen. Überlappende Dauern nicht einfach addieren.
4. **Validieren:** gleiche Hardware, Firmware, Takt, Mode 129, beide [Szenarien](RENDERER.md#reproduktion-der-vier-läufe). Uninstrumentierte Kontrolle gegen Messbuild, Reihenfolge wechseln, Rohzähler, Histogramme, Streuung und Messaufwand getrennt berichten. Zustände, Hashes und bei gleichen Simulationsticks ausgegebene Pakete prüfen. Ein relevantes Ergebnis wäre die Zuordnung langer Intervalle zu Rechenarbeit, Sendezeit oder Synchronisation; erst dann Änderungen am Spiel erwägen.

## 2. Kandidaten je nach Befund

| Fundstelle und Evidenz | Möglicher Nutzen | Risiko und Abhängigkeiten | Geeignete Validierung |
|---|---|---|---|
| [`text_uint`](../src/textformat.c) und [HUD](../src/main.c#L227-L245): 24,33 / 27,79 Mio. Modellzyklen, davon 16,17 / 18,61 Mio. für unsigned 32-Bit-Division durch 10 | Unveränderte Zahlen oder Befehlsfolgen wiederverwenden; weniger Dezimalarbeit | Score benötigt 32 Bit. Speicherbedarf, führende Nullen, geänderte Punkte/Welle/Leben, `EXTRA`, Neustart, Diagnose. Beide Backbuffer werden gelöscht: gecachte Befehle weiterhin senden. | Formatgrenzen einschließlich 0 und `UINT32_MAX`, Wechsel und Neustarts, Puffergrenze 4.096 Bytes, bytegleiche Pakete, CPU- und RAM-Differenz messen. |
| [`vectorfont_append`](../src/vectorfont.c#L15-L32): 30,69 / 33,04 Mio. Modellzyklen; Glyphengeometrie je Größe liegt bereits im VDP | Wiederkehrende Texte aus vorbereiteten Glyphen-IDs, Positionen oder Geometrie zusammensetzen | Neue Tabellen kosten Speicher. Slot-Fallback, Abstände, Farben, Zeichenreihenfolge und VDP-IDs erhalten. Eine Änderung am Transferprotokoll wäre ein eigener Versuch. | Alle Größen, Leerzeichen, Ersatzzeichen, Zentrierung, Titel und Spiel prüfen. Bei gleicher Kodierung Pakete vergleichen; VDP-Änderungen zusätzlich visuell und am Gerät prüfen. |
| [`aim`, `assess`, `evade_plan`](../src/autopilot.c): `autopilot.o` referenziert u. a. `__ladd`, `__lsub`, `__lmulu`, `__ldivs`, `__ldivu`. [Grenzen](RANGES.md#autopilot) erlauben teils 24 Bit; dynamischer Anteil offen. | Weniger Rechenarbeit bei aktiver Planung, insbesondere FULL/FAST. Bei manueller Steuerung ohne Planung kein entsprechender Gewinn zu erwarten. | Q8-Faltung vor Kürzung, Vorzeichen und Zeitkappen, letzter Schritt bis 105 Ticks, `dotbest`-Startwerte und Gleichstände. | Zuerst OFF und aktive Profile getrennt messen. Planerentscheidungen, Steuerbits, Notfälle, alle Timingprofile, Seeds und Tickzustände gegen Referenz prüfen. |
| [`Body`](../include/autopilot.h), [ABI](../include/hit.h), [ADL](../src/hit_adl.asm), [Pixelkonvertierung](../src/main.c#L183-L199): 62 Körper, höchstens 124 Bytes Ersparnis bei gleicher Packung | Weniger statisches RAM mit 24-Bit-Positionen; Laufzeitvorteil unklar | Hoher Aufwand: Y-Offset, Stride, `Ship`, Drei-Byte-Ladevorgänge, Host-Packing, Testdaten, inaktive negative Positionen, kanonischer Hash. Nicht mit lokaler 24-Bit-Arithmetik gleichsetzen. | Separater ABI-Versuch mit Layout-Assertions, aktualisierten ASM- und Testoffsets, Speicherkarte, Stack, Grenztests und feldweisem Zustandsvergleich im ursprünglichen 913-Byte-Format. |
| [Compilerstufen](CODEGEN.md), [HIT LAB](HARDWARE.md): `-Oz` ist die Spielbaseline. `-Os/-O2/-O3` im Labor sind kein Vergleich ganzer Spiele. | Andere Balance zwischen Laufzeit und Größe | Registerdruck, Stack, andere Runtime-Mitglieder, Fehlübersetzungen. Erst Reproducer und identische Eingaben sichern. | Je Stufe separater sauberer Build, nur einen Faktor ändern. Codegröße, Map, Stack, Lizenzprüfung, alle Regressionen und paarweise Messungen gegen `-Oz`. |

## 3. Eigenständige Aufgaben

**Geplantes Projekt `ez80-compiler-tests`**, zwei getrennte Upstream-Themen, keine Compileränderung oder Veröffentlichung in diesem Stand:

* **Korrektheit:** [Post-Increment bei der frühen Hashschleife](BENCHMARK.md#endzustand-und-aufwand). AgonDev 0.23 `-Oz` lud bei `*p++` das falsche Byte. Den damaligen Kontext mit definierten Testbytes isolieren, auf eZ80 gegen `p[i]` und unabhängige Sollwerte prüfen, IR, Disassembly und Revisionen sichern. Keine Pauschalaussage über alle Post-Increments. Die explizite Hashserialisierung beibehalten.
* **Codequalität:** [signed Division durch Zweierpotenzen](CODEGEN.md), [Reproducer](repro.c) und [unveröffentlichter Entwurf](ISSUE.md). Mögliche Einsparung allgemeiner Divisionshelfer, kein nachgewiesener Rechenfehler. Für 16/24/32 Bit, negative Reste, exakte Vielfache und Minimalwerte gegen C-Rundung zur Null testen; Codegröße und Zyklen vergleichen. Ein arithmetischer Rechtsshift allein reicht nicht.

**Stabilität, unabhängig von FPS:**

* [`random16`](../src/main.c#L81) und [`title_random`](../src/main.c#L255): `uint16_t` wird vor `<<8` zu signed 24-Bit-`int` promoviert. Ab 32.768 kann der Wert den positiven Bereich überschreiten; der nachgestellte Cast verhindert das nicht. Vor einer Korrektur Referenzfolgen auf dem Ziel sichern, dann unsigned Operanden, beide getrennten Generatoren, Seeds und Benchmark-Hashes prüfen.
* [`hs_load`/`hs_insert`](../src/highscore.c): Fehler beim Schreiben oder Schließen sind über die verwendete Runtime nicht immer erkennbar. Beim Laden aus Backup kann die nächste Rotation eine gültige Sicherung durch eine beschädigte Hauptdatei ersetzen. Später Bytezahl, Rücklesen und Herkunft der gültigen Kopie prüfen. Fehlerfälle mit temporärer SD, kurzen Schreibvorgängen, vollen Medien, beschädigten Dateien und Abbruch zwischen Umbenennungen testen. Format und Wiederherstellung erhalten; der Benchmark überspringt diese Pfade.

Die Multiplayer-Roadmap bleibt eigenständig: **0.3.0 kooperativ, 0.4.0 kompetitiv**. Vor höheren Objektzahlen Budgets, Kollisionsgrenzen, Eingabe- und Audiokanäle neu bewerten.
