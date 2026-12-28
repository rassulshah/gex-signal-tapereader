#include "SessionCandlesLogic.h"
using namespace ssn; static int P=0,F=0; static void ck(bool c,const std::string& n){ if(c)++P; else{++F;printf("FAIL %s\n",n.c_str());} }
static Sess mk(int k,long d,double o,double h,double l,double c,bool done){ Sess s; s.kind=k;s.day=d;s.o=o;s.h=h;s.l=l;s.c=c;s.done=done; const long long b=(long long)d*86400; s.t0=b+(k==ASIA?-7*3600:k==LONDON?2*3600:8*3600+1800); s.t1=b+(k==ASIA?2*3600:k==LONDON?8*3600+1800:15*3600); s.n=1; return s; }
static std::string j(const std::vector<std::string>& L){ std::string o; for(auto&x:L) o+=(o.empty()?"":" / ")+x; return o; }
int main(){ // his Nasdaq chart: Thu 12/24 Asia, London, Day, then Sunday's Asia (Monday's day)
  const long d=20811; std::vector<Sess> S={mk(DAY,d-1,27768.25,28165.75,27701,28143.25,true),mk(ASIA,d,28215.25,28257.25,28057.75,28167,true),mk(LONDON,d,28166.25,28274,28143.25,28206,true),mk(DAY,d,28205.75,28389.5,28185.25,28246.5,true),mk(ASIA,d+4,28230,28283,28053.5,28122,false)};
  Pen p=pens(S,4,0.25); ck(j(penLines(S,4,p.lo,false))=="AL<PDL / LLO / ALO","tonight's low: "+j(penLines(S,4,p.lo,false))); ck(p.hi.empty(),"its high took nothing new (Thursday's day session had taken LHI / AHI)");
  p=pens(S,2,0.25); ck(j(penLines(S,2,p.hi,true))=="LH>AH","London: as before "+j(penLines(S,2,p.hi,true))); p=pens(S,3,0.25); ck(j(penLines(S,3,p.hi,true))=="DH>LH","Day: as before "+j(penLines(S,3,p.hi,true)));
  S[4].l=28100; p=pens(S,4,0.25); ck(j(penLines(S,4,p.lo,false))=="AL<PDL / LLO","under two: "+j(penLines(S,4,p.lo,false)));
  std::vector<Sess> T(S.begin(),S.end()); T[4].done=true; T.push_back(mk(LONDON,d+4,28120,28130,28000,28010,false)); p=pens(T,5,0.25); ck(j(penLines(T,5,p.lo,false))=="LL<AL","London does not name the day before's London / Asia: "+j(penLines(T,5,p.lo,false)));
  std::vector<Bar> B; for(const Sess& s:S){ Bar b; b.t=s.t1; b.o=s.o;b.h=s.h;b.l=s.l;b.c=s.c; B.push_back(b);} Read R=cobLevels(B,S,0.25); setTarget(R,-1); std::string nm; for(auto&v:R.all) nm+=v.nm+" "; ck(nm=="PDH PDL AHI ALO LHI LLO ","levels in Asia: "+nm); ck(R.dn&&R.dn->nm=="ALO","the target below at 28,100: ALO "+(R.dn?R.dn->nm:std::string("-")));
  std::vector<Bar> B2=B; { Bar b; b.t=T[5].t1;b.o=28120;b.h=28130;b.l=28110;b.c=28115; B2.push_back(b);} Read R2=cobLevels(B2,T,0.25); nm.clear(); for(auto&v:R2.all) nm+=v.nm+" "; ck(nm=="PDH PDL AH AL ","levels in London as before: "+nm);
  printf("%d pass, %d fail\n",P,F); return F?1:0; }
