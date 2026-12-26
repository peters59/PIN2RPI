import sys,pickle; sys.path.insert(0,'tools')
from gbr import *
from shapely import STRtree
import networkx as nx
lay={}
for L in('GTL','GBL'):
    ap,st,fl,rg=parse('gerb/pin2rpi.'+L)
    g=[LineString(s).buffer(ap[c][1][0]/2) if s[0]!=s[-1] or len(s)>2 else Point(s[0]).buffer(ap[c][1][0]/2) for c,s in st if ap[c][1][0]>0]
    g+=[shape(ap,c,x,y) for c,x,y in fl]+[Polygon(p).buffer(0) for p in rg]
    u=unary_union(g); lay[L]=list(u.geoms)
    print(L,len(st),len(fl),len(rg),'islands',len(lay[L]), 'zero-width',sum(ap[c][1][0]==0 for c,_ in st))
G=nx.Graph(); D=drills('gerb/pin2rpi.TXT')
tr={L:STRtree(lay[L]) for L in lay}
for i,(x,y,d,t) in enumerate(D):
    G.add_node(('h',i))
    for L in lay:
        ring=Point(x,y).buffer(d/2+3)
        for j in tr[L].query(ring,predicate='intersects'): G.add_edge(('h',i),(L,int(j)))
for L in lay:
    for j in range(len(lay[L])): G.add_node((L,j))
comps=sorted(nx.connected_components(G),key=lambda c:-sum(n[0]=='h' for n in c))
net={};
for k,c in enumerate(comps):
    for n in c: net[n]=k
print('nets',len(comps)); print([sum(n[0]=='h' for n in c) for c in comps][:60])
print('single hole',sum(sum(n[0]=='h' for n in c)==1 for c in comps),'no hole',sum(all(n[0]!='h' for n in c) for c in comps))
pickle.dump((lay,D,net),open('out/nets.pkl','wb'))
