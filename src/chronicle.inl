// The reliquary is permanent. The build page and outcome reflect one descent.
void armory()const{
    const int choice=ui.previewArm;
    const auto& kit=aspect(Arm(choice));
    const auto& profile=ui.profile();
    const float x=ui.layout.armoryX(),hero=ui.layout.heroX(),edge=hero*2;
    const float y=cy;
    const Hue c=kit.color;
    art(Art::Vignette,cx,y,w,h,.86f,0x030312);
    if(ui.armorySolo){
        captureNotice();
        return;
    }
    art(Art::Shade,cx,h-73,w,146,.92f,0x050410,pi);
    // Fade to the weapon palette while keeping the live model clear.
    art(Art::Shade,edge-63,y,h,292,.948f,0x070717,pi*.5f);
    rect((edge+83+w)*.5f,y,w-edge-83,h,0x070717,.948f);
    art(Art::Aura,x,y-94,872,814,.108f,c);
    text("THE ARMORY",x,y-383,46,ivory,true,3.2f);
    rule(x,y-345,289,gold);
    text("CHOOSE YOUR WEAPON",x,y-313,18.5f,gold,false,3.26f);
    for(int i=0;i<3;++i){
        const auto& item=aspect(Arm(i));
        const V p=ui.layout.weapon(i);
        const bool current=i==choice,focus=i==ui.selected;
        const bool worn=Arm(i)==profile.arm;
        Hue trim=focus?ivory:current?item.color:worn?gold:0x736284;
        float z=p.z-(focus?4:0);
        if(current)art(Art::Aura,p.x,z,301,427,.64f+.075f*std::sin(ui.clock*3),item.color);
        rect(p.x,z,focus?167.f:163.f,focus?274.f:270.f,trim);
        rect(p.x,z,159,266,ink);
        illustration(Art::Arms,i,p.x,z,153,260,1,current?0xffffff:0xb1a2b9);
        if(!current)rect(p.x,z,153,260,0x110922,.25f);
        for(float side:{-1.f,1.f}){
            rhombus(p.x+side*80,z-133,9,trim);
            rhombus(p.x+side*80,z+133,9,trim);
        }
        if(!ui.pad){
            rhombus(p.x-58,z-110,24,trim);
            rhombus(p.x-58,z-110,21,ink);
            text(std::to_string(i+1),p.x-58,z-110,18.5f,ivory,true);
        }
        if(worn){
            rect(p.x,z+115,152,29,gold);
            rect(p.x,z+115,152,26,0x461727);
            text("EQUIPPED",p.x,z+115,16.3f,ivory,false,1.77f);
        }
    }
    text(kit.title,x,y+28,17.4f,c,false,3.32f);
    text(kit.name,x,y+76,49,ivory,true,.68f);
    rule(x,y+116,225,c);
    paragraph(kit.effect,x,y+150,506,22.7f,0xffebd8);
    const auto& v=kit.damage;
    text("COMBO DAMAGE",x-129,y+234,16.7f,gold,false,2.01f);
    text(std::to_string(v[0])+"   /   "+std::to_string(v[1])+"   /   "+std::to_string(v[2]),x-129,y+264,23.5f,ivory,true);
    text("MAX REACH",x+129,y+234,16.7f,gold,false,2.01f);
    text(value(std::max({kit.reach[0],kit.reach[1],kit.reach[2]}))+" m",x+129,y+264,24.3f,ivory,true);
    rect(x,y+249,1,48,gold,.46f);
    rhombus(x,y+249,6,gold);
    text(ui.pad?"A    Equip      /      B    Back":"Click or press 1 - 3 to equip",x,y+322,20,ivory,false,.5f);
    const V practice=ui.layout.practice();
    caption(practice.x,practice.z,248,ui.pad?"LS   PRACTICE":"F3   PRACTICE",ui.selected==4);
    caption(ui.layout.button(Screen::Armory,0).x,y+378,248,"BACK",ui.selected==3);
    rect(hero,y+381,685,59,ink,.38f);
    const char* inspect=ui.previewSlow?"Quarter speed":"Hold to slow";
    const bool playing=ui.previewPlaying&&!ui.previewFrozen;
    if(ui.pad){
        if(ui.previewFrozen)hint(hero-314,y+381,"LB","Resume",43);
        else if(playing)hint(hero-314,y+381,"LT",inspect,43);
        else hint(hero-314,y+381,"X","Preview combo",30);
        hint(hero-118,y+381,"RS","Rotate and zoom",43);
        if(playing)hint(hero+82,y+381,"LB","Freeze",43);
        hint(hero+214,y+381,"Y","Full view",32);
    }else{
        if(ui.previewFrozen)hint(hero-324,y+381,"F2","Resume",46);
        else if(playing)hint(hero-324,y+381,"SHIFT",inspect,74);
        else hint(hero-324,y+381,"SPACE","Preview combo",74);
        hint(hero-96,y+381,"DRAG","Rotate",64);
        if(playing)hint(hero+55,y+381,"F2","Freeze",46);
        else hint(hero+55,y+381,"WHEEL","Zoom",75);
        hint(hero+207,y+381,"H","Full view",32);
    }
}
void shrine()const{
    const Profile& p=ui.profile();
    float y=cy;
    frame(cx,y,1194,795,gold);
    text("Reliquary",cx,y-328,55,ivory,true,2);
    text(countLabel(p.cinders,"CINDER"),cx-529,y-337,20.5f,gold,false,1.67f,1,WIFALIGN_LEFT);
    text("BEST   /   "+std::to_string(p.best)+" OF 12",cx+529,y-337,20.5f,gold,false,1.67f,1,WIFALIGN_RIGHT);
    text(countLabel(p.wins,"WIN")+"    /    "+countLabel(p.attempts,"RUN"),
        cx-529,y-302,17.4f,muted,false,1,1,WIFALIGN_LEFT);
    std::string record=std::to_string(p.kills)+" SLAIN";
    if(p.fastest)record+="    /    "+duration(p.fastest*.001f)+" BEST";
    text(record,cx+529,y-302,17.4f,muted,false,1,1,WIFALIGN_RIGHT);
    rule(cx,y-281,318);
    int current=ui.selected<6?ui.selected:int(p.relic);
    const auto& focus=patron(House(current));
    for(int i=0;i<6;i++){
        const auto& god=patron(House(i));
        V center=ui.layout.shrine(i);
        float x=center.x,top=center.z;
        bool selected=ui.selected==i,locked=!p.unlocked(House(i)),owned=p.relic==House(i);
        if(selected)art(Art::Aura,x,top,301,339,.5f,god.color);
        frame(x,top,164,203,selected?ivory:owned?gold:0x9c835d,1,false);
        illustration(Art::Patrons,i,x,top-19,155,155,locked?.62f:1,locked?0x998495:0xffffff);
        if(locked){
            rect(x,top+36,155,40,ink,.813f);
            text("CLEAR "+std::to_string(god.clearToUnlock),x,top+36,17.1f,ivory,false,1.59f);
        }
        if(owned){
            rect(x,top-81,154,29,0x561329,.96f);
            text("EQUIPPED",x,top-81,16.3f,ivory,false,1.98f,1,WIFALIGN_CENTER,.076f);
        }
        text(god.name,x,top+78,23.5f,locked?muted:god.color,true,.42f);
        if(selected){
            rhombus(x,top+102,12,ivory);
            rhombus(x,top+102,7,god.color);
        }
    }
    text(focus.invocation,cx,y-8,29.3f,focus.color,true,.788f);
    text(focus.effect,cx,y+27,23,ivory);
    std::string info=ui.pad?"Press A to equip for your next descent.":"Click a portrait to equip its invocation for your next descent.";
    if(!p.unlocked(House(current)))info="Complete chamber "+std::to_string(focus.clearToUnlock)+" and finish the run to unlock.";
    text(info,cx,y+60,20,muted,false,.48f);
    const char* names[]={"Vitality","Fortune","Kindling","Difficulty"};
    const char* effect[]={"+5 starting health","+8 starting gold","+12 initial charge",""};
    for(int i=0;i<4;i++){
        V q=ui.layout.shrine(i+6);
        bool selected=ui.selected==i+6;
        frame(q.x,q.z,258,142,selected?ivory:muted,1,false);
        if(selected)rect(q.x,q.z,251,136,gold,.12f);
        text(names[i],q.x,q.z-40,25,ivory,true,.34f);
        if(i==3){
            text(difficultyName(p.heat),q.x,q.z-7,22,gold);
            text(p.wins?"CHANGE OATH":"WIN TO UNLOCK",q.x,q.z+42,16.7f,p.wins?cyan:muted,false,1.37f);
            continue;
        }
        text(effect[i],q.x,q.z-7,20.2f,gold);
        for(int j=0;j<3;j++){
            rhombus(q.x+22*(j-1),q.z+17,10,j<p.ranks[i]?cyan:0x674859);
        }
        bool done=p.ranks[i]>=3;
        text(done?"MAXIMUM":std::to_string(p.price(i))+"  CINDERS",q.x,q.z+44,17.7f,done||p.cinders>=p.price(i)?cyan:muted,false,1.34f);
    }
    text(ui.selected==9?"Open the Ember oaths to inspect guardian rematches and choose a difficulty.":
        "Clear chambers and complete optional feats for Cinders. Each rank applies to all new descents.",
        cx,y+283,20.6f,0xddc79f);
    caption(cx,y+338,319,"BACK",ui.selected==10);
    shelf();
}

void oaths()const{
    const auto& p=ui.profile();
    const Hue tones[]={0xff8a59,0x68e8ef,0xffbb60};
    const char* names[]={"Shattered Ground","Crosscurrent","Twin Eclipse"};
    const char* detail[]={"Bront splits the floor in three after he charges. Move between the cracks.",
                          "Thessa sends a second tide from the side. Save a dash for the crossing.",
                          "Avar binds two rays into a rotating cross. Keep moving in a wide circle."};
    frame(cx,cy,1220,811,gold);
    text("Ember Oaths",cx,cy-340,54,ivory,true,1.69f);
    text("Each oath includes the earlier trials and offers a weapon mastery in your first draw.",cx,cy-285,22,gold);
    for(int i=1;i<=3;++i){
        Hue tone=tones[i-1];
        bool focus=ui.selected==i,locked=i>p.maxDifficulty(),active=p.heat==i;
        V pos=ui.layout.oath(i);
        float x=pos.x,y=pos.z;
        if(focus){
            art(Art::Aura,x,y,567,716,.49f,tone);
            rect(x,y,364,476,tone);
        }
        frame(x,y,354,465,focus?ivory:locked?muted:tone);
        illustration(Art::Guardians,i-1,x,y-109,336,229,1,locked?0x917987:0xffffff,1,.121f);
        rect(x,y+6,335,2.4f,tone);
        rect(x,y-193,219,38,ink,.91f);
        text(upper(difficultyName(i)),x,y-193,20.2f,tone,false,2.95f);
        text(names[i-1],x,y+41,30.2f,ivory,true,.4f);
        paragraph(detail[i-1],x,y+84,307,21.5f,0xf5ebdf);
        Hue tag=locked?muted:active?cyan:gold;
        rect(x,y+192,311,42,tag,.114f);
        std::string action=locked?i==1?"WIN TO UNLOCK":"BEAT "+upper(difficultyName(i-1)):
            active?"EQUIPPED":p.topHeat>=i?"CLEARED   /   EQUIP":"EQUIP OATH";
        text(action,x,y+193,17.7f,tag,false,1.48f);
    }
    text("Foes grow tougher, hit harder and attack faster. Earn 2 extra Cinders per rematched guardian.",
         cx,cy+272,20.9f,0xead6c1);
    auto left=ui.layout.oath(0),right=ui.layout.oath(4);
    caption(left.x,left.z,341,p.heat?"EQUIP OATHBOUND":"OATHBOUND   /   EQUIPPED",ui.selected==0);
    caption(right.x,right.z,341,"BACK",ui.selected==4);
}

void grimoire(const Battle& b)const{
    frame(cx,cy,1188,801,gold);
    journalTabs(b);
    if(ui.leaf==1){route(b);return;}
    if(ui.leaf==2){bonds(b);return;}
    V focus=ui.layout.page(0);
    int entry=std::clamp(ui.selected,0,b.book.count);
    Gift g=entry?b.book.list[entry-1]:Gift::None;
    const auto& info=giftInfo(g);
    House h=entry?info.house:b.invocation;
    const auto& god=patron(h);
    frame(focus.x,cy-9,325,464,god.color);
    bool special=entry&&rarity(g)==GradeOfGift::Keepsake;
    if(entry&&rarity(g)==GradeOfGift::Mastery)illustration(Art::Masteries,int(g)-int(Gift::Sunwheel),focus.x,cy-119,310,228);
    else if(special)illustration(Art::Havens,g>=Gift::Crescent,focus.x,cy-119,310,228,1,0xffffff,1,.32f);
    else illustration(Art::Patrons,int(h),focus.x,cy-119,310,228);
    text(entry?info.focus:"INVOCATION",focus.x,cy+21,18.3f,god.color,false,1.77f);
    text(entry?info.name:god.invocation,focus.x,cy+64,29.7f,ivory,true,.3f);
    paragraph(entry?info.description:god.effect,focus.x,cy+107,290,21.5f,0xeee0cd);
    V origin=ui.layout.page(1);
    float x=origin.x+169;
    if(!b.book.count)text("Your first blessing awaits.",x,cy-30,29,ivory,true);
    for(int i=1;i<=b.book.count;i++){
        V q=ui.layout.page(i);
        auto id=b.book.list[i-1];
        const auto& v=giftInfo(id);
        bool selected=entry==i;
        Hue c=patron(v.house).color;
        rect(q.x,q.z,321,56,selected?c:0x554451);
        rect(q.x,q.z,318,53,selected?0x382432:0x141425);
        if(rarity(id)==GradeOfGift::Mastery)illustration(Art::Masteries,int(id)-int(Gift::Sunwheel),q.x-130,q.z,48,48);
        else if(rarity(id)==GradeOfGift::Keepsake)illustration(Art::Havens,id>=Gift::Crescent,q.x-130,q.z,48,48);
        else illustration(Art::Patrons,int(v.house),q.x-130,q.z,48,48);
        text(v.name,q.x-92,q.z+1,21.5f,selected?ivory:c,true,.13f,1,WIFALIGN_LEFT);
        if(rarity(id)!=GradeOfGift::Common)rhombus(q.x+139,q.z,10,rarity(id)==GradeOfGift::Rare?gold:purple);
    }
    text(aspect(b.arm).name,focus.x,cy+248,24.3f,aspect(b.arm).color,true,.41f);
    text(patron(b.invocation).invocation,focus.x,cy+281,24.3f,patron(b.invocation).color,true,.41f);
    text(std::to_string(b.kills)+"  SLAIN     /     "+duration(b.time)+"     /     +"+std::to_string(b.passiveDamage())+"%  DAMAGE",
         x,cy+261,20.31f,gold,false,1.3f);
    text(countLabel(b.feats,"FEAT")+"     /     "+countLabel(earnings(b),"CINDER")+" EARNED",x,cy+292,18.3f,muted,false,1.33f);
    caption(cx,cy+339,309,ui.pad?"B    RETURN":"TAB    RETURN",true);
}
void outcome(const Battle& b){
    bool win=b.result==Result::Victory;
    Hue accent=win?gold:red;
    float center=ui.layout.endingX();
    backdrop(win?Art::Dawn:Art::Embers);
    art(Art::Aura,center,cy,std::max(1380.f,w*.86f),h*1.52f,.96f,0x020714);
    art(Art::Aura,center,cy-181,916,513,.28f,win?0xb05a21:0x8e112b);
    art(Art::Shade,cx,h-59,w,119,.62f,0x030312,pi);
    if(!ui.options.gentle)for(int j=0;j<68;++j){
        Dice r{uint32_t(j+38)*63851u};
        float life=frac(ui.clock*r.range(.047f,.123f)+r.unit()),a=r.unit()*tau;
        float x=w*r.range(.506f,1.029f)+48*std::cos(life*6+a),y=h*(.97f-.96f*life);
        float size=r.range(1.33f,4.35f),strength=std::sin(life*pi)*.84f;
        art(Art::Aura,x,y,size*6,size*6,strength*.59f,win?0xff980a:0xfe2815);
        rect(x,y,size,size*2.15f,win?ivory:0xff6935,strength,.38f+std::sin(a+life*9));
    }
    if(!ui.options.gentle)rect(cx,cy,w,h,0x03030c,1-smooth(ui.age*3.48f));
    std::string story=win?"THE SUN RISES AGAIN":"FALLEN TO "+upper(foeName(b.cause))+"    /    "+upper(b.room.name());
    text(story,center,cy-344,21.7f,gold,false,3.54f);
    text(win?"VICTORY":"GAME OVER",center,cy-247,105,win?ivory:0xffbaac,true,3.4f);
    rule(center,cy-182,661,accent);
    std::string stats=std::to_string(cleared(b))+" / 12  CLEARED     /     "+std::to_string(b.kills)+
        "  SLAIN     /     "+countLabel(b.perfect,"EVADE")+"     /     "+duration(b.time);
    text(stats,center,cy-133,23.6f,ivory,false,1.18f);
    float step=54;
    for(int i=0;i<b.book.count;i++){
        Gift g=b.book.list[i];const auto& info=giftInfo(g);
        float x=center+(i-(b.book.count-1)*.5f)*step;
        rect(x,cy-63,49,49,patron(info.house).color);
        if(rarity(g)==GradeOfGift::Mastery)illustration(Art::Masteries,int(g)-int(Gift::Sunwheel),x,cy-63,45,45);
        else if(rarity(g)==GradeOfGift::Keepsake)illustration(Art::Havens,g>=Gift::Crescent,x,cy-63,45,45);
        else illustration(Art::Patrons,int(info.house),x,cy-63,45,45);
        if(rarity(g)!=GradeOfGift::Common)rhombus(x,cy-40,8.6f,rarity(g)==GradeOfGift::Bond?purple:gold);
    }
    text("+"+countLabel(earnings(b),"CINDER")+"    /    "+countLabel(b.feats,"FEAT"),center,cy+9,25.9f,gold,true,1.53f);
    std::string unlock;
    for(int i=0;i<patronCount;i++){
        const auto& god=patron(House(i));
        if(god.clearToUnlock>ui.previousBest&&god.clearToUnlock<=cleared(b)){
            if(!unlock.empty())unlock+=", ";
            unlock+=god.name;
        }
    }
    if(ui.profile().maxDifficulty()>ui.previousOath){
        if(!unlock.empty())unlock+=", ";
        unlock+=difficultyName(ui.profile().maxDifficulty());
    }
    text(unlock.empty()?"Visit the Reliquary to spend Cinders and equip invocations.":"New in the Reliquary    /    "+unlock,
         center,cy+56,21.3f,cyan,false,.38f);
    text("SEED   0x"+code(b.seed)+"      /      "+upper(difficultyName(b.heat)),center,cy+97,18.6f,muted,false,1.53f);
    button(0,"NEW RUN");button(1,"SAME SEED");button(2,"MAIN MENU");
    text(ui.pad?"Y    Quick restart        /        View    Inspect build":"R    Quick restart        /        Tab    Inspect build",
        center,cy+368,20,gold,false,1);
}
void abandon(){
    frame(cx,cy,731,396,gold);
    text("Start a new descent?",cx,cy-123,43,ivory,true,1);
    text("This replaces the current room checkpoint and unbanked Cinders.",cx,cy-53,21.6f,0xf4cab7);
    button(0,"GO BACK");button(1,"START OVER");
}
