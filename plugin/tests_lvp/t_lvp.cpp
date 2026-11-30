#include "ZzoCobFinder.h"
#include <iostream>
int main(){ int f=0; auto ck=[&](bool got,bool want,const char*w){ if(got!=want){++f; std::cout<<"FAIL "<<w<<"\n";} };
 // bullish Cob 100 -> 200 (range 100), volume 1000
 ck(zcf::lvpOk(1,200,100,1000,155,300,0.8),true,"0.45 back, vol 0.30, dr 0.8");
 ck(zcf::lvpOk(1,200,100,1000,170,300,0.8),false,"only 0.30 back");
 ck(zcf::lvpOk(1,200,100,1000,162,300,0.8),false,"0.38 back is under 0.382");
 ck(zcf::lvpOk(1,200,100,1000,161,300,0.8),true,"0.39 back");
 ck(zcf::lvpOk(1,200,100,1000,138,300,0.8),false,"0.62 back is over 0.618");
 ck(zcf::lvpOk(1,200,100,1000,139,300,0.8),true,"0.61 back");
 ck(zcf::lvpOk(1,200,100,1000,155,382,0.8),false,"vol exactly 0.382");
 ck(zcf::lvpOk(1,200,100,1000,155,300,1.0),false,"dr 1.0");
 ck(zcf::lvpOk(1,200,100,1000,155,300,-1),false,"dr unknown");
 ck(zcf::lvpOk(-1,100,200,1000,145,300,0.5),true,"bearish mirror 0.45 back");
 ck(zcf::lvpOk(-1,100,200,1000,120,300,0.5),false,"bearish only 0.20 back");
 std::cout<<(f?"FAILED ":"all passed ")<<f<<"\n"; return f; }
