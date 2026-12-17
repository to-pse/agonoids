# Division durch Zweierpotenzen auf dem eZ80

[Status](STATUS.md) · [Quelltext der Proben](probes.c) · [Größen und Aufrufstellen](results/codegen.csv) · [CPU-Modell](results/cpu.csv) · [Issue-Entwurf](ISSUE.md)

## Nachgewiesene Compilerentscheidungen

AgonDev 0.23, `ez80-none-elf-clang` 15.0.7, Revision `c76386c0083e6a6236ff774275227e2389f85538`, ADL. Für jede Optimierungsstufe wurden die gleichen C-Übersetzungseinheiten ohne LTO übersetzt. Die Messschleifen und der Testtreiber bleiben bei `-Oz`. Die Bezeichnungen `16/24/32` beziehen sich auf Eingabe- und Rückgabetyp; die C-Promotions (insbesondere von `short` nach `int`) bleiben wirksam. Für das Ergebnis ist der erzeugte Zielcode maßgeblich.

Die [C-Referenz von `hit()`](../src/main.c#L101) subtrahiert zwei `int32_t`, dividiert durch `256L` und konvertiert **danach** nach `int` (24 Bit). Das Minimalbeispiel [`delta()`](repro.c) zeigt dieselbe Reihenfolge. Der erzeugte IR enthält bei allen vier Stufen:

```llvm
%3 = sub nsw i32 %0, %1
%4 = sdiv i32 %3, 256
%5 = trunc i32 %4 to i24
```

In `build/agon-Oz.mir` steht nach dem Z80-Pre-Legalizer-Combiner noch `G_SDIV` mit einer `G_CONSTANT i32 256`. Unmittelbar nach dem GlobalISel-Legalizer steht dort `CALL24 &_ldivs`. Dagegen ist die unsigned-Probe bereits im LLVM-IR ein `lshr i32 …, 8`; im Maschinen-IR wird daraus `G_LSHR`, dann `CALL24 &_lshru`. Das zweite Unterstrichzeichen entsteht beim Ausgeben des Assemblers.

Das passt zu den Regeln in [Z80LegalizerInfo.cpp:183–185](https://github.com/AgonPlatform/agon-llvm-project/blob/c76386c0083e6a6236ff774275227e2389f85538/llvm/lib/Target/Z80/GISel/Z80LegalizerInfo.cpp#L183-L185) (`libcallFor`) und der [Libcall-Zuordnung](https://github.com/AgonPlatform/agon-llvm-project/blob/c76386c0083e6a6236ff774275227e2389f85538/llvm/lib/Target/Z80/Z80ISelLowering.cpp#L127-L136). Beim Legalizer ist es für die einfache Konstantenoptimierung zu spät, wenn vorher kein passendes Combine gegriffen hat.

`-Oz`, `-Os`, `-O2` und `-O3` zeigen **alle** die allgemeinen signed-Divisionsaufrufe, auch für 2, 16 und 1024. Es gibt keinen Beleg dafür, dass allein `-Oz` die Umwandlung verhindert. Eine bewusste Kostenentscheidung der Maintainer lässt sich daraus nicht ableiten. Bei `-O2/-O3` entfällt z. B. häufig `__frameset0`, aber die Division bleibt.

### Zweiter Compiler

Der Vergleich wurde mit dem ausführbaren **CEdev-Clang 22.1.8**, Revision `ea221f883da3af00c187694da75b4b5ba62c2dd6`, Target `ez80`, durchgeführt. Linux-Nightly `ez80-clang-link_ubuntu_nightly.zip` (ZIP-Zeitstempel 2026-11-21, SHA-256 `ce9e1e8262fc5654005956d40f16d959707750ccf139d1ca9141d4c6dfc15a0a`), x86-64 unter QEMU-User auf dem ARM64-Host. Der [Nightly-Link](https://github.com/CE-Programming/llvm-project/releases/tag/nightly) ist veränderlich; die Revision ist entscheidend.

Die **Aufruflisten aller fünf Repro-Funktionen** stimmen bei allen vier Stufen überein: [AgonDev](results/agon-repro.csv), [CEdev](results/ce-repro.csv). Auch das neuere [CEdev-Lowering](https://github.com/CE-Programming/llvm-project/blob/ea221f883da3af00c187694da75b4b5ba62c2dd6/llvm/lib/Target/Z80/GISel/Z80LegalizerInfo.cpp#L275-L283) behandelt verbleibendes `G_SDIV` per Libcall. Der Befund betrifft diesen getesteten Stand und diese Eingaben. CEdev wurde nur für `-S` benutzt, weder dessen C-ABI noch seine Runtime wurden in die Agon-Binaries gemischt.

## Statischer Aufwand

Die folgende Tabelle zählt Bytes im **Funktionssymbol** (ELF `nm -S`), einschließlich Prolog und Rückkehr. Pro Feld `-Oz / -Os / -O2 / -O3`. Die generierten Disassemblies liegen unter `build/*.dis`. Der CSV-Wert `sites` zählt direkte statische Runtime-Relokationen, auch bedingte Aufrufe; er ist keine dynamische Aufrufzahl.

| Variante | Bytes | Wesentliche Aufrufe |
|---|---:|---|
| `hit_ref` | 351 / 351 / 336 / 336 | 2× `__lsub`, 2× `__ldivs`, bis zu 3× `__imulu` |
| `hit_bias` | 437 / 437 / 426 / 443 | je Achse `__lsub`, `__lcmpzero`, `__ladd`, `__lshru` |
| `hit_early` | 338 / 338 / 356 / 356 | nur bei akzeptiertem X zweite Division |
| `hit_native` | 332 / 332 / 318 / 318 | 2× `__idivs` |
| `hit_combo` | 223 / 223 / 227 / 228 | je geprüfter Achse `__ixor`, `__ishru`; bis zu 3× `__imulu` |
| `hit_adl` | 174 / 174 / 174 / 174 | keine; drei `MLT` im Kreistest |
| `s16_div` | 18 / 18 / 19 / 19 | `__sdivs` |
| `s24_div` | 18 / 18 / 19 / 19 | `__idivs` |
| `s32_div` | 22 / 22 / 23 / 23 | `__ldivs` |
| `s32_bias` | 68 / 68 / 73 / 73 | `__lcmpzero`, `__ladd`, `__lshrs` |
| `s32_adl` | 30 / 30 / 30 / 30 | keine |

Beim `hit_bias` kann ein logischer 32-Bit-Shift die benötigten unteren 24 Bits liefern, da nur diese danach verwendet werden. Die Vollbreitenprobe `s32_bias` benötigt das Vorzeichen und benutzt einen arithmetischen Shift. `u16_div` durch 256 wird bei `-Oz` nach dem Laden von DE bereits zu `ld h,0; ld l,d`. `u24_div` und `u32_div` rufen dagegen Shift-Hilfen auf.

### Laufzeitbibliothek und statische Abschätzung

* `__ldivs` normalisiert die Vorzeichen, ruft `__ldivu` und darüber [`__ldvrmu`](https://github.com/AgonPlatform/agondev/blob/v0.23/src/lib/libclang/ldvrmu.src#L19-L40) auf. Der Divisor 256 hat keinen Sonderpfad. Für 32 Schleifendurchläufe fallen je 10 feste und ggf. 3 zusätzliche Befehle an: **320–416 dynamische Instruktionen allein im inneren Schleifenteil**, zuzüglich Aufruf-, Vorzeichen- und Registerarbeit. Das sind keine Taktzahlen.
* Für 24 Bit arbeitet [`__idvrmu`](https://github.com/AgonPlatform/agondev/blob/v0.23/src/lib/libclang/idvrmu.src) mit 24 Runden; der 16-Bit-Pfad steigt über [`__sdvrmu`](https://github.com/AgonPlatform/agondev/blob/v0.23/src/lib/libclang/sdvrmu.src) mit 16 Runden ein.
* `__lshru` und `__lshrs` teilen sich einen Schleifenkörper und benötigen bei `>>8` acht Einzelschritte. [`__ishru`/`__ishrs`](https://github.com/AgonPlatform/agondev/blob/v0.23/src/lib/libclang/ishrs.src) behandeln Verschiebungen ab acht Bits gesondert. Ein Shift ist auf dieser Plattform nicht automatisch eine einzelne Instruktion.
* `build/hit-Oz.map` weist für `ldivs.o` 24, `ldivs_lrems_common.o` 17, `ldivu.o` 16, `ldvrmu.o` 36 und `lneg.o` 13 Bytes `.text` aus, zusammen 106. `lshru.o` und `lshrs.o` umfassen zusammen 43 Bytes. Diese Kosten werden geteilt. Das Entfernen eines Aufrufs spart keine Runtime-Bytes, wenn ein anderer Nutzer denselben Helfer noch benötigt.
* Die strukturelle Obergrenze von 347 Paaren aus den [Spielschleifen](../src/main.c#L120-L166) (`4·28 + 4 + 28 + 6·28 + 1 + 6 + 28`) bedeutet bis zu 694 allgemeine 32-Bit-Divisionen bzw. 22.208 innere Divisionsrunden pro Tick. Bei ausschließlich X-Ablehnungen halbiert `early` die Zahl der Divisionen, `combo` und `adl` vermeiden sie vollständig. Das ist keine typische gemessene Spielsituation.

## Ausgeführte eZ80-Proben

Mittelwerte der **modellierten CPU-Zyklen**, je 128 Werte, isolierter Funktionsaufruf ab Eintritt bis einschließlich `ret`, inklusive aller Runtime-Helfer. Keine Console8-Zeiten. Das Busmodell und die vollständigen vier Stufen sind in [STATUS.md](STATUS.md) und [cpu.csv](results/cpu.csv) dokumentiert.

| Stufe / Breite | signed `/256` | unsigned `/256` | signed `>>8` roh | unsigned `>>8` | Bias | Betrag mit Vorzeichenrückgabe |
|---|---:|---:|---:|---:|---:|---:|
| `-Oz` 16 | 439,37 | 46 | 133 | 46 | 160,97 | 150,52 |
| `-Oz` 24 | 577,47 | 119 | 114 | 119 | 150,06 | 271,97 |
| `-Oz` 32 | 1.013,01 | 299 | 294 | 299 | 380,99 | 1.287,99 |
| `-O2` 16 | 415,37 | 22 | 109 | 22 | 134,00 | 100,02 |
| `-O2` 24 | 553,47 | 95 | 90 | 95 | 121,55 | 246,94 |
| `-O2` 32 | 989,01 | 275 | 270 | 275 | 355,99 | 1.272,99 |

Bei 32 Bit ist das Bilden des Betrags mit anschließender Wiederherstellung des Vorzeichens hier **langsamer** als die Division. Die generierte Folge enthält u. a. einen teuren `__lshrs` um 31 Bits. Das kann man nicht auf `hit_combo` übertragen: Dort reichen 24 Bit und der Betrag bleibt positiv.

`raw` dient als Negativkontrolle: `-1 >> 8` ist hier `-1`, `-1 / 256` ist `0`. `bias` korrigiert nur negative Werte vor dem arithmetischen Shift; die Addition kann nicht überlaufen. Ein arithmetischer Rechtsshift negativer Werte ist in C11 implementierungsabhängig. `mag` negiert im unsigned-Bereich, um auch den minimalen signed-Wert zu behandeln.

Bei `-Oz` beträgt der Mittelwert für signed 32 Bit bei `/2`, `/16`, `/256`, `/1024` etwa 1.003, 1.007, 1.013 und 1.016 Modellzyklen. Unsigned sind es 124, 199, 299 und 349. Das zeigt die weitgehend feste Divisionsarbeit gegenüber der Anzahl einzelner 32-Bit-Shift-Schritte.

Der separat assemblierte Vorschlag [`s32_adl`](hit_adl.asm) benötigt 30 Bytes und im selben Modell 27–43 Zyklen (Mittel 33,77). Er liest die drei oberen Bytes eines **bereits auf dem Stack liegenden** Arguments direkt. Das ist ein belegtes Optimierungspotenzial für diese Funktion, keine allgemeine Zeitgarantie für einen bereits in Registern befindlichen Zwischenwert aus `hit()`.

## Ist ein Compiler-Feature realistisch?

Ja. Der zweckmäßige erste Versuch wäre ein **Z80-Combine vor der Legalisierung** für `G_SDIV` mit positivem konstantem Divisor `2^k`. Dort sind Breite und Konstante noch bekannt. Der generische Legalizer-Eintrag allein ist kein ausreichender Ort für eine Kostenentscheidung über den konkreten Divisor. Zwei korrekte Formen:

1. `ashr(x + select(x < 0, 2^k - 1, 0), k)`. Einfach zu testen, benötigt hier aber auch bei konstantem Shift häufig Runtime-Code.
2. `ashr(x,k) + (x < 0 && (x & (2^k - 1)) != 0)`. Besonders für `k=8` günstig: oberes Byte vorzeichenerweitern, unteres Byte auf Rest prüfen. Wird nur das niedrige 24-Bit-Ergebnis benötigt, entfällt die Erweiterung. Keine Korrektur bei erwiesen nichtnegativem Dividenden oder exakter Division. Signed-Minimum muss ohne negierenden Überlauf funktionieren.

Zunächst bei `-O2/-O3` einen spezialisierten Bytepfad mit Codegen-Tests für Stack- **und** Registeroperanden prüfen. Bei `-Os/-Oz` zwischen wiederholter Inline-Sequenz und geteilter Hilfe abwägen. Ein neuer Runtime-Helfer etwa für `/256` könnte kleiner sein, erfordert aber abgestimmte Compiler- und Bibliotheksversionen; ein Test innerhalb des bestehenden allgemeinen Dividierers verteuert auch andere Eingaben. Ein CEdev-Wechsel allein löst den beobachteten Fall nicht. Für AGONOIDS ist der lokale Betragsweg in C unabhängig von diesem Feature verfügbar. Der [englische Entwurf](ISSUE.md) enthält den minimalen Fall und die ADL-Sequenz.

## Reproduktion

In `optimization/` erzeugt `make` die vier Stufen, `.dis`, `.ll`, `.mir`, `.s` und CSV-Dateien unter `build/`. Für den optionalen CEdev-Vergleich anschließend:

```sh
python3 -B codegen.py --ce /pfad/zu/ez80-clang
diff -u build/agon-repro.csv build/ce-repro.csv
```

`--ce` akzeptiert auch einen vollständigen Befehl mit QEMU-User und passendem x86-64-Dynamic-Loader. Für die verkürzte manuelle Prüfung:

```sh
ez80-none-elf-clang -O2 -S -emit-llvm repro.c -o -
ez80-none-elf-clang -O2 -S -mllvm -print-after=z80-prelegalizer-combiner \
  -mllvm -print-after=legalizer repro.c -o /dev/null
ez80-none-elf-clang -O2 -S repro.c -o -
ez80-none-elf-objdump -dr build/hit-Oz.o
```
