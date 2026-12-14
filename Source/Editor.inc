class Editor final : public juce::AudioProcessorEditor, private juce::Timer {
    using Point=juce::Point<float>;
    using Rect=juce::Rectangle<float>;
    using G=juce::Graphics;
    Processor& p;
    std::map<Str,juce::Image> art;
    Point hover{-1,-1};
    int drag=-1;
    float start=0;
    bool down=false,advanced=false;
    const juce::Colour orange{0xffff7514};
    float scale() const{return getWidth()/1536.f;}
    juce::RangedAudioParameter* param(int i)const{return p.state.getParameter(ids[i]);}
    static int centre(int i){return 169+240*i;}
    static Str value(int i,double x){
        if(i==Ratio) return Str(x,1)+":1";
        if(i==Attack || i==Release) return Str(x,i==Attack?1:0)+" ms";
        if(i==Mix || i==Transient) return Str(int(x))+"%";
        return (x>0?Str("+"):Str())+Str(x,1)+" dB";
    }
    void image(G& g,const Str& name,float x,float y,float w,float h) {
        auto& img=art[name];
        if(img.isNull()){
            int bytes=0;
            auto* data=BinaryData::getNamedResource((name+"_png").toRawUTF8(),bytes);
            jassert(data!=nullptr);
            if(data) img=juce::ImageCache::getFromMemory(data,bytes);
        }
        g.drawImage(img,Rect(x,y,w,h),juce::RectanglePlacement::stretchToFit);
    }
    void button(G& g,Str name,bool on,float x,float y,float w,float h){
        const bool hot=Rect(x,y,w,h).contains(hover);
        image(g,name+(hot && down?"Down":on?"On":hot?"Hover":"Idle"),x,y,w,h);
    }
    void label(G& g,Str text,int x,int y,int width,int size,bool bold=false,juce::Colour c=juce::Colours::white){
        g.setColour(c);
        g.setFont(juce::Font(juce::FontOptions(float(size),bold?juce::Font::bold:juce::Font::plain)));
        g.drawText(text,x-width/2,y-size,width,size*2,juce::Justification::centred,false);
    }

    void timerCallback() override {repaint();}
    void scope(G& g){
        image(g,"scope",10,116,1516,374);
        for(int i=0;i<=24;++i){
            g.setColour(juce::Colours::white.withAlpha(i%4?.04f:.12f));
            g.drawVerticalLine(86+57*i,150,470);
        }
        for(int i=0;i<=6;++i){
            g.setColour(juce::Colours::white.withAlpha(.17f));
            int y=150+i*53;
            g.drawHorizontalLine(y,86,1454);
            label(g,Str(3*i)+" dB",1490,y,68,17);
        }
        label(g,"|dB|",1490,132,72,19,true);
        for(int i=-2;i<=2;++i) label(g,i==0?"-inf":std::abs(i)==1?"-12":"0 dB",49,309+i*79,65,17);
        const auto end=p.head.load();
        const unsigned n=std::min(end,Processor::slots);
        juce::Path envelope;
        for(unsigned j=0;j<n;++j){
            unsigned bits=p.trace[(end-n+j)%Processor::slots].load(std::memory_order_relaxed);
            float x=1453.f-1366.f*(n-1-j)/(Processor::slots-1);
            float a=(bits&1023)*157.f/1023;
            float b=((bits>>10)&1023)*157.f/1023;
            g.setColour(juce::Colours::grey);
            g.drawLine(x,309-a,x,309+a,2.4f);
            g.setColour(orange);
            g.drawLine(x,309-b,x,309+b,2.4f);
            float y=150+std::min(318.f,((bits>>20)&2047)*53.f/150);
            if(!j) envelope.startNewSubPath(x,y); else envelope.lineTo(x,y);
        }
        g.setColour(juce::Colours::white);
        g.strokePath(envelope,juce::PathStrokeType(2.6f));
        if(n){
            auto bits=p.trace[(end-1)%Processor::slots].load();
            label(g,Str(bits>>31?"Boost +":"GR -")+Str(((bits>>20)&2047)/50.,1)+" dB",1367,132,164,18,true);
        }
        label(g,"IN",115,132,50,17,true,juce::Colours::lightgrey);
        label(g,"OUT",172,132,54,17,true,orange);
    }
    void overlay(G& g,const Config& cfg,int status){
        g.setColour(juce::Colours::black.withAlpha(.94f));
        g.fillRoundedRectangle(255.f,200.f,1026.f,212.f,18.f);
        if(advanced){
            label(g,"Knee    "+value(Knee,cfg[Knee]),435,262,305,26,true);
            label(g,"Transient    "+value(Transient,cfg[Transient]),765,262,320,26,true);
            for(int i=6;i<8;++i){
                float x=300.f+(i-6)*330;
                g.setColour(juce::Colours::grey);
                g.fillRoundedRectangle(x,322.f,270.f,6.f,3.f);
                g.setColour(orange);
                float w=270*param(i)->getValue();
                g.fillRoundedRectangle(x,322.f,w,6.f,3.f);
                g.fillEllipse(x+w-9,316,18,18);
            }
            label(g,"Auto Time",1085,262,242,26,true);
            image(g,cfg[AutoTime]>.5?"switchOn":"switchOff",1045,305,80,40);
            label(g,"Click the gear to close",768,382,480,19);
            return;
        }
        if(status<=120){
            label(g,"LISTEN    /    Play audio",768,263,720,32,true);
            g.setColour(juce::Colours::darkgrey);
            g.fillRect(378,322,780,6);
            g.setColour(orange);
            g.fillRect(378,322,int(std::max(0,status-1)*6.5),6);
            label(g,Str(std::max(0,status-1)*.05,1)+" / 6 s",768,367,500,24);
        }else if(status==122){
            label(g,"No clear adjustment detected",768,300,930,32,true);
        }else{
            for(int i=0;i<4;++i){
                label(g,names[i],392+250*i,245,226,24);
                label(g,value(i,p.advice[i].load()),392+250*i,291,226,31,true,orange);
            }
            button(g,"apply",true,698,340,140,44);
            label(g,"APPLY",768,362,136,22,true);
        }
    }
public:
    explicit Editor(Processor& proc):AudioProcessorEditor(proc),p(proc){
        setResizable(true,true);
        setResizeLimits(720,480,2304,1536);
        if(auto* c=getConstrainer()) c->setFixedAspectRatio(1.5);
        setSize(1104,736);
        startTimerHz(30);
    }
    ~Editor() override {stopTimer(); endDrag();}
    void paint(G& g) override {
        g.addTransform(juce::AffineTransform::scale(scale()));
        const auto cfg=p.read();
        const int status=p.status.load();
        image(g,"carbon",0,0,1536,1024);
        image(g,"header",2,4,1532,106);
        image(g,"accent",0,55,54,54);
        image(g,"wordmark",60,12,470,88);
        for(int x:{576,927,1325}) image(g,"divider",x,22,1,71);
        image(g,"halo",611,3,284,100);
        button(g,"listen",true,626,18,254,70);
        image(g,"rim",611,3,284,100);
        image(g,"wave",640,31,54,44);
        label(g,!status?"LISTEN":status>=121?"CLOSE":"STOP",783,53,168,34,true);
        button(g,"menu",false,970,25,316,58);
        label(g,roles[int(cfg[Role])],1104,54,255,31);
        image(g,"arrow",1235,46,24,16);
        for(int i=0;i<2;++i){
            button(g,"icon",i==0 && advanced,1350+85*i,24,63,58);
            image(g,i?"lines":"gear",1363+85*i,35,37,37);
        }
        scope(g);
        if(advanced || status) overlay(g,cfg,status);
        image(g,"frame",2,501,1532,402);
        image(g,"orange",18,512,1500,380);
        for(int x:{28,1474}) for(int y:{530,846}) image(g,"screw",x,y,34,34);
        const auto black=juce::Colours::black;
        for(int i=0;i<6;++i){
            int x=centre(i);
            label(g,Str(names[i]).toUpperCase(),x,562,218,32,true,black);
            image(g,"shadow",x-121,597,242,232);
            image(g,"scale",x-112,590,224,224);
            image(g,"dial",x-97,605,194,194);
            {
                G::ScopedSaveState save(g);
                g.addTransform(juce::AffineTransform::rotation(param(i)->getValue()*4.8f-2.4f,float(x),702.f));
                image(g,drag==i?"pointerHot":"pointer",x-5,625,10,37);
            }
            bool automatic=(i==Attack || i==Release) && cfg[AutoTime]>.5;
            label(g,automatic?Str("AUTO"):value(i,cfg[i]),x,836,220,38,true,black);
        }
        image(g,"footer",2,923,1532,94);
        for(int x:{378,704,1040}) image(g,"divider",x,941,1,55);
        for(int i=0;i<3;++i){
            int key=Bypass-i;
            label(g,Str(names[key]).toUpperCase(),150+319*i,969,190,28,true);
            image(g,cfg[key]>.5?"switchOn":"switchOff",228+i*327,948,81,42);
        }
        label(g,"MODE",1119,969,121,27,true);
        button(g,"mode",false,1190,941,259,56);
        label(g,modes[int(cfg[Style])],1297,969,207,29,true);
        image(g,"arrow",1400,961,22,16);
    }

private:
    void change(int key,double x){
        auto* a=param(key);
        a->beginChangeGesture();
        a->setValueNotifyingHost(a->convertTo0to1(float(x)));
        a->endChangeGesture();
    }
    void menu(int key){
        juce::PopupMenu m;
        if(key<0) {
            m.addItem(1,"Reset parameters");
            m.addItem(2,"Gentle vocal");
            m.addItem(3,"Drum punch");
            m.addItem(4,"Mix glue");
        }else{
            const auto& items=key==Style?modes:roles;
            for(int i=0;i<items.size();++i) m.addItem(i+1,items[i],true,int(p.raw[key]->load())==i);
        }
        juce::Component::SafePointer<Editor> self(this);
        auto pt=juce::Desktop::getMousePosition();
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea({pt.x,pt.y,1,1}),
            [self,key](int choice){
                if(self==nullptr || !choice) return;
                self->p.status.store(0);
                if(key>=0) return self->change(key,choice-1);
                Config preset=defaults;
                if(choice==2) {preset[Style]=Smooth;preset[Ratio]=2.5;preset[Attack]=9;}
                if(choice==3) {preset[Style]=Punch;preset[Role]=3;preset[Attack]=24;preset[Release]=80;}
                if(choice==4) {preset[Style]=Glue;preset[Role]=5;preset[Ratio]=1.5;preset[Threshold]=-12;}
                for(int i=0;i<Num;++i) self->change(i,preset[i]);
            });
    }
    void mouseMove(const juce::MouseEvent& e) override {hover=e.position/scale();}
    void mouseExit(const juce::MouseEvent&) override {hover={-1,-1};}
    void mouseDown(const juce::MouseEvent& e) override {
        endDrag(); down=true;hover=e.position/scale();
        auto hit=[&](float x,float y,float w,float h){return Rect(x,y,w,h).contains(hover);};
        if(hit(626,18,254,70)){advanced=false;p.status.store(p.status.load()?0:-1);return;}
        if(hit(1350,24,63,58)){p.status.store(0);advanced=!advanced;return;}
        if(hit(1435,24,63,58)) return menu(-1);
        if(hit(970,25,316,58)) return menu(Role);
        if(hit(1190,941,259,56)) return menu(Style);
        if(p.status.load()==121 && hit(698,340,140,44)){
            for(int i=0;i<4;++i) change(i,p.advice[i].load());
            change(AutoTime,0);
            p.status.store(0); return;
        }
        if(advanced && hit(955,236,262,123)) return change(AutoTime,1-p.raw[AutoTime]->load());
        for(int i=0;i<3;++i)
            if(hit(60+i*320,940,286,60)) return change(Bypass-i,1-p.raw[Bypass-i]->load());
        for(int i=0;i<6;++i) if(hit(centre(i)-110,581,220,286)) drag=i;
        if(advanced) for(int i=6;i<8;++i) if(hit(287+330*(i-6),297,296,57)) drag=i;
        if(drag<0) return;
        if(e.mods.isRightButtonDown()){
            int k=drag;drag=-1;change(k,defaults[k]);return;
        }
        if((drag==Attack || drag==Release) && p.raw[AutoTime]->load()>.5) change(AutoTime,0);
        auto* a=param(drag);
        start=a->getValue();
        a->beginChangeGesture();
        if(drag>=6) mouseDrag(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if(drag<0) return;
        hover=e.position/scale();
        float t=drag>=6?(hover.x-300-(drag-6)*330)/270:
            start-e.getDistanceFromDragStartY()/scale()/(e.mods.isShiftDown()?1600.f:250.f);
        param(drag)->setValueNotifyingHost(std::clamp(t,0.f,1.f));
    }
    void endDrag(){
        down=false;
        if(drag>=0) param(drag)->endChangeGesture();
        drag=-1;
    }
    void mouseUp(const juce::MouseEvent&) override {endDrag();}
};
