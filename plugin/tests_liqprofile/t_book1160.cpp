#include "LiqProfileLogic.h"
#include "IRTReaderLogic.h"
#include <cstdio>
#include <unordered_map>
static int P=0,F=0; static void ck(bool c,const char* n){ if(c)++P; else{++F;printf("FAIL %s\n",n);} }
struct O{int side;long long pt,sz;};
int main(int c,char** v){
  using namespace lqp;
  // ---- unit cases
  { std::vector<BookLv> L; for(int i=0;i<20;i++){ L.push_back({1,100-0.01*(i+1),3}); L.push_back({0,100+0.01*(i+1),3}); }
    L[8].lots=40; /* bid 99.95 */ L[15].lots=20; /* offer 100.08 */ const long long T=17*3600+86400*20000LL;
    Tracker A; A.big=10; ck(A.openingBook(T,L,0.01,bookRule("CL"))==2,"two stacks"); ck(A.live.size()==2&&A.bookLevels==40,"live"); ck(A.openingBook(T+5,L,0.01)==0,"once");
    Ev e; e.action=DEL; e.side=1; e.px=99.95; e.size=2; e.id=77; e.t=T+40; A.onEvent(e); ck(A.segs.empty(),"a small cancel makes no piece yet");
    e.size=5; e.id=78; e.t=T+50; A.onEvent(e); ck(A.segs.size()==1&&A.segs[0].size==40&&A.pulls.size()==1&&A.pulls[0].lots==7,"a tenth gone = one piece, one pull of 7");
    e.action=FILL; e.size=20; e.id=79; e.t=T+90; A.onEvent(e); ck(A.fills.size()==1&&A.fills[0].lots==20&&A.live.size()==2,"filled");
    e.size=5; e.id=80; e.t=T+95; A.onEvent(e); ck(A.live.size()==1&&A.stackEnds==1,"under its minimum: ended");
    e.action=MOD; e.side=0; e.from=100.08; e.px=100.10; e.size=12; e.id=81; e.t=T+100; A.onEvent(e); ck(A.live.count(81)==1,"a big order that moves is followed by name"); bool sk=false; for(auto&k:A.live) if(k.second.stack) sk=true; ck(!sk,"and its lots left the stack (8 left = ended)");
    std::vector<std::string> ol; A.openLines(T+200,ol); ck(ol.size()==1,"no stack in the saved orders");
    Tracker B; B.big=10; Open o; o.side=1;o.px=99.95;o.size=30;o.since=T-4000;o.t0=T-3900; B.reopen(5,o,T,T-300); Open q=o; q.px=99.90; B.reopen(6,q,T,T-300); Open z=o; z.px=90; B.reopen(7,z,T,T-300);
    ck(B.openingBook(T+3,L,0.01,bookRule("CL"))==1,"the rest of 99.95 (10 lots) is no stack at 4.5x"); ck(B.live[5].conf&&B.live[5].since==T-4000,"the saved order is confirmed with its own time"); ck(!B.live.count(6)&&B.bookGone==1,"one that is gone is dropped"); ck(B.live.count(7)==1&&!B.live[7].conf,"outside the ladder: still unknown");
    Tracker C; ck(C.openingBook(T,std::vector<BookLv>(L.begin(),L.begin()+8),0.01)==0&&C.bookT==0,"a part of a ladder is not taken");
    std::vector<double> lv; for(int i=0;i<12;i++){ lv.push_back(80.349998-0.01*i); lv.push_back(5+i); lv.push_back(80.370003+0.01*i); lv.push_back(9); }
    long long raw; double tk; std::string sy; std::vector<BookLv> X; const std::string post=irl::bookPost(1798415266,0.01,"CLG7",lv); ck(parseBook(post,raw,tk,sy,X)&&raw==1798415266&&tk==0.01&&sy=="CLG7"&&X.size()==24&&X[1].lots==6&&X[1].side==1,"post -> parse");
    for(const char* bad:{"","1|5|0.01|X|","1|5|0.01|X|80:|","2|5|0.01|X|80:1|81:1","1|x|0.01|X|80:1|81:1","1|5|0.01|X|80:1,,|81:1","1|5|nan|X|80:1|81:1","1|5|0.01||80:1|81:1"}) ck(!parseBook(bad,raw,tk,sy,X),bad); }
  { // a small order placed on the stack's price AFTER the book: its cancel / fill / move takes nothing off; one that was there before does
    Tracker T; T.bigDay=T.bigAsia=T.bigLon=10; T.openMin=480; std::vector<BookLv> L; for(int i=1;i<=30;i++){ L.push_back({1,1000.0-i,i==5?100LL:5LL}); L.push_back({0,1000.0+i,5}); } const long long t=1798070400+40000; T.openingBook(t,L,1.0,bookRule("CL"));
    const auto sz=[&]{ long long z=0; for(auto&k:T.live) if(k.second.stack) z+=k.second.size-k.second.cut; return z; }; ck(sz()==100,"stack 100");
    for(int i=0;i<50;i++){ Ev e; e.side=1; e.px=995; e.size=4; e.id=500+i; e.t=t+i; e.action=NEW; T.onEvent(e); e.action=i%2?DEL:FILL; T.onEvent(e); if(i%2==0){ e.action=DEL; T.onEvent(e);} } ck(sz()==100,"later small orders take nothing off"); ck(T.late.empty(),"late ids forgotten");
    { Ev e; e.side=1; e.id=900; e.size=4; e.t=t+60; e.action=MOD; e.from=990; e.px=995; T.onEvent(e); ck(sz()==100,"moved on to it"); e.from=995; e.px=991; T.onEvent(e); ck(sz()==100&&T.late.empty(),"moved off again"); }
    { Ev e; e.side=1; e.id=901; e.size=9; e.t=t+70; e.action=DEL; e.px=995; T.onEvent(e); ck(sz()==91,"an earlier order's cancel counts"); } }
  { // (review) an order filled whole comes as FILL + DEL with the same lots: counted once, as filled
    Tracker T; T.bigDay=T.bigAsia=T.bigLon=10; T.openMin=480; std::vector<BookLv> L; for(int i=1;i<=30;i++){ L.push_back({1,1000.0-i,i==5?100LL:5LL}); L.push_back({0,1000.0+i,5}); } const long long t=1798070400+40000; T.openingBook(t,L,1.0,bookRule("CL"));
    for(int i=0;i<8;i++){ Ev e; e.side=1; e.px=995; e.size=5; e.id=700+i; e.t=t+60+i; e.action=FILL; T.onEvent(e); e.action=DEL; T.onEvent(e); } long long z=0,p=0,f=0; for(auto&k:T.live) if(k.second.stack) z+=k.second.size-k.second.cut; for(auto&q:T.pulls) p+=q.lots; for(auto&q:T.fills) f+=q.lots; ck(z==60&&p==0&&f==40,"8 fills of 5: 60 left, 40 filled, nothing pulled"); ck(T.filled.empty(),"forgotten");
    T.suspendAll(t+100,t+400); ck(T.bookT==0&&T.stackAt.empty()&&T.live.empty()&&T.openingBook(t+401,L,1.0,bookRule("CL"))==1,"after a feed gap the next ladder is an opening book again"); }
  { // (review) a saved order: confirmed, gone, or not proven
    for(int c=0;c<4;c++){ Tracker T; T.bigDay=T.bigAsia=T.bigLon=10; T.openMin=480; const long long t=1798070400+40000; Open o; o.side=1; o.px=990; o.size=c==3?12:30; o.t0=o.since=t-600; o.rT=t; o.conf=false; T.live[77]=o; std::vector<BookLv> L; for(int i=1;i<=30;i++){ if(!(c==2&&i==10)) L.push_back({1,1000.0-i,i==10?(c==0?31LL:c==1?20LL:13LL):5LL}); L.push_back({0,1000.0+i,5}); } T.openingBook(t,L,1.0,bookRule("CL"));
      auto it=T.live.find(77); const bool there=it!=T.live.end(); ck(c==0?there&&it->second.conf:c==1?!there&&T.bookGone==1:there&&!it->second.conf,c==0?"31 lots there: confirmed":c==1?"20 there: gone":c==2?"price not given: unknown":"a small one in usual lots: not proven"); } }
  // ---- replay: the full tracker against one that opened at t0 with the ladder only
  if(c>2){ const std::string m=v[1]; const double tick=1; FILE* f=fopen(v[2],"r"); struct R{long long t;char a,s;long long pt,sz,id;}; std::vector<R> E; R r; while(fscanf(f,"%lld %c %c %lld %lld %lld",&r.t,&r.a,&r.s,&r.pt,&r.sz,&r.id)==6) E.push_back(r); fclose(f);
    const long long day0=E[E.size()/2].t/86400*86400; long long big=bigLotsFor(m); (void)big;
    int shown=0,right=0,near_=0,none=0,trueN=0,blind=0,blindRight=0;
    for(double h:{-3.0,0.5,3.0,6.0,8.75,10.0}){ const long long t0=day0+(long long)(h*3600);
      Tracker A,B,N; auto setup=[&](Tracker& T){ if(m=="CL"||m=="GC"){T.bigDay=10;T.bigAsia=T.bigLon=6;} else if(m=="HG"){T.bigDay=5;T.bigAsia=T.bigLon=3;} else if(m=="ES"){T.bigDay=25;T.bigAsia=T.bigLon=15;} else {T.bigDay=20;T.bigAsia=T.bigLon=12;} T.openMin=rthOpenMin(m); }; setup(A);setup(B);setup(N);
      std::unordered_map<long long,O> bk; long long last=0; bool started=false; size_t next=0; std::vector<long long> chk={t0+60,t0+600,t0+1800,t0+3600}; long long lo=0,hi=0,bar=0;
      for(const R& x:E){
        if(!started&&x.t>=t0){ started=true; std::map<std::pair<int,long long>,long long> M; for(auto&k:bk) if(std::llabs(k.second.pt-last)<=192) M[{k.second.side,k.second.pt}]+=k.second.sz; std::vector<BookLv> L; for(auto&k:M) L.push_back({k.first.first,(double)k.first.second,k.second}); B.openingBook(t0,L,tick,bookRule(m)); }
        while(started&&next<chk.size()&&x.t>=chk[next]){ ++next; // the zones of 25 ticks on each side
          auto best=[&](Tracker& T,int side,long long a,long long b,long long& px,long long now){ std::map<long long,long long> W; for(auto&k:T.live){const Open&o=k.second; if(o.side!=side||o.remnant||!o.conf||now-o.since<30) continue; const long long d=side==1?last-(long long)o.px:(long long)o.px-last; if(d>=a&&d<b) W[(long long)o.px]+=o.size-o.cut;} px=0; long long bs=0; for(auto&k:W) if(k.second>bs){bs=k.second;px=k.first;} return bs; };
          for(int sd=0;sd<2;sd++) for(long long a:{3LL,28LL,53LL}){ long long pa,pb,pn; const long long sa=best(A,sd,a,a+25,pa,x.t),sb=best(B,sd,a,a+25,pb,x.t),sn=best(N,sd,a,a+25,pn,x.t); if(sa) ++trueN; if(sb){++shown; right+=pa==pb; near_+=sa&&std::llabs(pa-pb)<=2;} else none+=sa>0; if(sn){++blind; blindRight+=pn==pa;} } }
        if(next>=chk.size()) break;
        if(x.a=='T'){ last=x.pt; const long long be=x.t/180*180+180; if(be!=bar){bar=be;lo=hi=x.pt;} lo=std::min(lo,x.pt);hi=std::max(hi,x.pt); for(Tracker* T:{&A,&B,&N}) if(T==&A||started) T->tradedThrough(be,be-180,lo+0.5,hi-0.5,x.t); continue; }
        Ev e; e.side=x.s=='B'?1:0; e.px=(double)x.pt; e.size=x.sz; e.id=x.id; e.t=x.t; auto it=bk.find(x.id);
        if(x.a=='A'){e.action=NEW; bk[x.id]={e.side,x.pt,x.sz};} else if(x.a=='M'){e.action=MOD; if(it!=bk.end()&&it->second.pt!=x.pt) e.from=(double)it->second.pt; bk[x.id]={e.side,x.pt,x.sz};}
        else if(x.a=='C'){e.action=DEL; if(it!=bk.end()) bk.erase(it);} else {e.action=FILL; if(it!=bk.end()){it->second.sz-=x.sz; if(it->second.sz<=0) bk.erase(it);} }
        A.onEvent(e); if(started){B.onEvent(e);N.onEvent(e);} } }
    printf("%s: zones with a true LPoc %d | today (blind start) finds one in %d, right %d (%.0f%%) | with the opening book %d, same price %d (%.0f%%), true ones still missing %d\n",v[1],trueN,blind,blindRight,100.0*blindRight/std::max(1,trueN),shown,right,100.0*right/std::max(1,shown),none); }
  printf("%d pass, %d fail\n",P,F); return F?1:0; }
