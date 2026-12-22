# setflag regression test

MIT licensed; see ../../LICENSES/MIT.txt. Run `./build.sh` with AgonDev 0.23. The script copies the helper from the sibling `agonruntime-addon` repository. Set `AGONRUNTIME_ADDON_DIR` to an absolute path for another checkout. Transfer `bin/setflag-test.bin` and LOAD/RUN it. Expect revision 003 and PASS: 256 flag/register probes + 243 comparison cases. Increment the revision for each candidate. Inspect the map for `obj/setflag.o` and ensure `libagon.a(setflag.o)` is absent.

The probe checks A, documented F bits, HL, BC, DE, IX and IY. Bits 3 and 5 are masked. Successful return exercises stack balance; SP is not independently measured. Alternate registers and interrupt state are not explicitly checked. Signed volatile 16/24/32-bit comparisons use sorted-index expectations. The test executable links the AgonDev runtime, which has separate licensing.
