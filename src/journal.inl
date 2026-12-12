void landscape(int band,float x,float y,float width,float height,float opacity)const{
    wi::image::Params p;
    p.pos={x*s,y*s,0};p.pivot={.5f,.5f};p.siz={width*s,height*s};
    p.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
    float dy=1524.f*height/width;
    p.enableDrawRect({6,1024.f*(band+.5f)/3-dy*.5f,1524,dy});
    p.color=paint(0xffffff,opacity);
    wi::image::Draw(ui.texture(Art::Realms),p,cmd);
}
void journalTabs(const Battle& b)const{
    text("SEED  0x"+code(b.seed),cx-540,cy-332,18.8f,muted,false,1.14f,1,WIFALIGN_LEFT);
    text("CHAMBER    "+std::to_string(b.wave)+" / 12",cx+540,cy-332,18.7f,muted,false,1.22f,1,WIFALIGN_RIGHT);
    const char* labels[]={"Build","Map","Bonds"};
    for(int i=0;i<3;i++){
        V q=ui.layout.tabTitle(i);
        bool selected=i==ui.leaf;
        if(selected){
            art(Art::Aura,q.x,q.z,276,127,.51f,0x964a2c);
            rule(q.x,q.z+26,148,gold);
        }
        text(labels[i],q.x,q.z,selected?35.f:28.f,selected?ivory:gold,true,1);
    }
    if(ui.pad){
        text("LB",cx-295,cy-332,18.6f,ivory,false,1);
        text("RB",cx+295,cy-332,18.6f,ivory,false,1);
    }
}
void route(const Battle& b)const{
    auto path=[&](int depth){return (b.journeyMask>>(depth-1))&1;};
    const Hue colors[]={0xffaa62,0x84f7f2,0xff80ae};
    for(int row=0;row<realmCount;row++){
        float y=cy+(row-1)*175.f-24;
        bool current=row==b.room.realm();
        rect(cx,y,1102,166,current?gold:0x765844);
        rect(cx,y,1099,163,ink);
        landscape(row,cx,y,1097,161,current?.93f:.68f);
        rect(cx+139,y,820,161,0x060616,.72f);
        rect(cx-410,y+50,274,54,0x090414,.86f);
        text(realmName(row),cx-410,y+52,21.5f,ivory,true,.34f);
        rect(cx-517,y-50,39,39,ink,.91f,pi/4);
        text(roman[row+1],cx-517,y-51,20,colors[row],true);
        for(int column=0;column<4;column++){
            int depth=row*4+column+1;
            bool pair=Layout::fork(depth);
            for(int r=0;r<(pair?2:1);r++){
                int index=2*(depth-1)+r;
                V q=ui.layout.routeNode(index);
                auto room=chamberFor(b.seed,depth,r);
                auto& job=contract(room.type);
                bool hit=index==ui.selected;
                bool taken=depth<=b.wave&&r==path(depth);
                bool dim=depth<=b.wave&&!taken&&!hit;
                float alpha=dim?.46f:1;
                Hue c=taken?gold:job.color;
                if(column>0){
                    V junction={q.x-103,y};
                    for(int prev=0;prev<(Layout::fork(depth-1)?2:1);prev++){
                        if(!r){
                            auto origin=ui.layout.routeNode(2*(depth-2)+prev);
                            V start={origin.x+87,origin.z};
                            V delta=junction-start;
                            rect((start.x+junction.x)*.5f,(start.z+y)*.5f,1.75f,delta.len(),gold,.68f,-delta.angle());
                        }
                    }
                    V end={q.x-87,q.z},dd=end-junction;
                    rect((end.x+junction.x)*.5f,(end.z+y)*.5f,1.75f,dd.len(),gold,.68f,-dd.angle());
                    rhombus(junction.x,junction.z,6,gold);
                }
                if(hit)art(Art::Aura,q.x,q.z,239,124,.84f,c);
                if(hit)rect(q.x,q.z,180,66,ivory);
                rect(q.x,q.z,175,61,c,alpha);
                rect(q.x,q.z,172,58,hit?0x351126:taken?0x34202d:0x0d0f20);
                std::string kind=room.boss()?std::string(row==0?"Bront":row==1?"Thessa":"Avar"):job.name;
                std::string prize=room.haven()?std::string(room.traveler())+" / Gift":room.boss()?"Guardian":job.prize;
                if(depth==lastChamber)prize="Final guardian";
                if(taken&&depth<1+cleared(b))prize="Cleared";
                if(taken&&depth==b.wave&&b.result==Result::Active)prize="You are here";
                text(kind,q.x,q.z-10.6f,20.7f,c,true,.27f,alpha);
                text(prize,q.x,q.z+13.8f,16.9f,ivory,false,.27f,alpha);
                if(taken)rhombus(q.x+86,q.z,9.3f,gold);
                if(taken&&depth==b.wave)rhombus(q.x+86,q.z,6.35f,red);
            }
        }
    }
    int depth=ui.selected/2+1;
    auto room=chamberFor(b.seed,depth,ui.selected%2);
    const char* info[]={
        "Defeat the first pack to unseal the gates.",
        "Clear to restore 28 extra health.",
        "Clear to gain 36 extra gold.",
        "Dodge the eruptions for a lasting 12% damage boost.",
        "Destroy summoning wards for a rare blessing.",
        "Fight armored enemies for two rare choices.",
        "Gain 18 maximum health and heal 18.",
        "Defeat the guardian for a weapon mastery or a grand blessing.",
        "Meet a traveler and choose an exclusive keepsake without fighting."
    };
    bool direct=b.phase==Phase::Exits&&depth==b.wave+1;
    std::string prompt=direct?(ui.pad?"A    TRAVEL":"CLICK OR ENTER TO TRAVEL"):
        room.market()?"WELL AFTER BATTLE":"";
    std::string hint=depth==lastChamber?"Defeat Avar to bring back the sun.":info[int(room.type)];
    Gift shown=direct?b.previews()[ui.selected%2]:Gift::None;
    if(shown!=Gift::None){
        const auto& g=giftInfo(shown);
        text(std::to_string(depth)+"   /   "+upper(room.name())+"    /    "+hint,cx,cy+248,19.6f,ivory,false,.5f);
        text(std::string("Offers  ")+g.name,cx,cy+274,24.3f,patron(g.house).color,true,.5f);
        text(g.description,cx,cy+300,20.3f,ivory,false,.18f);
    }else{
        text(std::to_string(depth)+"    /    "+upper(room.name()),cx,cy+260,21.1f,ivory,true,1.37f);
        text(hint,cx,cy+288,21.6f,gold,false,.13f);
    }
    if(!prompt.empty())text(prompt,cx+553,cy+347,17.2f,direct?cyan:muted,false,1.32f,1,WIFALIGN_RIGHT);
    text(ui.pad?"D-pad    Inspect":"Arrows    Inspect",cx-539,cy+347,19.5f,muted,false,.76f,1,WIFALIGN_LEFT);
    caption(cx,cy+346,309,ui.pad?"B    RETURN":"TAB    RETURN",true);
}
void bonds(const Battle& b)const{
    text("Take a blessing from each patron in a pair to add their bond to future draws.",cx,cy-269,21.7f,ivory,false,.23f);
    for(int i=0;i<6;i++){
        V q=ui.layout.bond(i);
        Gift g=Gift(int(Gift::Flashfire)+i);
        const auto& v=giftInfo(g);
        bool first=b.book.affinity(v.house)>0,second=b.book.affinity(v.partner)>0;
        bool owned=b.has(g),ready=first&&second;
        bool selected=ui.selected==i;
        Hue c=owned?cyan:ready?gold:muted;
        if(selected)art(Art::Aura,q.x,q.z,742,239,.5f,0x753561);
        frame(q.x,q.z,536,151,selected?ivory:c,1,false);
        if(selected)rect(q.x,q.z,529,145,0xa55796,.139f);
        for(int j=0;j<2;j++){
            House h=j==0?v.house:v.partner;
            float x=q.x-216+56*j;
            bool found=j==0?first:second;
            rect(x,q.z-8,56,86,found?patron(h).color:0x775161);
            illustration(Art::Patrons,int(h),x,q.z-8,52,82,1,found?0xffffff:0x92899e);
            rhombus(x,q.z+38,12.2f,ink);
            rhombus(x,q.z+38,9,found?patron(h).color:0x533847);
        }
        text(v.name,q.x+59,q.z-42,27.5f,ivory,true,.3f);
        paragraph(v.description,q.x+59,q.z-5,348,20.1f,0xffe6c6);
        text(owned?"EQUIPPED":ready?"AVAILABLE":first||second?"1  /  2":"0  /  2",q.x-189,q.z+56,15.78f,c,false,.88f);
    }
    auto& focus=giftInfo(Gift(int(Gift::Flashfire)+ui.selected));
    auto& a=patron(focus.house);auto& b2=patron(focus.partner);
    text(upper(a.name)+"   /   "+a.domain,cx-44,cy+250,22.2f,a.color,false,1.65f,1,WIFALIGN_RIGHT);
    text("+",cx,cy+250,31.7f,gold,true);
    text(upper(b2.name)+"   /   "+b2.domain,cx+44,cy+250,22.2f,b2.color,false,1.65f,1,WIFALIGN_LEFT);
    int known=0;
    for(int i=0;i<giftCount;i++)if((ui.profile().discovered|b.book.mask)&(1ull<<i))++known;
    text("DISCOVERED    "+std::to_string(known)+" / "+std::to_string(giftCount)+"  POWERS",cx,cy+291,18.3f,gold,false,1.47f);
    caption(cx,cy+346,309,ui.pad?"B    RETURN":"TAB    RETURN",true);
    shelf();
}
