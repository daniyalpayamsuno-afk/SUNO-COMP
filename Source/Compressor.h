#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace solarcomp {
enum Mode { Transparent, Punch, Smooth, Glue, Recover };
enum Key { Threshold, Ratio, Attack, Release, Makeup, Mix, Knee, Transient, AutoGain, AutoTime, Delta, Bypass, Style, Role, Num };
using Config=std::array<double,Num>;
constexpr Config defaults{-18,4,12,120,0,100,6,0,0,0,0,0,0,0};
inline double db(double x){return 20*std::log10(std::max(1e-8,x));}
inline double amp(double x){return std::exp(x*.11512925464970228);}
inline double knee(double x,double width){
    if(x<=-width*.5) return 0;
    if(x>=width*.5) return x;
    return (x+width*.5)*(x+width*.5)/(2*width);
}
struct Output { double l,r,change; };
class Engine {
    Config target{},v{};
    double rate=48000,fast=0,rmsStep=0,slow=0,slew=0,match=0;
    double rms=0,peak=0,avg=0,env=0,source=0,processed=0,offset=0;
    double attack=0,release=0,blend=0,attackAuto=0,releaseAuto=0;
    unsigned clock=0;
    double coeff(double ms) const {return -std::expm1(-1000/(rate*ms));}
    void timing(){
        const int mode=int(target[Style]);
        // Program-dependent timing follows crest factor, preserving percussive hits.
        const double crest=std::clamp((peak/std::sqrt(avg+1e-12)-1)/5,0.,1.);
        double a=v[Attack],r=v[Release];
        if(target[AutoTime]>.5){
            a=std::lerp(4.,28.,crest);
            r=std::lerp(240.,65.,crest);
        }
        attackAuto=coeff(a*(mode==Punch?1.6:mode==Smooth?.65:1));
        releaseAuto=coeff(r*(mode==Glue?1.75:mode==Smooth?1.4:1));
        blend=mode==Smooth?.05:mode==Punch?.9:mode==Glue?.25:.55;
    }
public:
    void prepare(double sr,const Config& config){
        *this=Engine{};
        rate=sr; v=target=config;
        fast=coeff(6);slow=coeff(150);rmsStep=coeff(12);
        slew=coeff(7);match=coeff(850);
        timing(); attack=attackAuto; release=releaseAuto;
    }
    void set(const Config& config){target=config;}
    double autoDb()const{return offset*v[AutoGain];}
    Output tick(double l,double r){
        // A single corrupt host sample must not poison the detector state forever.
        if(!std::isfinite(l)) l=0;
        if(!std::isfinite(r)) r=0;
        for(int i=0;i<Style;++i)
            if(v[i]!=target[i]) v[i]=std::abs(v[i]-target[i])<1e-9?target[i]:std::lerp(v[i],target[i],slew);
        const double x=std::max(std::abs(l),std::abs(r));
        peak=x>peak?x:std::lerp(peak,x,fast);
        rms=std::lerp(rms,x*x,rmsStep);
        avg=std::lerp(avg,x*x,slow);
        if((clock++&31)==0) timing();
        attack=std::lerp(attack,attackAuto,slew);
        release=std::lerp(release,releaseAuto,slew);
        const double detector=std::lerp(std::sqrt(rms),peak,blend);
        double desired=knee(db(detector)-v[Threshold],v[Knee])*(1-1/v[Ratio]);
        // Recover is bounded upward expansion above threshold.
        if(int(target[Style])==Recover) desired=-std::min(6.,desired*.5);
        env=std::lerp(env,desired,std::abs(desired)>std::abs(env)?attack:release);
        const double hit=std::clamp((peak-std::sqrt(rms))/(peak+1e-6),0.,1.);
        const double change=-env+hit*v[Transient]*.06;
        const double gain=amp(change);
        source=std::lerp(source,x*x,match);
        processed=std::lerp(processed,x*x*gain*gain,match);
        if((clock&31)==0 && source>1e-8)
            offset=std::lerp(offset,std::clamp(.5*db(source/(processed+1e-14)),-9.,9.),1-std::pow(1-slow,32));
        const double wet=gain*amp(v[Makeup]+autoDb());
        const double mixed=std::lerp(1.,wet,v[Mix]*.01);
        const double out=std::lerp(std::lerp(mixed,1-mixed,v[Delta]),1.,v[Bypass]);
        return {l*out,r*out,change};
    }
};
struct Advice { double threshold=0,ratio=1,attack=12,release=120; bool valid=false; };
class Analysis {
    int length=0,n=0,frames=0,active=0;
    double energy=0,top=0,crest=0;
    std::array<int,97> hist{};
public:
    void start(double rate){*this=Analysis{};length=int(std::round(rate*.05));}
    int progress() const {return frames;}
    bool push(double a,double b){
        if(frames>=120) return true;
        if(!std::isfinite(a)) a=0;
        if(!std::isfinite(b)) b=0;
        double x=std::max(std::abs(a),std::abs(b));
        top=std::max(x,top); energy+=x*x;
        if(++n<length) return false;
        double rms=std::sqrt(energy/length);
        if(rms>.001){
            ++hist[int(std::clamp(std::round(db(rms)+96),0.,96.))];
            crest+=db(top/rms); ++active;
        }
        n=0;energy=top=0;
        return ++frames>=120;
    }
    Advice result(int role,int mode) const {
        if(frames<120 || active<20) return {};
        auto quantile=[&](double q){
            int sum=0;
            for(int i=0;i<=96;++i) if((sum+=hist[i])>=active*q) return double(i-96);
            return 0.;
        };
        double spread=quantile(.9)-quantile(.2);
        double c=crest/active;
        if(spread<3 && c<8) return {};
        double ratio=role==5?1.6:role==3?4.:role==2?3.:2.5;
        if(spread<6) ratio=std::min(ratio,2.);
        double threshold=quantile(.9)+.45*c-(role==5?2.:4.);
        return {std::clamp(threshold,-60.,-1.),mode==Recover?1.6:ratio,
                role==3?24.:std::clamp(2+c,4.,24.),role==2?180.:std::clamp(180.-5*c,60.,175.),true};
    }
};
}

