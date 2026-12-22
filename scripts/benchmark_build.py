#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Describe the selected Development link to AGONVEC's build generator."""
from pathlib import Path
from shlex import split
import sys


if __name__ == "__main__":
    (output, bindir, av, rt, cc, target, hit, modules, game_files, av_files, rt_files,
     flags, av_flags, hit_flags, bench_flags, asm, runtime, link) = sys.argv[1:]
    sys.path.insert(0, str(Path(av) / "tools"))
    from report_build import generate

    # runtime.mk compiles textformat separately from the other C members.
    rt_c = split(runtime)
    text = [f for f in rt_c if f != "-Oz"] + [
        "-DAGONDEV", "-O2", "-fno-builtin-printf", "-fno-builtin-snprintf"]
    spec = dict(
        components={
            "game": dict(root=".", files=game_files.split(),
                         version=["include/version.h", "AGONOIDS_VERSION"]),
            "agonvec": dict(root=av, files=av_files.split(),
                            version=["include/agonvec/version.h", "AGONVEC_VERSION"]),
            "runtime": dict(root=rt, files=rt_files.split(),
                            version=["runtime.mk", "AGONRUNTIME_ADDON_VERSION"]),
        },
        cc=cc, agondev_config="agondev-config", sdk_release="0.23",
        profile="development", target=target, modules=modules.split(),
        settings={"adl": "1", "hit": hit}, cflags=split(flags),
        object_flags={
            "av": split(av_flags),  # also options, highscore, vectorfont, main and benchmark
            "main": split(hit_flags), "bench": split(bench_flags),
            "asm": split(asm), "runtime": rt_c, "text": text,
            "rt_src": ["-march=ez80+full", "-I", rt + "/include"],
            "rt_asm": ["-march=ez80+full"],
        },
        link=split(link),
        paths={"sdk": Path(cc).resolve().parents[1], "obj": Path(output).parent, "bin": bindir})
    generate(spec, output)
