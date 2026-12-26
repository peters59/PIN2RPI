"""Vergleicht die Daten mit R99 mit den bereinigten:  verify_r99.py <bereinigt> <mit R99>"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from gbr import *
from shapely import STRtree
import networkx as nx
A,B=sys.argv[1]+'/pin2rpi',sys.argv[2]+'/pin2rpi'
P1,P2=(1700.0,10709.97),(1700.0,11209.97); near=unary_union([Point(P1).buffer(64.5),Point(P2).buffer(64.5)])
def shp(f):
    ap,st,fl,_=parse(f)
    return unary_union([(LineString(s) if len(set(s))>1 else Point(s[0])).buffer(ap[c][1][0]/2,32) for c,s in st if ap[c][1][0]>0]+[shape(ap,c,x,y) for c,x,y in fl])
def dr(b):
    o=[]
    for n in('-PTH.drl','-NPTH.drl'):
        t={};c=None
        for l in open(b+n):
            m=re.match(r'(T\d+)C([\d.]+)',l)
            if m: t[m[1]]=float(m[2])*1000; continue
            if re.match(r'T\d+$',l.strip()): c=l.strip()
            m=re.match(r'X([\d.]+)Y([\d.]+)',l)
            if m: o.append((round(float(m[1])*1000,2),round(float(m[2])*1000,2),round(t[c],2)))
    return sorted(o)
Da,Db=dr(A),dr(B); print('drills',len(Da),len(Db),'new',sorted(set(Db)-set(Da)),'missing',len(set(Da)-set(Db)))
la,lb={},{}
for e in('GTL','GBL','GTS','GBS','GTO'):
    a,b=shp(A+'.'+e),shp(B+'.'+e); d=a.symmetric_difference(b); far=d.difference(near.buffer(1) if e!='GTO' else box(1640,10700,1760,11220)).buffer(-.05).area
    print(e,'changed area %.0f, outside R99 %.2f sq mil'%(d.area,far))
    if e[2]=='L': la[e],lb[e]=list(a.geoms),list(b.geoms); print('   islands',len(la[e]),'->',len(lb[e]))
def nets(L,D):
    G=nx.Graph()
    for k in L:
        T=STRtree(L[k])
        for x,y,d in D:
            G.add_node((x,y))
            for j in T.query(Point(x,y).buffer(d/2+3),predicate='intersects'): G.add_edge((x,y),(k,int(j)))
    return {frozenset(n for n in c if not isinstance(n[0],str)) for c in nx.connected_components(G)}-{frozenset()}
na,nb=nets(la,Da),nets(lb,Db); new={P1,P2}
print('nets',len(na),len(nb),'same without R99:',{frozenset(n-new) for n in nb}==na)
for n,p in(('pad 1',P1),('pad 2',P2)):
    s=next(q for q in nb if p in q); print(n,'net has',len(s),'holes',sorted(s) if len(s)<6 else 'GND: '+str((1241.28,10609.97) in s))
for e in lb:
    T=STRtree(lb[e]); m=[]
    for i,p in enumerate(lb[e]):
        if p.distance(near)>20: continue
        for j in T.query(p.buffer(15)):
            if j!=i: m.append((round(p.intersection(near.buffer(60)).distance(lb[e][j].intersection(near.buffer(60))),2) if p.intersects(near.buffer(60)) and lb[e][j].intersects(near.buffer(60)) else 99))
    print(e,'smallest gap around R99 %.2f mil'%min(m))
