import sys,io,contextlib,re; sys.path.insert(0,'tools')
with contextlib.redirect_stdout(io.StringIO()): 
    from parts import *
print('left',[(a,b,t,n) for a,b,t,n in left if t!='T10'])
fw={}
for l in open('repo/PIN2RPI/stm32f4_src/lib/stm32_pin.c',errors='ignore'):
    m=re.match(r'\s*\{(\w+)\s*,GPIO(\w),GPIO_Pin_(\d+),(IN|OUT)',l)
    if m: fw['P%s%s'%(m[2],m[3])]=m[1]+('<' if m[4]=='IN' else '>')
fw['PA8']='I2C_SCL';fw['PC9']='I2C_SDA'
mcu={}
for H,S,rv in(('H1raw',S1,1),('H2raw',S2,1),('H3raw',S3,0)):
    n=len(S)//2
    for i,s in enumerate(S):
        r,c=divmod(i,2); r=n-1-r if rv else r
        k=(H,2*r+c+1); mcu[k]=(H[:2]+'.%d'%(i+1),s)
N=defaultdict(list)
for k,v in pins.items():
    if k in mcu: N[v].append('MCU:%s%s'%(mcu[k][1],'='+fw[mcu[k][1]] if mcu[k][1] in fw else ''))
    else: N[v].append('%s.%d'%k)
if __name__=='__main__':
    for v in sorted(N): 
        if v>2 and len(N[v])>1: print(v,'  '.join(sorted(N[v])))
    print('SINGLE',[ (v,x[0]) for v,x in sorted(N.items()) if len(x)==1])
    for v in(0,1,2): print(v,'  '.join(sorted(N[v])))
    miss=[f for f in fw if not any(x.startswith('MCU:'+f+'=') for l in N.values() for x in l)]; print('fw pins not on header',miss)
