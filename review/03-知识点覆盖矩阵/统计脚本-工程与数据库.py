import re,sys,glob,os,collections
STATES=['完整覆盖','基本覆盖','部分覆盖','仅有提及','完全缺失','存在错误','暂时无法验证']
files=sorted(f for f in glob.glob('[H-O]-*.md'))
tot=collections.Counter(); cls=collections.Counter(); pri=collections.Counter(); bad=[]
per={}
for f in files:
    c=collections.Counter(); k=collections.Counter(); pr=collections.Counter(); n=0
    for line in open(f,encoding='utf-8'):
        if not re.match(r'^\| [H-O][0-9]+ \|',line): continue
        cells=[x.strip() for x in line.rstrip('\n').split('|')]
        if len(cells)!=11: bad.append((f,cells[1],'列数',len(cells))); continue
        rid,_,h,i,_,st,lack,sug,p=cells[1:10]
        n+=1
        if st not in STATES: bad.append((f,rid,'状态',st))
        if p not in ('P0','P1','P2','P3','—'): bad.append((f,rid,'优先级',p))
        if (st=='完整覆盖')!=(p=='—'): bad.append((f,rid,'完整覆盖与优先级不一致',st+p))
        c[st]+=1; pr[p]+=1
        hh=bool(re.search(r'H-[A-Z]+-[0-9]|H-[A-Z]+ 一节|H 清单',h)); ii=bool(re.search(r'I-[A-Z]+-[0-9]|I-[A-Z]+ 一节|I 清单|清单 1\.4',i))
        if hh: k['H']+=1
        if ii: k['I']+=1
        if hh and ii: k['HI']+=1
        if not hh and not ii:
            k['N']+=1
            if p in('P0','P1'): bad.append((f,rid,'仅前置或可选却高于P2',p))
    per[f]=(n,c,k,pr); tot+=c; cls+=k; pri+=pr
if '--fill' in sys.argv:
    for f,(n,c,k,pr) in per.items():
        s=open(f,encoding='utf-8').read()
        line='本文件共 %d 行。状态计数（脚本从下表数出）：'%n+'，'.join('%s %d'%(x,c[x]) for x in STATES)+'。优先级计数：P0 %d，P1 %d，P2 %d，P3 %d。'%(pr['P0'],pr['P1'],pr['P2'],pr['P3'])
        s2=re.sub(r'^本文件(状态计数见|共 \d+ 行。).*$',line,s,count=1,flags=re.M)
        assert s2!=s or line in s,f
        open(f,'w',encoding='utf-8').write(s2)
print('| 文件 | 行数 | '+' | '.join(STATES)+' | Hector 需要 | Infinity 需要 | 两者都需要 | 仅前置或可选 | P0 | P1 | P2 | P3 |')
print('|'+' --- |'*17)
N=0
for f,(n,c,k,pr) in per.items():
    N+=n
    print('| `%s` | %d | '%(f,n)+' | '.join(str(c[x]) for x in STATES)+' | %d | %d | %d | %d | %d | %d | %d | %d |'%(k['H'],k['I'],k['HI'],k['N'],pr['P0'],pr['P1'],pr['P2'],pr['P3']))
print('| 合计 | %d | '%N+' | '.join(str(tot[x]) for x in STATES)+' | %d | %d | %d | %d | %d | %d | %d | %d |'%(cls['H'],cls['I'],cls['HI'],cls['N'],pri['P0'],pri['P1'],pri['P2'],pri['P3']))
app=N-tot['完全缺失']-tot['暂时无法验证']; ok=tot['完整覆盖']+tot['基本覆盖']
print('出现率 %d/%d = %.1f%%'%(app,N,100*app/N)); print('达标率 %d/%d = %.1f%%'%(ok,N,100*ok/N))
print('问题行:',bad)
