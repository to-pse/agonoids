# Q8, Kollisionstreue und 24-Bit-Grenzen

[Status](STATUS.md) · [Varianten](hit.c) · [ADL](../src/hit_adl.asm) · [Original](../src/main.c#L101) · [Native Physik](NATIVE24.md)

## Vertrag und Begründung der Äquivalenz

Zulässig sind die normalisierten Spielpositionen `0 ≤ x < 640·256`, `0 ≤ y < 480·256` und ganzzahlige Radien `0…50`. Der größte verwendete Radius ist `28 + 22` für großes UFO gegen großen Asteroiden. Auch der UFO-Rumpf wird nur getestet, solange seine Position gültig ist. Alle Varianten behalten das Layout von `Body` und die Signatur `int (const Body *, const Body *, int)` bei. Ein abweichendes Datenlayout oder ungefaltete Zukunftspositionen sind nicht Teil dieses Vertrags.

Für eine Achse mit Bildschirmspanne `S` Pixel und gerichteter Q8-Differenz `d` berechnet die Referenz `q = trunc(d / 256)` und korrigiert erst anschließend mit `±S`, falls `q` außerhalb `[-S/2, S/2]` liegt. Danach zählen nur der Betrag und das Quadrat.

1. `t = floor(abs(d)/256)` ist exakt `abs(q)`, auch bei negativen Resten.
2. `0 ≤ t < S`. Der endgültige Betrag ist `min(t, S-t)`. Bei exakt halber Spanne ist das Vorzeichen irrelevant.
3. Daraus folgt `min(t,S-t) ≤ r` genau dann, wenn `t ≤ r` oder `S-t ≤ r`. Da `r ≤ 50 < S/2`, gibt es nie zwei gültige Alternativen. Der ADL-Code prüft die direkte Distanz zuerst und spart so einen zweiten Vergleich bei nahen Objekten.
4. Bei X-Ablehnung kann keine Y-Koordinate das Ergebnis ändern. Beide Achsen sind vor der Multiplikation auf `0…50` begrenzt; daher ist `x²+y² ≤ 5.000`. Dreimal `MLT` mit zwei 8-Bit-Operanden ist ausreichend. Auch Gleichheit mit `r²` zählt als Treffer.

Die `bias`-Variante behält das Vorzeichen bei: `trunc(d/256) = (d + (d < 0 ? 255 : 0)) >> 8` bei arithmetischem Rechtsshift. Der Cast in `native` erfolgt vor der Subtraktion; `/256` hat den nativen Typ, `/256L` würde die Differenz wieder verbreitern.

| Q8-Differenz | Referenz in Pixeln vor Fold | Rohes `>>8` | Bemerkung |
|---:|---:|---:|---|
| −257 | −1 | −2 | Rest, Abrundung wäre falsch |
| −256 | −1 | −1 | exakt |
| −255 / −1 | 0 | −1 | negativer Subpixelabstand |
| 0 / 255 | 0 | 0 | innerhalb desselben Pixels |
| 256 / 257 | 1 | 1 | positive Werte |
| 161.152 (= 629,5 px) | 629 | 629 | nach X-Fold −11, nicht −10 |

Der letzte Fall ergibt bei `dy=0, r=10` **keinen** Treffer. Erst in Q8 zu falten und dann zu kürzen ergäbe dagegen `trunc(-10,5) = -10` und einen Treffer. Auch das getrennte Kürzen beider Positionen vor der Differenzbildung verliert den Übertrag aus den Nachkommabits. Die Angleichung mit dem [Autopiloten](#autopilot) wäre eine gesonderte Spielregeländerung.

Für einen späteren Vergleich direkt in Q8 wären die exakten gültigen Intervalle `abs(d) < (r+1)·256` oder `abs(d) ≥ (S-r)·256`, mit **unterschiedlicher** Inklusivität. Ein bloßer Vergleich mit `r·256` verwirft z. B. `r·256+1` zu früh.

## Kann die Welt auf 24-Bit-Positionen wechseln?

Signed ADL-`int`: −8.388.608…8.388.607. Die folgenden Grenzen sind bewusst konservative Komponenten- bzw. Summengrenzen. Sie beruhen auf den im Spiel erzeugten Werten, nicht dem vollen Wertebereich beliebiger `Body`-Testobjekte. Q8, sofern nicht anders angegeben.

### Spielphysik

| Stelle | Rechnung und Grenze |
|---|---|
| [Welt](../include/hit.h), [`move()`, `hit()`](../src/main.c#L84-L108) | `W=163.840`, `H=122.880`, größte Positionsdifferenzen 163.839 / 122.879. Vor dem Wrap mit maximalem Schuss-Schritt `[-3.072,166.911]` bzw. `[-3.072,125.951]`. Ein Fold pro Achse genügt. Beide zusätzlichen Mündungsbewegungen verwenden ebenfalls jeweils `move()`. |
| [`spawn()`, `burst()`, `wave()`, `respawn()`](../src/main.c#L109-L113) | Asteroid ±200, Partikel ±500; größte Wellen-X-Position `(40+9·57)·256=141.568`, Y höchstens `420·256=107.520`. Respawn `(81.920,61.440)`. Fragmente übernehmen normalisierte Positionen. |
| [`update()`](../src/main.c#L143-L166) | `abs(dx/dy) ≤ 256`. Vor dem Clamp maximal `1.024+32=1.056`, danach ±1.024; Dämpfung `m+127 ≤ 1.151`. Spielerschuss maximal `1.024+8·256=3.072`. Hyperspace-Ziele höchstens `639·256` und `479·256`. |
| [`update_ufo()`](../src/main.c#L120-L142) | Kleines UFO X maximal `448+64·10=1.088`, großes 576; Y maximal 384, Projektile ±1.280. Bei Austritt ist X vor dem Entfernen höchstens 164.927 bzw. mindestens −1.088. Der Y-Bereich wird auf `[5.120,117.760]` begrenzt. Bei der Erzeugung verbreitert `level` das Vorzeichenprodukt auf unsigned; siehe [Bewertung](NATIVE24.md). |
| Kleines UFO, Zielsuche | Die **ungefaltete** Q8-Differenz wird vor dem Skalarprodukt durch 256 geteilt. Damit gilt `abs(dot) ≤ (639+479)·256=286.208`. Das Skalarprodukt direkt mit den Q8-Positionen wäre nicht 24-Bit-sicher. |
| [`title_init()`](../src/main.c#L256-L264) | Richtung × Geschwindigkeit höchstens `256·120=30.720`, danach durch 256 geteilt. Positionen und Wrap wie im Spiel. |
| [`render_pixel()`](../src/main.c#L183-L199) | `int32_t` Q8 → `int` in [−8.388.608, 8.388.607]. Korrektur um +1 nur bei negativem ganzzahligem Anteil und Rest ≠ 0. [Nachweis und Tests](RENDERER.md#arithmetik-und-maschinencode). |
| Quadratabstände | Selbst die Halbdistanzen **in Pixeln** ergeben nur `320²+240²=160.000`. Dagegen allein `81.920²` in Q8 überschreitet sogar signed 32 Bit. Auch `50²·256²=163.840.000` passt nicht in 24 Bit. Erst kürzen, dann quadrieren. |

### Autopilot

Der Autopilot faltet bereits auf Q8-Ebene. Diese eigene Reihenfolge ist bei einer reinen Typänderung ebenfalls zu erhalten.

| Funktion | Zwischenwerte und Grenzen |
|---|---|
| [`wrap()`, `magnitude()`](../src/autopilot.c#L5-L6) | `span/2` ist 81.920 / 61.440. Rückgabe einschließlich beider Enden. `max + min/2` auf gefalteten Pixelwerten höchstens 440, bei den aktuellen Schiffsgeschwindigkeiten höchstens 1.536. Betragsbildung erreicht nie `INT24_MIN`. |
| [`aim()`](../src/autopilot.c#L11-L33) | Ausgangsdifferenz nach Fold höchstens 81.920 / 61.440. Relativgeschwindigkeit zu Asteroid/UFO höchstens `1.088+1.024=2.112` bzw. `384+1.024=1.408`. Erste Flugzeit höchstens `440/8=55`. Vor **jeder** Multiplikation `t ≤ 85`. Produkte bis 179.520 / 119.680, Summen bis 261.440 / 181.120. |
| `aim()`, Verfeinerung und Richtung | Nach Division maximal 1.021 / 707 Pixel; Norm höchstens 1.374 und neuer ungekappter Zeitwert höchstens 171. Das nächste Produkt ist wieder gekappt. `abs(dot) ≤ (1.021+707)·256 = 442.368`. UFO-Bonus 48 und `best=32767` passen. |
| [`assess()`](../src/autopilot.c#L51-L73) | Einschließlich Feindschüssen `abs(vrel) ≤ 1.280+1.024=2.304` pro Achse. `sx/sy ≤ 34.560` im Betrag, `abs(vrel)·horizon ≤ 207.360` bei höchstens 90 Ticks. Abweisungsgrenze `r+24+810 ≤ 870` Pixel (konservativ `r≤36`). |
| `assess()`, letzte Iteration | Die Schleife erhöht `x/y` noch **nach** der Probe bei 90, intern also bis 105 Ticks. Maxima `81.920+105·2.304=323.840` / `61.440+105·2.304=303.360`. Während des Faltens werden diese Beträge nur kleiner. Bei sehr kurzen Geschosslebensdauern ist der Horizont geringer. |
| `assess()`, Kosten und Notfall | Norm höchstens 440; `t/4 ≤ 22`. Die Quadrate entstehen nach den Achsentests (`r ≤ 36`, Summe höchstens 2.592). Ausweichvektoren liegen in ±320 / ±240 Pixeln; Ersatz `vrel/16` höchstens 144, sonst Fallback 1. |
| [`evade_plan()`, `auto_control()`](../src/autopilot.c#L74-L119) | Ausweich-Skalarprodukt im Betrag höchstens `(320+240)·256=143.360`. Winkel, Differenzen, Richtungsmaske und Wartezeiten sind klein. **Nicht** unverändert in 24 Bit übernehmen: `dotbest=-2147483647L` in `aim()` und `evade_plan()`. In `update_ufo()` verwendet Stage 2 deshalb `INT_MIN`. |

### Empfehlung

* **Umgesetzt:** 24-Bit-Differenzen im Kollisionskern, [lokale 24-Bit-Spielphysik](NATIVE24.md) und [Q8-Pixelumrechnung](RENDERER.md#arithmetik-und-maschinencode). Die ABI und die 32-Bit-Positionen bleiben erhalten. Die ADL-Implementierung setzt `x` an Offset 0 und `y` an Offset 4 voraus; [statische Assertions](../include/hit.h) prüfen dies. Die Pixelumrechnung liest drei Bytes ab dem zweiten Positionsbyte und setzt ebenfalls das aktuelle Vier-Byte-Format voraus.
* **Später:** 24-Bit-Positionen und Prognosezwischenwerte sind bei diesen Invarianten rechnerisch möglich. Signed-Typen und Konstanten durchgängig prüfen: `256L`, `640L`, `int32_t`-Casts und unsigned-Horizonte können Ausdrücke verbreitern oder Vorzeichen ändern. Für `abs(v)·horizon` ist der unsigned-Fall nur wegen des nichtnegativen Operanden unkritisch. Host-`int` simuliert keine 24-Bit-Überläufe.
* Ein reiner Layoutwechsel spart auf dem Ziel 2 Bytes pro `Body`: bei `28+4+16+2+1+6+5=62` Einträgen maximal **124 Bytes** in den statischen Körpern bei gleicher Packung. Der Nutzen müsste aus schnellerer Arithmetik kommen. Separate Auswertung gegen identische Tick-Traces und neue ASM-Offsets erforderlich.
* Timer, Score und andere unabhängige 32-Bit-Zähler bleiben außerhalb dieser Aussage. Neue Kräfte, höhere Geschwindigkeiten, andere Spielfeldgröße oder längere Prognosen erfordern eine erneute Bereichsprüfung.
