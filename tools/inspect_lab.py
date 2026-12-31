"""Summarise repeated Ashen Crowns runs without mixing backends or resolutions."""
import argparse
import csv
from collections import defaultdict
from statistics import median
from pathlib import Path

def read(path):
    groups=defaultdict(list)
    with path.open(encoding='utf-8-sig', newline='') as stream:
        for row in csv.DictReader(stream):
            groups[row['backend'],row['scene'],row['width'],row['height'],row['frames'],row['version']].append(row)
    if not groups:
        raise ValueError('No measurements')
    seen={}
    for key,rows in sorted(groups.items()):
        if len(set(r['repeat'] for r in rows))!=len(rows):
            raise ValueError('Duplicate run '+repr(key))
        stats={}
        for field in ('fps','p50_ms','p95_ms','p99_ms','max_ms','cpu_s','cpu_percent','peak_kib',
                      'update_p95_ms','render_p95_ms','present_p95_ms','gl_draw_median_ms','upload_peak_bytes'):
            values=[float(r[field]) for r in rows if float(r[field])>=0]
            reduce=max if field in ('max_ms','peak_kib','upload_peak_bytes') else median
            stats[field]=round(reduce(values),4) if values else ''
        stats['fps_change_pct']=''
        stats['p95_change_pct']=''
        if key[-1]=='27' and key[:-1] in seen:
            baseline=seen[key[:-1]]
            for metric,label in [('fps','fps'),('p95_ms','p95')]:
                if baseline[metric]>0:
                    stats[label+'_change_pct']=round(100*(stats[metric]/baseline[metric]-1),2)
        if key[-1]=='26':
            seen[key[:-1]]=stats
        yield dict(zip(('backend','scene','width','height','frames','version'),key),runs=len(rows),**stats)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv',type=Path)
    args=parser.parse_args()
    rows=list(read(args.csv))
    with args.csv.with_name(args.csv.stem+'-summary.csv').open('x',newline='') as dest:
        writer=csv.DictWriter(dest,fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
