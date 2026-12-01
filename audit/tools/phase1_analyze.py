import csv,glob,sys,statistics as st
pat=sys.argv[1]
rows=[]
for f in sorted(glob.glob(pat)):
    r=list(csv.DictReader(open(f)))
    if not r: continue
    last=r[-1]; tpy=43200
    peak=max(int(x['living']) for x in r)
    minliving_after10=min((int(x['living']) for x in r if int(x['tick'])>10*tpy),default=None)
    wl=[int(x['wildlife']) for x in r]; fish=[int(x['fish']) for x in r]
    wl0=next((int(x['tick'])/tpy for x in r if int(x['wildlife'])==0),None)
    births=int(last['births']); deaths=int(last['deaths'])
    c={k:int(last[k]) for k in ['starvation','dehydration','old_age','childbirth','disease','parental_childbirth','under2_deaths']}
    disc_first=None
    rows.append(dict(seed=last['requested_seed'],status=last['status'],years=round(int(last['tick'])/tpy,1),living=int(last['living']),peak=peak,
        births=births,deaths=deaths,u2=c['under2_deaths'],starv=c['starvation'],dehyd=c['dehydration'],old=c['old_age'],
        birth_d=c['childbirth'],disease=c['disease'],parental=c['parental_childbirth'],wild_start=wl[0],wild_end=wl[-1],wild_zero_yr=wl0,fish_end=fish[-1],disc=last['discoveries'],elders=int(last['elders'])))
w=csv.DictWriter(sys.stdout,fieldnames=list(rows[0].keys()));w.writeheader();[w.writerow(x) for x in rows]
D=sum(x['deaths'] for x in rows) or 1
print("N",len(rows),"status",{s:sum(1 for x in rows if x['status']==s) for s in set(x['status'] for x in rows)})
print("median years",st.median(x['years'] for x in rows),"median peak",st.median(x['peak'] for x in rows))
for k in ['u2','starv','dehyd','old','birth_d','disease','parental']: print(k, round(100*sum(x[k] for x in rows)/D,1),'% of deaths')
print("wildlife extinct runs",sum(1 for x in rows if x['wild_end']==0), "fish extinct",sum(1 for x in rows if x['fish_end']==0))
print("runs with any elder at end",sum(1 for x in rows if x['elders']>0))
