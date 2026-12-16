/* SPDX-License-Identifier: GPL-3.0-or-later
 * No headers, SDK or linker required. eZ80 ADL: int = 24, long = 32 bits.
 */
long div256(long x) { return x / 256L; }
int delta(long a, long b) { return (int)((a - b) / 256L); }
unsigned long logical(unsigned long x) { return x / 256UL; }
int native(int x) { return x / 256; }
long bias(long x) { return (x + (x < 0 ? 255L : 0L)) >> 8; }
