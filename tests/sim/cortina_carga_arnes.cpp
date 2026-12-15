// Arnes de la cortina de carga con el codigo REAL (base: arnes del revisor /tmp/lc/h.cpp).
// - common/loadCurtain.h tal cual: OnFlip (FlipQueue::Flip -> PresentHeld), NoteRound/Gate/UpdateMsPerMb
//   (ronda de bindless de descriptors.cpp), TrimBytesPerSecond (recorte de textureCache.cpp) y TakeFgReset
//   (swapchain.cpp -> Fsr3::FrameGen::ResetNext / Dlssg::ResetNext).
// - El camino de siempre de la ronda (descriptors.cpp: via rapida 8 MB/24 MB, 128 claves/96 MB, forzadas
//   con 256 MB) y el recorte (empieza en presupuesto-1024 MB, para en -1280, solo lo desalojable) se
//   reproducen con sus constantes.
// ACTUAL = sin cortina; NUEVO = KYTY_LOAD_CURTAIN=1. Mismo guion y mismos tamanos en los dos.
#include <chrono>
#include <random>
#include <vector>
#include <algorithm>
#include <cstdlib>
namespace std::chrono { struct fake_clock { using duration=nanoseconds; using rep=duration::rep; using period=duration::period; using time_point=chrono::time_point<fake_clock>; static inline int64_t t=0; static time_point now(){ return time_point(duration(t)); } }; }
#define steady_clock fake_clock
#include "common/loadCurtain.h"
#undef steady_clock
#include <cstdio>
using namespace Common;
static const int kb_v[] = {341,512,682,1024,1365,2048,2730,5440,5461,6826,10922,21845,32400,43690,87381};
static const int kb_w[] = {2,4,6,1,2,2,99,1,230,2,9,12,3,1,3};
struct Rng { std::mt19937_64 g; explicit Rng(uint64_t s):g(s){} double u(){return std::uniform_real_distribution<double>(0,1)(g);} int i(int a,int b){return std::uniform_int_distribution<int>(a,b)(g);} };
static uint64_t SampleB(Rng& r){ if(r.u()<0.45) return (uint64_t)r.i(16,2048)<<10; int tot=0; for(int w:kb_w) tot+=w; int x=r.i(1,tot); for(int k=0;k<15;k++){ x-=kb_w[k]; if(x<=0) return (uint64_t)kb_v[k]<<10;} return 5461ull<<10; }
struct Fr { int draws; double ms; uint64_t tex; int amm; int arrivals; bool load_burst; bool is_load; };
static std::vector<uint64_t> g_burst; // tamanos de la rafaga de la carga (reales: 676-1063 claves, 1,5-2,6 GB)
struct Key { uint64_t first; uint64_t b; uint32_t left; bool burst; };
static const double MB=1048576.0;
static const double kPct[]={56,56,55,51,54,56,60,63,55,62,67,75,60,55,50,50,47,51,56,63,70,65,63,64,63,54,55,51,55,60,53,58,57,62,52,91,90,65,60,64,59,58,53,57,77,55,76,54,54,52,58,64,60,68,52,58,54,91,56};
static const double kEvict[]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6552,1919,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6675,0};
static const double kBudget[]={14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,13640,13640,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,14185,13650,14185};
#ifndef FAST
#define FAST 0.15
#endif

struct Out { std::vector<double> up; std::vector<char> shown, over, game; uint64_t imposs=0, burst_vis=0, holds=0, holds_bad=0, timeouts=0, fg_bad=0, after=0, viol2=0, loads=0, loads_nohold=0; std::vector<double> hdur; };
static void Run(const std::vector<Fr>& S, uint64_t seed, double budget, double vram0, double evict0, double msmb, bool fix, bool fg, Out& O){
	Rng r(seed); size_t bi=0; std::vector<Key> q; uint64_t drain_frame=UINT64_MAX; LoadCurtain::Get().drain.store(false); double vram=vram0, evictable=evict0; bool trimming=false; double trim_sec_t=0, trim_sec_freed=0;
	auto& st=LoadCurtain::Get(); double cms=0.3; bool prev_shown_held=false; uint64_t hold_start_f=0; bool was_holding=false; size_t release_f=0; bool any_release=false;
	for(size_t f=0; f<S.size(); f++){
		const Fr& F=S[f];
		for(int k=0;k<F.arrivals;k++){ uint64_t b = (F.load_burst && bi<g_burst.size())? g_burst[bi++] : SampleB(r); q.push_back({f+1,b,0,F.load_burst}); }
		// --- ronda de bindless (descriptors.cpp) ---
		const bool curtain = fix && LoadCurtain::Enabled() && LoadCurtain::Holding();
		const bool drain = fix && !curtain && LoadCurtain::Get().drain.load(); if(drain && drain_frame==UINT64_MAX) drain_frame=f;
		auto dgate = LoadCurtain::DrainGate::Make(cms); uint64_t drain_keys=0;
		LoadCurtain::Gate gate; if(curtain) gate=LoadCurtain::Gate::Make((uint64_t)(budget*MB),(uint64_t)(vram*MB),cms);
		std::stable_sort(q.begin(),q.end(),[](const Key&a,const Key&b){return a.first!=b.first?a.first<b.first:a.b<b.b;});
		uint64_t newk=0; for(auto&k:q) if(k.first==f) newk++;
		uint64_t spent=0, fast=0, left_round=0, curtain_left=0; uint32_t resolved=0; double up_b=0;
		std::vector<Key> keep; std::vector<std::pair<uint64_t,bool>> done;
		for(auto& k:q){
			if(k.first>f){ keep.push_back(k); continue; }
			bool ok=false;
			if(curtain){ if(!gate.Admit(k.b)){ curtain_left++; k.left++; keep.push_back(k); continue; } gate.Charge(k.b); ok=true; }
			else if(drain && k.first<=drain_frame){ drain_keys++; if(!dgate.Admit(k.b)){ k.left++; keep.push_back(k); continue; } dgate.Charge(k.b); ok=true; }
			else {
				bool fl = k.b<=(8ull<<20) && fast+k.b<=(24ull<<20);
				bool over = resolved>=128 || (spent!=0&&spent+k.b>(96ull<<20)) || spent>=(96ull<<20);
				bool forced = k.left>=1 && (spent==0||spent+k.b<=(256ull<<20));
				ok = fl||forced||!over; if(!ok){ left_round++; k.left++; keep.push_back(k); continue; }
				if(fl) fast+=k.b; else { spent+=k.b; resolved++; }
			}
			up_b+=k.b; vram+=k.b/MB; done.push_back({k.first-1,k.burst});
			if(f+1-(k.first-1)<2) O.viol2++;
			if(fix && any_release && !curtain && k.burst && k.first-1<=release_f) O.after++;
		}
		q.swap(keep);
		if(drain && drain_keys==0){ drain_frame=UINT64_MAX; LoadCurtain::Get().drain.store(false); }
		const double up_ms = up_b/MB*msmb;
		if(curtain){ cms=LoadCurtain::UpdateMsPerMb(cms, up_ms, gate.spent); }
		if(fix) LoadCurtain::NoteRound(f, curtain? curtain_left : left_round, newk, curtain? gate.spent:0);
		// --- recorte de VRAM (textureCache.cpp) ---
		const double fms=F.ms+up_ms;
		if(!trimming && vram>budget-1024) trimming=true;
		if(trimming){ trim_sec_t+=fms; if(trim_sec_t>=1000){ trim_sec_t=0; trim_sec_freed=0; }
			double rate = (fix? LoadCurtain::TrimBytesPerSecond(256ull<<20) : (256ull<<20))/MB;
			double fre=std::min({rate-trim_sec_freed, vram-(budget-1280), evictable}); if(fre>0){ vram-=fre; evictable-=fre; trim_sec_freed+=fre; }
			if(vram<budget-1280||evictable<=0) trimming=false; }
		// --- contadores y flip (FlipQueue::Flip) ---
		auto& c=FloorStats::Get(); c.draws+=F.draws; c.tex_created_bytes+=F.tex; c.amm_batches+=F.amm;
		std::chrono::fake_clock::t += (int64_t)(fms*1e6);
		bool held=false; uint64_t th=st.holds.load(), tt=st.timeouts.load();
		if(fix && LoadCurtain::Enabled()){ held=LoadCurtain::OnFlip(); } // videoOut.cpp: solo con la cortina encendida
		if(fix && st.holds.load()!=th){ O.holds++; if(!F.is_load && !(f>0&&S[f-1].is_load)) { bool after_load=false; for(size_t g=f; g>0 && g+40>f; g--) if(S[g-1].is_load) after_load=true; if(!after_load) O.holds_bad++; } hold_start_f=f; }
		if(fix && st.timeouts.load()!=tt){ O.timeouts++; double pend=0; for(auto&k:q) pend+=k.b/MB; if(pend > (budget-256-vram) + evictable) O.imposs++; else if(getenv("DBG")){ fprintf(stderr,"TOPE con sitio f=%zu pend=%.0f vram=%.0f budget=%.0f ev=%.0f calm=%u q=%zu msmb=%.2f\n",f,pend,vram,budget,evictable,st.calm.load(),q.size(),msmb); for(size_t g=(f>40?f-40:0); g<=f; g++) fprintf(stderr,"[%zu d%d a%d up%.0f sh%d] ",g,S[g].draws,S[g].arrivals,O.up.size()>g?O.up[g]:-1.0,O.shown.size()>g?(int)O.shown[g]:-1); fprintf(stderr,"\n"); } }
		bool holding_now=fix&&LoadCurtain::Holding();
		if(was_holding && !holding_now){ O.hdur.push_back((double)st.last_ms.load()); release_f=f; any_release=true; }
		was_holding=holding_now;
		bool shown=!held;
		// FG (swapchain.cpp): una presentacion real tras una retenida debe ir con reset
		if(fix && fg){ bool reset = shown && LoadCurtain::TakeFgReset(); if(shown && prev_shown_held && !reset) O.fg_bad++; prev_shown_held = held; }
		O.shown.push_back(shown); O.up.push_back(up_ms); O.over.push_back(vram>budget); O.game.push_back(F.draws>=400 && shown);
		for(auto&[from,b]:done) for(uint64_t g=from; g<=f; g++) if(O.shown[g] && b) O.burst_vis++;
		(void)hold_start_f;
	}
	// pendientes de la carga que nunca se subieron y se vieron
	for(auto&k:q) if(k.burst) for(size_t g=k.first-1; g<S.size(); g++) if(O.shown[g]) O.burst_vis++;
}
// Guiones. 0 primera carga, 1 reaparecer, 2 juego con tirones, 3 pausa/menu con tirones (revisor), 4 mapa/menu que crea texturas con tirones
static std::vector<Fr> Script(Rng& r, int sc, uint64_t& loads){
	g_burst.clear();
	std::vector<Fr> S; bool slowpc=r.u()<0.25;
	auto game=[&](int n){ for(int i=0;i<n;i++){ double b= slowpc? 40+25*r.u():16+24*r.u();
		if(r.u()<0.01) b=100+400*r.u();
		if(r.u()<0.003){ int m=r.i(3,8); for(int j=0;j<m;j++) S.push_back({r.i(900,3700),110+300*r.u(),(uint64_t)(r.u()<0.3?r.i(0,300):0)<<20,r.i(0,6),r.i(0,3),false,false}); }
		int a = std::poisson_distribution<int>(0.3+2.5*r.u())(r.g); if(r.u()<0.004) a+=r.i(20,100);
		S.push_back({r.i(900,3700),b,0,r.i(0,2),a,false,false}); } };
	auto menu=[&](int n, bool tex){ int hitches=r.i(0,8); for(int i=0;i<n;i++){ double ms = r.i(0,n-1)<hitches? 120+200*r.u() : 16+10*r.u();
		if(r.u()<0.05){ int m=r.i(2,6); for(int j=0;j<m;j++) S.push_back({r.i(2,100),60+300*r.u(),(uint64_t)(tex? r.i(0,60):0)<<20, r.i(0,3),0,false,false}); }
		if(r.u()<1.0/7) S.push_back({r.i(128,399),16,0,0,0,false,false});
		S.push_back({r.i(2,100),ms,(uint64_t)(tex&&r.u()<0.1? r.i(1,40):0)<<20, r.u()<0.05?1:0,0,false,false}); } };
	auto load=[&](bool hot){ loads++; int lf=r.i(20,60); for(int i=0;i<lf;i++){ double ms = r.u()<FAST? 20+29*r.u() : 50+850*r.u();
			S.push_back({r.u()<0.1? r.i(128,399) : r.i(2,30),ms,(uint64_t)(hot? r.i(0,40): r.i(50,1200))<<20, r.i(0,29),0,false,true}); }
		int burst = hot? 0 : r.i(600,1100);
		if(burst){ double tgt=(1400+1300*r.u())*MB, sum=0; for(int k=0;k<burst;k++){ g_burst.push_back(SampleB(r)); sum+=g_burst.back(); } for(auto& b: g_burst) b=std::max<uint64_t>(16384,(uint64_t)(b*tgt/sum)); } int ef=r.i(6,16); std::vector<int> arr(ef,0);
		for(int k=0;k<burst;k++){ int f = r.u()<0.8? 0 : r.i(1,std::min(8,ef-1)); arr[f]++; }
		for(int i=0;i<ef;i++) S.push_back({r.i(950,3700),30+110*r.u(),0,r.i(0,5),arr[i],true,false}); };
	game(60);
	if(sc==0){ load(false); game(240); }
	else if(sc==1){ load(true); game(240); }
	else if(sc==2){ game(600); }
	else if(sc==3){ for(int k=0;k<3;k++){ menu(r.i(100,3000),false); game(r.i(50,200)); } }
	else { for(int k=0;k<3;k++){ menu(r.i(100,1500),true); game(r.i(50,200)); } }
	return S;
}
int main(int argc,char**argv){
	const bool off = getenv("CORTINA_APAGADA")!=nullptr; if(!off) setenv("KYTY_LOAD_CURTAIN","1",1); uint64_t diffs=0, frames_cmp=0;
	uint64_t s0=strtoull(argv[1],0,10), s1=strtoull(argv[2],0,10); int per=atoi(argv[3]); int only=argc>4?atoi(argv[4]):-1;
	const char* nm[5]={"primera_carga","reaparecer","juego_tirones","pausa_menu_tirones","menu_mapa_texturas_tirones"};
	for(int sc=0;sc<5;sc++){ if(only>=0&&sc!=only) continue;
		uint64_t bvTA=0, overTA=0, overTB=0, okc=0, bvOK=0, afterOK=0, tironT=0, afterT=0, imp=0, bvT=0, cases=0,bvA=0,bvB=0,holds=0,bad=0,tos=0,vnew=0,tiron=0,gf=0,fgbad=0,after=0,v2=0,loads=0; double xmax=0; std::vector<double> hd, hdok; uint64_t nohold=0;
		for(uint64_t s=s0;s<=s1;s++) for(int c=0;c<per;c++){
			uint64_t seed=s*1000003ull+c*7919ull+sc*31ull; Rng r(seed); auto S=Script(r,sc,loads);
			int ri=r.i(0,58); double budget=kBudget[ri], v0=budget*kPct[ri]/100.0, ev=kEvict[ri], msmb=0.2+0.25*r.u(); bool fg=r.u()<0.5;
			Out A,B; Run(S,seed^0x55,budget,v0,ev,msmb,false,fg,A); Run(S,seed^0x55,budget,v0,ev,msmb,true,fg,B); cases++;
			if(off){ for(size_t f=0;f<S.size();f++){ frames_cmp++; if(A.up[f]!=B.up[f]||A.shown[f]!=B.shown[f]||A.over[f]!=B.over[f]) diffs++; } }
			bvA+=A.burst_vis; bvB+=B.burst_vis; holds+=B.holds; bad+=B.holds_bad; tos+=B.timeouts; imp+=B.imposs; if(B.timeouts){ bvT+=B.burst_vis; bvTA+=A.burst_vis; for(size_t f=0;f<S.size();f++){ overTA+=A.over[f]; overTB+=B.over[f]; } }  fgbad+=B.fg_bad; after+=B.after; v2+=A.viol2+B.viol2; hd.insert(hd.end(),B.hdur.begin(),B.hdur.end()); if(B.timeouts==0) hdok.insert(hdok.end(),B.hdur.begin(),B.hdur.end()); nohold += (sc<=1 && B.holds==0 && sc==0) ? 1:0;
			uint64_t tc=0; double xc=0;
			for(size_t f=0;f<S.size();f++){ if(B.over[f]&&!A.over[f]) vnew++; if(B.game[f]){ gf++; double am=0; for(size_t g=(f>8?f-8:0); g<std::min(S.size(),f+9); g++) am=std::max(am,A.up[g]); if(B.up[f]>am+1.0){ tc++; xc=std::max(xc,B.up[f]-am);} } }
			if(B.timeouts==0){ okc++; tiron+=tc; xmax=std::max(xmax,xc); bvOK+=B.burst_vis; afterOK+=B.after; if(B.burst_vis && getenv("DBG")) fprintf(stderr,"vis seed=%llu holds=%llu\n",(unsigned long long)seed,(unsigned long long)B.holds);} else { tironT+=tc; afterT+=B.after; }
		}
		std::sort(hd.begin(),hd.end()); auto P=[&](double p){ return hd.empty()?0.0:hd[std::min(hd.size()-1,(size_t)(hd.size()*p))]; };
		std::sort(hdok.begin(),hdok.end()); printf("[retencion sin tope p50=%.0f p99=%.0f max=%.0f; cargas sin cortina=%llu] ", hdok.empty()?0:hdok[hdok.size()/2], hdok.empty()?0:hdok[hdok.size()*99/100], hdok.empty()?0:hdok.back(), (unsigned long long)nohold);
		printf("[sin tope: casos=%llu reserva=%llu tirones=%llu tras_cortina=%llu | con tope: tirones=%llu tras_cortina=%llu] ",(unsigned long long)okc,(unsigned long long)bvOK,(unsigned long long)tiron,(unsigned long long)afterOK,(unsigned long long)tironT,(unsigned long long)afterT);
		printf("%s casos=%llu cargas=%llu | reserva_visible_carga ACTUAL=%llu NUEVO=%llu | cortinas=%llu sin_carga=%llu tope=%llu (sin_sitio_en_vram=%llu, reserva_en_esos=%llu frente a ACTUAL %llu; fotogramas sobre presupuesto ACTUAL %llu NUEVO %llu) | retencion p50=%.0f p99=%.0f max=%.0f ms | vram_nuevos_sobre_presupuesto=%llu | juego>1ms(+-8)=%llu (%.1fms) de %llu | fg_contra_retenida=%llu | carga_subida_tras_cortina=%llu | viol_min2=%llu\n",
		  nm[sc],(unsigned long long)cases,(unsigned long long)loads,(unsigned long long)bvA,(unsigned long long)bvB,(unsigned long long)holds,(unsigned long long)bad,(unsigned long long)tos,(unsigned long long)imp,(unsigned long long)bvT,(unsigned long long)bvTA,(unsigned long long)overTA,(unsigned long long)overTB,P(0.5),P(0.99),hd.empty()?0:hd.back(),(unsigned long long)vnew,(unsigned long long)tiron,xmax,(unsigned long long)gf,(unsigned long long)fgbad,(unsigned long long)after,(unsigned long long)v2);
		if(off) printf("APAGADO %s: fotogramas comparados=%llu diferencias=%llu\n", nm[sc], (unsigned long long)frames_cmp,(unsigned long long)diffs);
		fflush(stdout);
	}
}
