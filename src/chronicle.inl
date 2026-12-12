// The reliquary is permanent. The build page and outcome reflect one descent.
void armory()const{
    auto& profile=ui.profile();
    rect(cx,cy,w,h,0x080615,.74f);
    text("Choose your weapon",cx,cy-382,54,ivory,true,1.5f);
    text("FOR YOUR NEXT DESCENT",cx,cy-336,18.3f,gold,false,3.8f);
    for(int i=0;i<3;++i){
        auto& kit=aspect(Arm(i));
        Hue c=kit.color;
        bool selected=i==ui.selected;
        bool equipped=profile.arm==Arm(i);
        V center=ui.layout.card(i);
        float x=center.x,y=center.z-(selected?5:0);
        if(selected){
            art(Art::Aura,x,y,622,896,.44f+.09f*std::sin(ui.clock*3),c);
            rect(x,y,367,649,gold);
        }
        frame(x,y,357,639,selected?ivory:equipped?gold:c);
        rect(x,y-98,338,425,c,.092f);
        for(float side:{-1.f,1.f}){
            float line=x+side*111;
            rect(line,y-98,1.6f,425,c,.676f);
            for(int j=0;j<7;j++){
                float level=y-98+(j-3)*49.f;
                float col=x+side*143;
                rhombus(col,level,9,c,.37f);
                rhombus(col,level,6,ink,.88f);
            }
        }
        illustration(Art::Arms,i,x,y-98,213,425,1,selected?0xffffff:0xe9dae7);
        if(!ui.pad){
            rhombus(x-143,y-280,33,c);
            rhombus(x-143,y-280,30,ink);
            text(std::to_string(i+1),x-143,y-280,22,c,true,.18f);
        }
        if(equipped){
            rect(x,y+104,152,29,gold);
            rect(x,y+104,149,26,0x551529);
            text("EQUIPPED",x,y+104,16.3f,ivory,false,1.78f);
        }
        text(kit.title,x,y+142,18.1f,c,false,2.4f);
        text(kit.name,x,y+184,36,ivory,true,.4f);
        rule(x,y+211,175,c);
        paragraph(kit.effect,x,y+239,313,21,0xffebd8);
    }
    caption(cx,cy+384,323,"BACK",ui.selected==3);
    text(ui.pad?"A    Equip":"Click or press 1 - 3 to equip",cx-544,cy+384,19.5f,ivory,false,.5f,1,WIFALIGN_LEFT);
    text(ui.pad?"B    Back":"Esc    Back",cx+544,cy+384,19.5f,ivory,false,.5f,1,WIFALIGN_RIGHT);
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
