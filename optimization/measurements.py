#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Summarize transcribed Console8 rows from repeated runs of ONE binary."""
import argparse
import csv
from pathlib import Path
import re
from statistics import median
import sys
from vectors import N, NAMES


def parse(path):
    rows = {}
    for line in path.read_text().splitlines():
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        # A manually typed row may omit padding between the label and values.
        match = re.match(r'^(field|mixed|xmiss|ymiss|close|seams|16|24|32)\s*(.*)$',
                         line.strip())
        if not match:
            raise ValueError(f'{path}: unexpected row: {line}')
        label, data = match.groups()
        if label in rows or not re.fullmatch(r'(?:\s*\d{1,4}/\d{5}){7}', data):
            raise ValueError(f'{path}: duplicate row or invalid cells: {line}')
        cells = [(int(t),int(b)) for t,b in re.findall(r'(\d{1,4})/(\d{5})',data)]
        if any(t < 240 or not 1 <= b <= 65535 for t,b in cells):
            raise ValueError(f'{path}: invalid ticks or batch count: {line}')
        rows[label] = [ticks/(N*batches) for ticks,batches in cells]
    if set(rows) != set((*NAMES,'16','24','32')):
        raise ValueError(f'{path}: expected all nine rows')
    return rows


def summarize(runs, hz, level=None):
    model = {}
    if level:
        with (Path(__file__).parent/'results/cpu.csv').open() as f:
            model = {(row['case'],row['kernel']):int(row['batch_256'])/256
                     for row in csv.DictReader(f) if row['level']==level and row['batch_256']}
    out = csv.writer(sys.stdout,lineterminator='\n')
    out.writerow(['row','method','runs','ticks_per_1000_min','median','max',
                  'median_net_per_1000','median_raw_speedup'] +
                 (['median_us_per_call'] if hz else []) +
                 (['model_cycles_per_call','model_speedup','speedup_delta_pct'] if level else []))
    for label in (*NAMES,'16','24','32'):
        methods = (('empty','ref','bias','early','native','combo','adl') if label in NAMES
                   else ('empty','sdiv','udiv','raw','ushift','bias','mag'))
        rows = [run[label] for run in runs]
        if level:
            if label in NAMES:
                costs = [model[label,'hit_'+m] for m in methods]
            else:
                kernels = ('s_empty','s_div','u_div','s_raw','u_shift','s_bias','s_mag')
                costs = [model['scalar',m[0]+label+m[1:]] for m in kernels]
        for i,method in enumerate(methods):
            raw = [row[i] for row in rows]
            net = median(row[i]-row[0] for row in rows)
            speedup = median(row[1]/row[i] for row in rows)
            extra = []
            if level:
                predicted = costs[1]/costs[i]
                extra = [f'{costs[i]:.4f}',f'{predicted:.3f}' if i else '',
                         f'{100*(speedup/predicted-1):.3f}' if i else '']
            out.writerow([label,method,len(runs)] +
                         [f'{v*1000:.5f}' for v in (min(raw),median(raw),max(raw),net)] +
                         [f'{speedup:.3f}' if i else ''] +
                         ([f'{median(raw)*1e6/hz:.4f}'] if hz else []) + extra)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--hz',type=float,help='independently calibrated MOS ticks/second')
    parser.add_argument('--model',choices=['Oz','Os','O2','O3'],help='compare with CPU batch costs')
    parser.add_argument('files',type=Path,nargs='+')
    args = parser.parse_args()
    if args.hz is not None and not 0 < args.hz < float('inf'):
        parser.error('expected a positive, finite clock rate')
    summarize([parse(p) for p in args.files],args.hz,args.model)
