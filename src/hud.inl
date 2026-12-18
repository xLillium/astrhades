void invokeMeter(const Battle& b,float y)const{
    const auto& god=patron(b.invocation);
    bool ready=b.charge>=100;
    float x=504,t=sat(b.charge*.01f);
    art(Art::Aura,x+74,y,412,222,.78f,0x030417);
    if(ready)art(Art::Aura,x,y,145,145,.58f+.18f*std::cos(ui.clock*6.f),god.color);
    rhombus(x,y,55,ready?ivory:gold);
    rhombus(x,y,51,ink);
    illustration(Art::Patrons,int(b.invocation),x,y,46,46,1,ready?0xffffff:0x95889e);
    for(float side:{-1.f,1.f})rhombus(x+side*35.6f,y,7.3f,god.color);
    text(upper(god.invocation),x+49,y-13,21.5f,ready?god.color:ivory,true,1,1,WIFALIGN_LEFT);
    std::string action=ui.pad?"LT":"R";
    text(action+(ready?"   READY":"   "+std::to_string(int(b.charge))+"%"),x+49,y+7,17.4f,ready?god.color:muted,false,1,1,WIFALIGN_LEFT,.09f);
    rect(x+111,y+24,128,7,0x070512);
    rect(x+111,y+24,124,4.6f,0x594453);
    if(t>0)rect(x+49+t*62,y+24,t*124,4.6f,god.color);
}

void progress(const Battle& b,const Effects& fx)const{
    float x=w-194;
    art(Art::Aura,x,61,711,247,.961f,0x040411);
    text(upper(realmName(b.room.realm())),x,41,23.5f,ivory,true,1.3f);
    for(int i=1;i<=lastChamber;i++){
        float xx=x+(i-6.5f)*22;
        bool boss=i%4==0;
        if(i!=lastChamber)rect(xx+11,66,13,1.47f,gold,.78f);
        rhombus(xx,66,boss?14.5f:10.6f,ink);
        rhombus(xx,66,boss?11.8f:8.45f,i<=b.wave?gold:muted);
        if(i>=b.wave)rhombus(xx,66,boss?8.2f:5.7f,i==b.wave?0xf04736:ink);
        if(i==b.wave)art(Art::Aura,xx,66,38,38,.51f,0xff7642);
    }
    std::string room="CHAMBER "+std::to_string(b.wave)+"   /   ";
    if(b.room.boss())room+="GUARDIAN";
    else if(b.phase==Phase::Clear||b.phase==Phase::Exits)room+="CLEARED";
    else if(b.wardsLeft())room+=countLabel(b.wardsLeft(),"WARD");
    else room+=std::to_string(b.remaining())+" LEFT";
    text(room,x,92,17.3f,gold,false,1.67f);
    auto& job=contract(b.room.type);
    bool showFeat=job.feat&&b.phase==Phase::Fight&&ui.keyHints&&!b.featLost;
    if(showFeat){
        bool achieved=job.target>0&&b.featMet();
        std::string info=job.feat;
        if(achieved)info="Feat complete";
        else if(job.target>1)info+="   "+std::to_string(b.featProgress)+"/"+std::to_string(job.target);
        if(!achieved&&job.deadline>0)info+="   "+value(std::max(0.f,job.deadline-b.waveAge))+"s";
        float width=length(info,18.3f)+length("+1 CINDER",16.7f,false,.53f)+57;
        rect(x,126,width,29,ink,.843f);
        rhombus(x-width*.5f+14,126,9.1f,achieved?cyan:gold);
        text(info,x-width*.5f+29,126,18.3f,achieved?cyan:ivory,false,0,1,WIFALIGN_LEFT);
        text("+1 CINDER",x+width*.5f-13,126,16.7f,achieved?cyan:gold,false,.53f,1,WIFALIGN_RIGHT);
    }
    if(b.starfire>0){
        float offset=showFeat?44.f:0;
        art(Art::Aura,x,127+offset,339,137,.93f,ink);
        text("STARFIRE   +75%",x,121+offset,18.3f,0xffcf73,false,1.66f);
        rect(x,139+offset,138,4,0x621831);
        rect(x-(4-b.starfire)*17.25f,139+offset,b.starfire*34.5f,4,gold);
    }
    if(b.phase==Phase::Exits||b.phase==Phase::Crossing)return;
    for(const auto& e:b.foes)if(e.boss()&&e.alive()){
        float len=std::min(519.f,w-896.f),f=sat(float(e.hp)/e.maxHp);
        art(Art::Aura,cx,48,len*1.72f,201,.95f,0x060412);
        text(guardianName(b.room.realm()),cx,40,26.8f,ivory,true,1.74f);
        rect(cx,71,len+13,20,ink);
        rect(cx,71,len+6,15,gold);
        rect(cx,71,len+3,12,0x2e0d1b);
        rect(cx-len*(1-f)*.5f,71,len*f,10.45f,e.bound?0xab5ceb:e.angry?0xff5424:0xd32939);
        rect(cx-len*(1-f)*.5f,68,len*f,2.5f,e.bound?purple:0xff9c6d);
        for(float q:{-.5f,0.f,.5f}){
            rhombus(cx+q*len,71,q==0?9.f:15.5f,gold);
            rhombus(cx+q*len,71,q==0?6.f:11.5f,ink);
            if(q!=0)rhombus(cx+q*len,71,7.36f,e.angry?0xff722d:red);
        }
        bool second=b.omen.type==Hazard::Surge&&b.omen.lanes==2&&b.omen.age>=b.omen.tell;
        if(b.omen.live()&&b.omen.localAge(second?1:0)<b.omen.tell+.28f){
            auto type=b.omen.type;
            auto msg=type==Hazard::Surge?"TIDAL WALL   /   DASH THROUGH":type==Hazard::Eclipse?
                "ECLIPSE RAY   /   KEEP MOVING":"FAULT LINE   /   STEP ASIDE";
            if(b.rematch())msg=type==Hazard::Surge?"CROSSCURRENT   /   TWO TIDES":type==Hazard::Eclipse?
                "TWIN ECLIPSE   /   CIRCLE WIDE":"TRIPLE FAULT   /   FIND A GAP";
            if(second)msg=b.omen.axis.x>0?"SECOND TIDE   /   FROM LEFT":"SECOND TIDE   /   FROM RIGHT";
            float q=second?sat((b.omen.age-b.omen.tell)/(b.omen.age-b.omen.localAge(1))):sat(b.omen.age/b.omen.tell);
            rect(cx,109,388,31,ink,.88f);
            text(msg,cx,109,18.3f,ivory,false,1.3f);
            rect(cx,126,388*q,2.38f,0xff4837,.95f);
        }
        if(e.bound){
            rect(cx,105,407,31,ink,.88f);
            text("SHIELDED    /    SLAY THE GUARDS   "+std::to_string(b.sentinels()),cx,105,18.3f,purple,false,1.62f);
        }
    }
    if(b.phase==Phase::Clear){
        float a=smooth(b.phaseTime*7.26f)*smooth(b.rest*6.37f);
        art(Art::Aura,cx,cy-186,761,209,.95f*a,0x090716);
        text("CHAMBER CLEARED",cx,cy-198,44,ivory,true,3,a);
        rule(cx,cy-165,309,gold,a);
        if(b.featMet())text("FEAT    /    +1 CINDER",cx,cy-128,22,cyan,false,1.91f,a);
    }else if(!b.room.boss()&&b.waveAge<2.08f){
        float a=smooth(b.waveAge*4.4f)*smooth((2.08f-b.waveAge)*3.1f);
        float y=94;
        art(Art::Aura,cx,y,665,209,.98f*a,0x050918);
        text(b.room.name(),cx,y,35,ivory,true,1.66f,a);
        rule(cx,y+27,288,gold,a);
        std::string clue;
        if(b.room.type==RoomType::Rift)clue="BREAK THE WARDS TO STOP SUMMONS";
        if(b.room.type==RoomType::Champion)clue="GOLD ARMOR RESISTS STAGGER";
        if(b.room.type==RoomType::Crucible)clue="DODGE THE ERUPTIONS";
        if(!clue.empty())text(clue,cx,y+53,17.9f,0xff9b8a,false,1.82f,a);
    }
    if(b.hero.precision>0&&b.phase==Phase::Fight){
        art(Art::Aura,cx,h-156,548,102,.94f,ink);
        text("PERFECT DODGE   /   STRIKE NOW",cx,h-158,21.4f,cyan,true,1.29f);
        rect(cx,h-137,356*b.hero.precision/.74f,2.6f,cyan);
        return;
    }
    for(auto it=fx.pulses.rbegin();it!=fx.pulses.rend();++it){
        const auto& p=*it;
        float a=smooth((1-p.progress())*2.7f);
        std::string note;
        Hue tint=cyan;
        switch(p.signal.type){
        case Cue::Revive:note="SECOND SPRING";break;
        case Cue::Charge:note=upper(patron(b.invocation).invocation)+" READY";tint=gold;break;
        case Cue::Protect:note="AEGIS   /   BLOCKED";break;
        case Cue::Invoke:note=upper(patron(b.invocation).invocation);tint=patron(b.invocation).color;break;
        default:continue;
        }
        art(Art::Aura,cx,h-156,413,97,.95f*a,ink);
        text(note,cx,h-156,22.2f,tint,true,1.45f,a);
        break;
    }
}
void fallen(const Battle& b)const{
    const float t=b.finale(),duration=b.result==Result::Victory?finalClear:guardianClear;
    const float k=smooth(t/.136f)*smooth((duration-t)/.152f);
    float a=smooth((t-.229f)/.183f)*smooth((duration-t)/.184f);
    Hue c=b.room.realm()==0?0xff9461:b.room.realm()==1?0x7affed:gold;
    float dy=ui.options.gentle?0:8*(1-a);
    float strip=ui.options.gentle?44.f:43.f*k;
    for(float side:{-1.f,1.f}){
        float edge=side>0?h:0;
        rect(cx,edge-.5f*strip*side,w,strip+1,0x04030a,k);
        rect(cx,edge-strip*side,w,1.45f,c,.39f*k);
    }
    if(a<=.01f)return;
    const char* epithet=b.room.realm()==0?"THE CHAINS BREAK":b.room.realm()==1?"THE TIDE RECEDES":"THE ECLIPSE ENDS";
    float y=h-121.f+dy;
    art(Art::Shade,cx,h-156,w,312,.85f*k,0x04020e,pi);
    art(Art::Aura,cx,y,1038,225,.99f*a,0x060313);
    art(Art::Aura,cx,y+21,715,98,.85f*a,0x030615);
    text(epithet,cx,y-9,43.3f,ivory,true,3.8f,a);
    for(float sign:{-1.f,1.f}){
        rect(cx+sign*181,y+29,109,1.3f,c,.91f*a);
        rhombus(cx+sign*124,y+29,6.36f,c,a);
    }
    text("GUARDIAN SLAIN",cx,y+29,19.6f,c,false,3.04f,a);
}

void gateways(const Battle& b,const View& view)const{
    float a=smooth(b.phaseTime*4.7f);
    int nearGate=b.nearbyTarget();
    art(Art::Aura,112,h-73,692,264,.89f,ink);
    text("CHAMBER  "+std::to_string(b.wave)+"  /  12",53,h-81,19.8f,ivory,true,1.3f,a,WIFALIGN_LEFT);
    text(std::to_string(b.hero.hp)+" / "+std::to_string(b.capacity())+" HP",53,h-48,20.1f,0xffa3a4,false,.7f,a,WIFALIGN_LEFT);
    text(std::to_string(b.gold)+" GOLD",210,h-48,20.1f,gold,false,.7f,a,WIFALIGN_LEFT);
    art(Art::Aura,w-109,h-61,579,234,.86f,ink);
    text(ui.pad?"VIEW    Your build":"M   Map       TAB   Build",w-56,h-54,20,ivory,false,.5f,a,WIFALIGN_RIGHT);
    auto previews=b.previews();
    for(int i=0;i<3;i++){
        bool merchant=i==2;if(i>=b.room.exits()&&!(b.room.market()&&merchant))continue;
        const Chamber& next=b.routes[merchant?0:i];const auto& reward=contract(next.type);
        bool chosen=nearGate==i||ui.hotGate==i||b.walkingTo==i;
        Hue tone=merchant?cyan:reward.color;
        V pos=ui.layout.sign(b,view,i);
        float x=pos.x,y=pos.z;
        V marker=view.project(lift(b.room.goal(i),.18f));
        V center={marker.x*w,marker.z*h};
        Gift featured=merchant?Gift::None:previews[i];
        bool offer=featured!=Gift::None;
        V from={x,y+(offer?65:54)};
        V to=center-from;
        if(to.z>8){
            rect((from.x+center.x)*.5f,(from.z+center.z)*.5f,1.5f,to.len(),tone,.45f*a,-to.angle());
            rhombus(center.x,center.z,14,ink,a);
            rhombus(center.x,center.z,9,tone,a);
        }
        if(chosen)art(Art::Aura,x,y,478,235,.53f*a,tone);
        float sw=offer?368.f:323.f,sh=offer?129.f:106.f;
        frame(x,y,sw,sh,chosen?ivory:tone,a,false);
        if(chosen)rect(x,y,sw-5,sh-5,tone,.114f*a);
        std::string action=merchant?"THE WELL":upper(reward.name);
        std::string number=ui.pad?(merchant?"RIGHT":i?"RIGHT":"LEFT"):merchant?"2":i?"2":"1";
        if(nearGate==i)number=ui.pad?"A":"F";
        if(b.walkingTo==i)number="...";
        if(offer){
            auto& gift=giftInfo(featured);
            Hue c=patron(gift.house).color;
            rect(x-130,y,96,116,c,a);
            illustration(Art::Patrons,int(gift.house),x-130,y,93,113,a);
            x+=50;
            text(number+"   /   "+action,x,y-43,17.3f,tone,false,1.41f,a,WIFALIGN_CENTER,.092f);
            text(next.name(),x,y-15,25.9f,ivory,true,.34f,a);
            text(reward.prize,x,y+13,19.5f,tone,false,.43f,a);
            rect(x,y+28,219,1.f,c,a*.56f);
            text(std::string("Offers  ")+gift.name,x,y+44,18.5f,c,false,.13f,a);
            continue;
        }
        text(number+"   /   "+action,x,y-29,17.6f,tone,false,1.79f,a,WIFALIGN_CENTER,.092f);
        text(merchant?"Trade gold":next.name(),x,y+1,26,ivory,true,.4f,a);
        std::string prize=merchant?"Heal or buy a blessing":next.haven()?std::string(next.traveler())+"  /  Keepsake":next.boss()?std::string("Face ")+
            (next.realm()==0?"Bront":next.realm()==1?"Thessa":"Avar"):reward.prize;
        if(!merchant&&!next.haven()&&next.realm()!=b.room.realm())prize+="   /   Realm "+std::string(roman[next.realm()+1]);
        text(prize,x,y+31,19.7f,tone,false,.37f,a);
    }
    V hero=view.project(lift(b.hero.pos,1.14f));
    float liftHint=h-118+53*smooth((hero.z*h-h+269)/57)*smooth((392-std::abs(hero.x*w-cx))/82);
    art(Art::Aura,cx,liftHint,912,204,.978f*a,ink);
    text(nearGate>=0?(nearGate==2?"Visit the well":"Enter the chamber"):b.room.market()?
        "Prepare for the guardian":"Choose your path",cx,liftHint-13,34,ivory,true,1.16f,a);
    std::string hint=ui.pad?"Choose with the D-pad or press A at a gate.":
        "Click a sign, press 1 or 2, or walk to a gate and press F.";
    if(nearGate==2)hint=ui.pad?"A   Trade gold":"F   Trade gold";
    else if(nearGate>=0)hint=ui.pad?"A   Cross the threshold":"F   Cross the threshold";
    int focus=nearGate>=0?nearGate:ui.hotGate;
    if(focus>=0&&focus<2&&previews[focus]!=Gift::None&&b.walkingTo<0&&liftHint<h-96){
        auto& info=giftInfo(previews[focus]);
        float top=liftHint-84;
        float width=std::min(w-135,length(info.description,20.4f)+48);
        rect(cx,top,width,37,ink,.91f*a);
        text(info.description,cx,top,20.4f,patron(info.house).color,false,0,a);
    }
    if(b.walkingTo>=0)hint="Move to cancel";
    text(hint,cx,liftHint+27,22,gold,false,.42f,a);
}
void crossing(const Battle& b)const{
    float p=smooth(b.phaseTime/crossingTime);
    float t=smooth((p-.256f)*1.59f);
    rect(cx,cy,w,h,0x06040f,ui.fadeStrength*t);
    float size=86*std::sin(t*pi);
    rhombus(cx,cy,size,gold,t);
    rhombus(cx,cy,size*.92f,ink,t);
    rhombus(cx,cy,size*.39f,ivory,t);
}
