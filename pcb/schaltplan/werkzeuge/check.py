import re,json,sys
from collections import defaultdict
exp=json.load(open('out/expected.json')); s=open(sys.argv[1],encoding='utf-8').read(); got={}
for m in re.finditer(r'\(net\s+\(code "?(\d+)"?\)(.*?)(?=\(net\s+\(code|\Z)',s,re.S):
    for r,p in re.findall(r'\(ref "([^"]+)"\)\s*\(pin "([^"]+)"\)',m[2]): got[r+'.'+p]=m[1]
def part(d):
    g=defaultdict(set)
    for k,v in d.items(): g[v].add(k)
    return {frozenset(x) for x in g.values()}
a,b=part(exp),part(got); print('pins exp',len(exp),'got',len(got),'| nets exp',len(a),'got',len(b),'| only gerber',len(a-b),'only schematic',len(b-a))
print('pins missing',sorted(set(exp)-set(got))[:20],'extra',sorted(set(got)-set(exp))[:20])
for x in list(a-b)[:6]: print('G',sorted(x)[:14])
for x in list(b-a)[:6]: print('S',sorted(x)[:14])
