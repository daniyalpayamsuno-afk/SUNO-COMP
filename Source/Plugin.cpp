#include <juce_audio_processors/juce_audio_processors.h>
#include <BinaryData.h>
#include <map>
#include "Compressor.h"
namespace solarcomp {
using Str=juce::String;
using Tree=juce::AudioProcessorValueTreeState;
constexpr const char* ids[]{"threshold","ratio","attack","release","makeup","mix","knee","transient","autoGain","autoTime","delta","bypass","mode","stem"};
constexpr const char* names[]{"Threshold","Ratio","Attack","Release","Makeup","Mix","Knee","Transient","Auto Gain","Auto Time","Delta","Bypass","Mode","Stem"};
const juce::StringArray modes{"Transparent","Punch","Smooth","Glue","Recover"};
const juce::StringArray roles{"Lead Vocal","Backing Vocal","Bass","Drums","Instruments","Full Mix"};
Tree::ParameterLayout layoutForComp(){
    Tree::ParameterLayout list;
    const float lower[]{-60,1,.1f,5,-12,0,0,-100};
    const float upper[]{0,20,200,2000,12,100,24,100};
    for(int i=0;i<Num;++i){
        juce::ParameterID id{ids[i],1};
        if(i<8){
            juce::NormalisableRange<float> range(lower[i],upper[i],i==Release || i==Mix || i==Transient?1.f:.1f);
            if(i==Ratio || i==Attack || i==Release) range.setSkewForCentre(float(defaults[i]));
            list.add(std::make_unique<juce::AudioParameterFloat>(id,names[i],range,float(defaults[i])));
        }else if(i<Style) list.add(std::make_unique<juce::AudioParameterBool>(id,names[i],false));
        else list.add(std::make_unique<juce::AudioParameterChoice>(id,names[i],i==Style?modes:roles,0));
    }
    return list;
}
class Processor final:public juce::AudioProcessor {
public:
    Tree state{*this,nullptr,"SolarCompState",layoutForComp()};
    std::array<std::atomic<float>*,Num> raw{};
    // Each time slice is published as one atomic word (two peaks and signed gain).
    static constexpr unsigned slots=600;
    std::array<std::atomic<unsigned>,slots> trace{};
    std::atomic<unsigned> head{0};
    std::atomic<int> status{0};
    std::atomic<float> advice[4]{};
    Processor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                              .withOutput("Output",juce::AudioChannelSet::stereo(),true)){
        for(int i=0;i<Num;++i) raw[i]=state.getRawParameterValue(ids[i]);
    }
    Config read() const{
        Config cfg;
        for(int i=0;i<Num;++i) cfg[i]=raw[i]->load(std::memory_order_relaxed);
        return cfg;
    }
    void prepareToPlay(double rate,int) override {sr=rate;reset();}
    void reset() override {
        engine.prepare(sr,read());
        status.store(0);head.store(0);
        for(auto& slot:trace) slot.store(0);
        counter=0;inPeak=outPeak=change=0;
        length=std::max(1,int(std::round(.01*sr)));
    }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto set=b.getMainInputChannelSet();
        return set==b.getMainOutputChannelSet() &&
            (set==juce::AudioChannelSet::mono() || set==juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override { render(b,false); }
    void processBlock(juce::AudioBuffer<double>& b,juce::MidiBuffer&) override { render(b,false); }
    void processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&) override { render(b,true); }
    void processBlockBypassed(juce::AudioBuffer<double>& b,juce::MidiBuffer&) override { render(b,true); }
    bool supportsDoublePrecisionProcessing() const override { return true; }
    const juce::String getName() const override { return "SUNO COMP"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& b) override {
        if (auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,b);
    }
    void setStateInformation(const void* ptr,int count) override {
        if (auto xml=getXmlFromBinary(ptr,count); xml && xml->hasTagName("SolarCompState")) {
            status.store(0);
            state.replaceState(juce::ValueTree::fromXml(*xml));
        }
    }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;


private:
    Engine engine;
    Analysis scan;
    double sr=48000,inPeak=0,outPeak=0,change=0;
    int counter=0,length=480,role=0,mode=0;
    void record(double a,double b,const Output& y){
        inPeak=std::max({inPeak,std::abs(a),std::abs(b)});
        outPeak=std::max({outPeak,std::abs(y.l),std::abs(y.r)});
        if(std::abs(y.change)>std::abs(change)) change=y.change;
        if(++counter<length) return;
        auto encode=[](double x){return unsigned(std::clamp(std::sqrt(x)*1023.,0.,1023.));};
        unsigned data=encode(inPeak)|(encode(outPeak)<<10)|(unsigned(std::clamp(std::round(std::abs(change)*50),0.,2047.))<<20);
        if(change>0) data|=0x80000000u;
        auto index=head.load(std::memory_order_relaxed);
        trace[index%slots].store(data,std::memory_order_relaxed);
        head.store(index+1);
        counter=0;inPeak=outPeak=change=0;
    }
    template<typename T> void render(juce::AudioBuffer<T>& b,bool hostBypass){
        juce::ScopedNoDenormals guard;
        if(!b.getNumChannels()) return;
        auto cfg=read();
        if(hostBypass) cfg[Bypass]=1;
        engine.set(cfg);
        auto* l=b.getWritePointer(0);
        auto* r=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
        int expected=-1;
        if(status.compare_exchange_strong(expected,1)){
            scan.start(sr);role=int(cfg[Role]);mode=int(cfg[Style]);expected=1;
        }
        bool running=expected>=1 && expected<=120;
        for(int i=0;i<b.getNumSamples();++i){
            const double inputL=double(l[i]),inputR=r?double(r[i]):inputL;
            const double a=std::isfinite(inputL)?inputL:0.,z=std::isfinite(inputR)?inputR:0.;
            if(running && scan.push(a,z)){
                running=false;
                const auto tip=scan.result(role,mode);
                advice[0].store(float(tip.threshold));advice[1].store(float(tip.ratio));
                advice[2].store(float(tip.attack));advice[3].store(float(tip.release));
                status.compare_exchange_strong(expected,tip.valid?121:122);
            }
            const auto processed=engine.tick(a,z);
            // Hosts may call processBlockBypassed while the plugin's internal
            // bypass parameter is still smoothing. Keep host bypass sample-exact.
            const Output audible=hostBypass?Output{a,z,processed.change}:processed;
            record(a,z,audible);
            l[i]=T(audible.l);
            if(r) r[i]=T(audible.r);
        }
        if(running) status.compare_exchange_strong(expected,scan.progress()+1);
    }
};
#include "Editor.inc"
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new solarcomp::Processor();}

