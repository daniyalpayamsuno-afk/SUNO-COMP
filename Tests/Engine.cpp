#include "../Source/Compressor.h"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace solarcomp;
void check(bool v,const char* why){if(!v) throw std::runtime_error(why);}
int main(){
    for(double rate:{44100.,48000.,88200.,96000.,176400.,192000.}){
        Engine engine;
        Config cfg=defaults;
        auto steady=[&](){
            engine.prepare(rate,cfg);
            for(int i=0;i<rate;++i) engine.tick(.5,-.25);
            auto out=engine.tick(.5,-.25);
            check(out.l==-2*out.r,"stereo link");
            return out.l;
        };
        cfg[Threshold]=db(.5)-12;
        auto y=steady();
        check(std::abs(db(y/.5)+9)<.001,"4:1 static curve");
        cfg[Delta]=1;
        check(std::abs(y+steady()-.5)<1e-8,"delta null");
        cfg[Bypass]=1;
        check(steady()==.5,"bypass");
        cfg[Bypass]=cfg[Delta]=0;
        cfg[Mix]=50;
        check(std::abs(steady()-(y+.5)*.5)<1e-8,"parallel");
        cfg[Mix]=100;
        cfg[Style]=Recover;
        check(std::abs(db(steady()/.5)-4.5)<.001,"expansion");
        cfg[Style]=Transparent;
        cfg[AutoGain]=1;
        double error=std::abs(db(steady()/.5));
        std::cout<<rate<<" Hz auto gain error after 1s: "<<error<<std::endl;
        check(error<.5,"auto gain convergence");
        int elapsed=0;
        while(error>.1 && elapsed<4*rate){
            error=std::abs(db(engine.tick(.5,-.25).l/.5));
            ++elapsed;
        }
        std::cout<<"within 0.1 dB at "<<1+elapsed/rate<<"s"<<std::endl;
        for(int i=0;i<rate;++i) check(std::abs(db(engine.tick(.5,-.25).l/.5))<.1,"match");
        cfg=defaults;
        cfg[Knee]=0;
        engine.prepare(rate,cfg);
        check(engine.tick(.01,.01).l==.01,"below threshold");
        for(int i=0;i<rate/2;++i) engine.tick(.7,.7);
        check(engine.tick(.7,.7).change<-9,"attack");
        for(int i=0;i<rate;++i) engine.tick(0,0);
        check(std::abs(engine.tick(0,0).change)<.02,"release");
        for(int i=0;i<rate;++i){
            if(i%257==0){
                cfg[Style]=(i/257)%5; cfg[Transient]=i%2?100:-100;
                cfg[AutoTime]=1; cfg[Ratio]=i%2?20:1;
                engine.set(cfg);
            }
            auto z=engine.tick(std::sin(i*.1),0);
            check(std::isfinite(z.l) && z.r==0 && std::abs(z.l)<4.1,"automation");
        }
        cfg=defaults;
        engine.prepare(rate,cfg);
        const auto invalid=engine.tick(std::numeric_limits<double>::quiet_NaN(),
                                       std::numeric_limits<double>::infinity());
        check(invalid.l==0 && invalid.r==0 && std::isfinite(invalid.change),"non-finite audio input");
        const auto recovered=engine.tick(.25,-.25);
        check(std::isfinite(recovered.l) && std::isfinite(recovered.r),"recovery after invalid sample");
        cfg[Ratio]=1;
        check(steady()==.5,"unity ratio");
        cfg[Makeup]=6;
        check(std::abs(db(steady()/.5)-6)<.0001,"makeup");
        cfg=defaults;
        cfg[Threshold]=db(.5);
        check(std::abs(db(steady()/.5)+.5625)<.001,"soft knee centre");
        cfg=defaults;
        cfg[Ratio]=1;
        cfg[Transient]=50;
        engine.prepare(rate,cfg);
        check(engine.tick(.5,0).l>.6,"transient boost");
        Analysis scan;
        scan.start(rate);
        for(int i=0;i<6*rate;++i){
            if(i==0) scan.push(std::numeric_limits<double>::quiet_NaN(),
                               std::numeric_limits<double>::infinity());
            else scan.push((int(i*4/rate)%2?.4:.03)*std::sin(6283.0*i/rate),0);
        }
        check(scan.result(0,0).valid,"analysis survives non-finite input");
        scan.start(rate);
        for(int i=0;i<6*rate;++i) scan.push(0,0);
        check(!scan.result(0,0).valid,"silence");
        scan.start(rate);
        for(int i=0;i<6*rate;++i) scan.push(.15,0);
        check(!scan.result(0,0).valid,"steady input");
        scan.start(rate);
        for(int i=0;i<6*rate;++i) scan.push((int(i*4/rate)%2?.4:.03)*std::sin(6283.0*i/rate),0);
        check(scan.result(0,0).valid && scan.result(5,0).ratio<scan.result(0,0).ratio,"listen");
        std::cout<<rate<<" Hz passed\n";
    }
}

