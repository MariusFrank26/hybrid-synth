import re,sys,collections,json
src=open('Source/FactoryPresets.h',encoding='utf8').read()
P=[]
for m in re.finditer(r'\{ "([^"]*)", "([^"]*)", "([^"]*)", "([^"]*)"',src):
    n,t,tg,sp=m.groups()
    d={}
    for kv in sp.split(';'):
        if '=' in kv:
            k,v=kv.split('=',1); d[k]=v
    P.append((n,t,tg.split(),d))
def f(d,k,df=0.0):
    try: return float(re.sub('[a-zA-Z]+$','',d[k]))
    except: return df
rows=[]
for n,t,tg,d in P:
    drv=f(d,'m_drive')
    fxd=0
    for i in range(1,6):
        if d.get(f'x{i}_type')=='7' and d.get(f'x{i}_on')=='1': fxd=max(fxd,f(d,f'x{i}_k1'))
    a=d.get('s_a','');b=d.get('s_b','')
    rows.append(dict(n=n,t=t,tags=tg,drv=drv,fxd=fxd,a=a,b=b,morph=f(d,'s_morph'),o1=d.get('mx_o1'),res=f(d,'f_res')))
json.dump(rows,open('/tmp/audit.json','w'))
print(len(rows))
print('drive>0.4',sum(r['drv']>0.4 for r in rows),'drive>0.6',sum(r['drv']>0.6 for r in rows),'fxdrive>0.6',sum(r['fxd']>0.6 for r in rows))
c=collections.Counter(r['b'] for r in rows); print(c.most_common(40))
print(collections.Counter(r['t'] for r in rows))
print(collections.Counter(w for r in rows for w in r['tags']).most_common(40))
