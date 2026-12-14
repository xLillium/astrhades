void bestiaryPage()const{
    const auto& page=bestiary::pages[ui.subject];
    const auto& action=page.moves[ui.action];
    const Hue tint=page.color;
    const float x=ui.layout.armoryX(),model=ui.layout.heroX(),edge=model*2,y=cy;
    art(Art::Vignette,cx,y,w,h,.86f,0x030312);
    if(ui.armorySolo){captureNotice();return;}
    art(Art::Shade,cx,h-73,w,146,.92f,0x050410,pi);
    art(Art::Shade,edge-63,y,h,292,.972f,0x070717,pi*.5f);
    rect((edge+83+w)*.5f,y,w-edge-83,h,0x070717,.972f);
    art(Art::Aura,x,y-110,831,758,.12f,tint);
    text("BESTIARY",x,y-385,46,ivory,true,4.1f);
    rule(x,y-345,304);
    for(int i=0;i<bestiary::count;i++){
        const V p=ui.layout.bust(i);
        const bool current=i==ui.subject,focus=i==ui.hotBust;
        const Hue c=current?gold:focus?ivory:0x705461;
        const float side=current?79.f:75.f;
        const float z=p.z-(current?2:0);
        if(current)art(Art::Aura,p.x,z,181,149,.5f,tint);
        rect(p.x,z,side,side,c);
        rect(p.x,z,side-3.1f,side-3.1f,ink);
        if(ui.art[Art::Bestiary].IsValid()){
            wi::image::Params params;
            params.pos={p.x*s,z*s,0};
            params.pivot={.5f,.5f};params.siz={(side-7)*s,(side-7)*s};
            params.sampleFlag=wi::image::SAMPLEMODE_CLAMP;
            params.enableDrawRect({float((i%4)*256+2),float((i/4)*256+2),252,252});
            params.color=paint(0xffffff,current||focus?1:.71f);
            wi::image::Draw(ui.texture(Art::Bestiary),params,cmd);
        }else text(std::to_string(i+1),p.x,z,24,c,true);
        if(current){
            for(float d:{-1.f,1.f})rhombus(p.x+d*39,z,6.1f,ivory);
            rhombus(p.x,z+39,7.2f,gold);
        }
    }
    const char* division=ui.subject<3?"GUARDIAN":ui.subject<9?"ENEMY":"TRAVELER";
    text(std::string(division)+"    /    "+page.title,x,y-99,18.3f,tint,false,2.77f);
    text(page.name,x,y-50,53,ivory,true,.89f);
    paragraph(page.story,x,y+7,495,22.45f,0xffebd8);
    rule(x,y+94,420,muted,.74f);
    if(page.count()>1){
        for(int i:{-1,1}){
            const auto v=ui.layout.pageArrow(i);
            rhombus(v.x,v.z,24,gold);
            rhombus(v.x,v.z,21,ink);
            for(float d:{-1.f,1.f})
                rect(v.x,v.z+d*3.79f,12,2.2f,ivory,.98f,-i*d*.727f);
        }
    }
    text(upper(action.label),x,y+146,27.3f,ivory,true,2.34f);
    for(int i=0;i<page.count();i++){
        const float lx=x+18*(i-(page.count()-1)*.5f);
        rhombus(lx,y+175,i==ui.action?7.f:5.f,i==ui.action?tint:muted);
    }
    paragraph(action.tell,x,y+206,507,21.5f,0xf5dfcc);
    const bool playing=ui.previewPlaying;
    caption(x,y+293,397,(std::string(ui.pad?"X":"SPACE")+"    "+(playing?"REPLAY":"PLAY MOTION")).c_str(),!playing);
    if(playing){
        const float t=ui.playback;
        rect(x,y+329,389,3,muted,.43f);
        rect(x-(1-t)*194.5f,y+329,389*t,3,tint);
        rhombus(x+(t-.5f)*389,y+329,6,ivory);
    }
    caption(x-134,y+376,242,ui.pad?"RB   LOOP":"L   LOOP",ui.previewLoop);
    caption(x+134,y+376,242,ui.pad?"B   BACK":"ESC   BACK",false);
    rect(model,y+375,678,72,ink,.43f);
    if(ui.pad){
        hint(model-308,y+363,"D-PAD","Browse",80);
        hint(model-132,y+363,"RS","Orbit and zoom",43);
        hint(model+114,y+363,"LB",ui.previewFrozen?"Resume":"Freeze",44);
        hint(model-223,y+398,"LT",ui.previewSlow?"Quarter speed":"Slow",43);
        hint(model+12,y+398,"Y","Full view",32);
    }else{
        hint(model-309,y+361,"A D","Browse",60);
        hint(model-151,y+361,"W S","Motion",62);
        hint(model+6,y+361,"DRAG","Rotate",68);
        hint(model+170,y+361,"WHEEL","Zoom",76);
        hint(model-265,y+398,"SHIFT",ui.previewSlow?"Quarter speed":"Slow",73);
        hint(model-43,y+398,"F2",ui.previewFrozen?"Resume":"Freeze",44);
        hint(model+121,y+398,"H","Full view",33);
    }
}
