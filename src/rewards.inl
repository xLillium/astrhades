// Choice screens drawn by Painter. Measurements use the same Layout as hit tests.
void frame(float x,float y,float a,float b,Hue trim,float opacity=1,bool ornate=true)const{
    rect(x,y,a+8,b+8,0x03010a,.89f*opacity);
    rect(x,y,a,b,trim,.92f*opacity);
    rect(x,y,a-3.6f,b-3.6f,0x0e0b19,opacity);
    for(float side:{-1.f,1.f})for(float level:{-1.f,1.f}){
        float u=x+side*a*.5f,v=y+level*b*.5f;
        if(ornate){
            rect(u-side*24,v-level*6.4f,36,1.3f,trim,.718f*opacity);
            rect(u-side*6.4f,v-level*24,1.3f,36,trim,.718f*opacity);
        }
        rhombus(u,v,ornate?10.f:6.f,trim,opacity);
        if(ornate)rhombus(u,v,5.6f,ink,opacity);
    }
}
void caption(float x,float y,float width,std::string label,bool focus,Hue tone=gold,float a=1)const{
    if(focus)art(Art::Aura,x,y,width*1.49f,124,.39f*a,tone);
    rect(x,y,width,46,focus?tone:0x826b50,a);
    rect(x,y,width-3,43,focus?0x51192a:0x100f20,a);
    for(float d:{-1.f,1.f}){
        rhombus(x+d*width*.5f,y,10,tone,a);
        rhombus(x+d*width*.5f,y,6,ink,a);
    }
    text(label,x,y+.5f,20.5f,focus?ivory:tone,false,1.38f,a,WIFALIGN_CENTER,.076f);
}
void wallet(const Battle& b,float y,float width)const{
    text(std::to_string(b.hero.hp)+" / "+std::to_string(b.capacity())+"  HP",cx-width,y,21.5f,0xff9297,false,1.21f);
    text(std::to_string(b.gold)+"  GOLD",cx+width,y,21.5f,gold,false,1.21f);
    for(float sign:{-1.f,1.f})rhombus(cx+sign*(width-93),y,7.1f,sign<0?red:gold);
}

void rewards(const Battle& b)const{
    rect(cx,cy,w,h,0x050414,.795f);
    bool opening=b.source==Source::First;
    std::string earned;
    if(opening)earned=b.heat?upper(difficultyName(b.heat))+"   /   OPENING  PACT":"A  PACT  BEFORE  THE  GATES";
    else if(b.source==Source::Merchant)earned="A  GIFT  FROM  THE  WELL";
    else{
        earned=upper(b.room.name())+"   /   CLEARED";
        if(b.rematch())earned+="   /   +2 BONUS CINDERS";
        if(b.room.type!=RoomType::Entry&&!b.room.boss())earned+="   /   "+upper(contract(b.room.type).prize);
    }
    wallet(b,cy-383,507);
    text(earned,cx,cy-397,18.3f,gold,false,2.44f);
    text("Choose a blessing",cx,cy-346,56,ivory,true,1.9f);
    float t=b.phaseTime;
    for(int i=0;i<3;i++){
        V center=ui.layout.card(i);
        Gift g=b.offers[i];
        auto& info=giftInfo(g);
        auto& god=patron(info.house);
        auto grade=rarity(g);
        bool selected=i==ui.card;
        bool bond=grade==GradeOfGift::Bond;
        bool rare=grade==GradeOfGift::Rare;
        bool mastery=grade==GradeOfGift::Mastery;
        Hue accent=god.color;
        float a=ui.options.gentle?1:smooth((t-.054f*i)*4.98f);
        float x=center.x,y=center.z+42*(1-a)-(selected?10:0);
        float shimmer=.49f+.48f*std::cos(ui.clock*3.1f);
        if(a<.003f)continue;
        if(selected){
            art(Art::Aura,x,y,582,907,(.39f+.139f*shimmer)*a,accent);
            rect(x,y,366,569,gold,a*.96f);
            rect(x,y,361,564,ink,a);
        }
        frame(x,y,352,556,selected?ivory:accent,a);
        illustration(mastery?Art::Masteries:Art::Patrons,mastery?int(g)-int(Gift::Sunwheel):int(info.house),
                     x,y-127,333,281,a,selected?0xffffff:0xe9e2e8,1+.017f*shimmer,mastery?.47f:.293f);
        art(Art::Shade,x,y-11,333,54,.78f*a,0x110b1b,pi);
        rect(x,y+14,335,2.25f,accent,a);
        if(selected){
            for(float q:{-1.f,1.f}){
                rect(x+q*169,y-115,2,298,ivory,.52f*a);
                rhombus(x+q*174,y+14,9,ivory,a);
            }
        }
        // The small enamel lozenge is also the keyboard shortcut.
        rhombus(x-137,y-238,40,ink,a);
        rhombus(x-137,y-238,36,gold,a);
        rhombus(x-137,y-238,32,0x130d1c,a);
        text(std::to_string(i+1),x-137,y-237.5f,24.5f,ivory,true,.4f,a);
        if(mastery){
            rect(x+87,y-240,144,31,cyan,a);
            rect(x+87,y-240,141,28,ink,a);
            text("MASTERY",x+87,y-239.8f,17.5f,cyan,false,2.13f,a,WIFALIGN_CENTER,.08f);
        }else if(rare||bond){
            Hue shade=bond?0xff94d5:0xffdf8f;
            rect(x+113,y-240,99,31,shade,a);
            rect(x+113,y-240,96,28,ink,a);
            text(bond?"BOND":"RARE",x+113,y-239.8f,17.5f,shade,false,2.15f,a,WIFALIGN_CENTER,.08f);
        }
        if(bond){
            rect(x+126,y-19,64,64,patron(info.partner).color,a);
            illustration(Art::Patrons,int(info.partner),x+126,y-19,60,60,a);
        }
        std::string label=upper(god.name)+(bond?"  +  "+upper(patron(info.partner).name):"   /   "+std::string(god.domain));
        if(mastery)label=upper(aspect(b.arm).name)+"   /   "+std::string(god.domain);
        text(label,x,y+44,18.7f,accent,false,1.87f,a,WIFALIGN_CENTER,.057f);
        text(info.name,x,y+87,32.9f,ivory,true,.17f,a);
        rule(x,y+114,232,accent,.71f*a);
        paragraph(info.description,x,y+146,302,22.64f,0xf5ebdf,a);
        rect(x,y+243,309,41,accent,.117f*a);
        text(bond?"BONDED POWER":info.focus,x,y+244,18.1f,accent,false,2.44f,a,WIFALIGN_CENTER,.083f);
        if(selected){
            rhombus(x,y+277,16.3f,gold,a);
            rhombus(x,y+277,11.3f,ink,a);
            rhombus(x,y+277,6.6f,accent,a);
        }
    }
    std::string price=b.bonusDraw?"FREE":"16 GOLD";
    caption(cx,cy+338,315,(ui.pad?"Y":"R")+std::string("    REDRAW   /   ")+price,ui.card==3,
            b.gold<b.redrawPrice()?muted:gold);
    if(ui.pad)hint(cx-566,cy+338,"A","Choose",26);
    else hint(cx-566,cy+338,"1  2  3","Choose",69);
    hint(cx+374,cy+338,ui.pad?"VIEW":"TAB","Your build",ui.pad?57.f:46.f);
    auto note=b.room.boss()&&b.source==Source::Chamber?"Masteries change how your weapon fights and count toward their patron's bonds.":
        opening&&b.heat?"A mastery is available early. Redraw to see your other weapon technique.":
        opening?"Choose one power to keep until the end of this descent.":
        b.bonusDraw?"One free redraw per realm. Visit two patrons to unlock their shared blessings.":
        "Powers from different patrons can unlock their shared blessings.";
    text(note,cx,cy+398,20.6f,0xd7bb94,false,.34f);
}

void shop(const Battle& b)const{
    rect(cx,cy,w,h,0x030211,.73f);
    frame(cx,cy,993,732,gold);
    text("LAST STOP BEFORE THE GUARDIAN",cx,cy-311,18.3f,cyan,false,2.35f);
    text("The Wishing Well",cx,cy-250,58,ivory,true,1);
    rule(cx,cy-204,387);
    wallet(b,cy-198,354);
    const char* names[]={"Water of life","Gilded heart","Sealed blessing"};
    const char* effect[]={"Restore 35 health.","Gain 20 maximum health and heal 20.","Choose one of three blessings. At least one rare or bond."};
    Hue colors[]={cyan,red,gold};
    for(int i=0;i<3;i++){
        V c=ui.layout.shop(i);
        bool sold=(b.shopMask&(1<<i))!=0,focus=ui.card==i;
        Hue tint=colors[i];
        float a=sold?.45f:1;
        if(focus)art(Art::Aura,c.x,c.z,977,202,.29f,tint);
        frame(c.x,c.z,865,101,focus?ivory:muted,.96f,false);
        if(focus)rect(c.x,c.z,859,96,tint,.085f);
        rhombus(c.x-374,c.z,48,tint,a);
        rhombus(c.x-374,c.z,43,ink,a);
        text(std::to_string(i+1),c.x-374,c.z,28,tint,true,.8f,a);
        text(names[i],cx-314,c.z-14,31,tint,true,.34f,a,WIFALIGN_LEFT);
        text(effect[i],cx-314,c.z+19,21.6f,ivory,false,.12f,a,WIFALIGN_LEFT);
        std::string tag=sold?"SOLD":i==0&&b.hero.hp==b.capacity()?"FULL":std::to_string(shopPrice[i])+"  GOLD";
        text(tag,cx+345,c.z,21.4f,b.canBuy(i)?gold:sold?muted:red,false,1.46f,1,WIFALIGN_CENTER,.069f);
    }
    text(ui.pad?"A    Purchase        /        B    Leave":"Click or press 1-3 to purchase. Each offering can be bought once.",cx,cy+249,20,muted);
    caption(cx,cy+301,309,"LEAVE THE WELL",ui.card==3);
}

void intro(const Battle& b)const{
    int k=b.room.realm();
    const char* names[]={"Bront","Thessa","Avar"};
    const char* titles[]={"THE CHAINKEEPER","THE UNDERTOW","THE SUN EATER"};
    const char* words[]={"Every chain here bears a name. I saved one for you.",
        "I know the sound of your last breath.","I buried the sun. What will you bring me instead?"};
    // Characters remember the previous descent and notice a few gifts.
    const char* returned[]={"I forged another link while you were gone.",
        "I let the river keep your footprints. All the way back here.",
        "I have tasted daylight once. I am still hungry."};
    const char* challenge[]={"So the liberator returns. Hold still.",
        "The sun is up. Why are you still down here?",
        "You took the sun from me. Shall we wager it again?"};
    const auto& profile=ui.profile();
    const char* line=words[k];
    if(profile.attempts>1&&profile.best>=b.wave-1)line=returned[k];
    if(profile.wins>0)line=challenge[k];
    if(k==1&&b.has(Gift::Shoal))line="Those little traitors used to swim in my crown.";
    if(k==2&&b.has(Gift::Meteor))line="You brought me a star. How thoughtful.";
    if(b.rematch())line=k==0?"This time, the stone remembers every step.":
        k==1?"You watched the shore. You forgot the river.":"Two suns. Two shadows. Still just one of you.";
    const Hue accents[]={0xff7941,0x79faff,0xffc054};
    float a=ui.options.gentle?1:smooth(b.phaseTime*3.4f)*smooth((introductionTime-b.phaseTime)*5.2f);
    float shift=ui.options.gentle?0:38*(1-a);
    rect(cx,cy,w,h,0x060417,.712f*a);
    float left=cx-358-shift,right=cx+201+shift;
    art(Art::Aura,left,cy,862,1032,.31f*a,accents[k]);
    frame(left,cy,366,703,accents[k],a);
    illustration(Art::Guardians,k,left,cy,347,682,a);
    text("GUARDIAN   /   "+std::string(roman[k+1]),right,cy-198,22.5f,accents[k],false,4,a);
    text(names[k],right,cy-93,121,ivory,true,3.54f,a);
    text(titles[k],right,cy+1,32,accents[k],true,3.72f,a);
    rule(right,cy+49,478,accents[k],a);
    paragraph(line,right,cy+110,603,27.7f,ivory,a);
    if(b.rematch()){
        const char* trials[]={"SHATTERED GROUND","CROSSCURRENT","TWIN ECLIPSE"};
        text(upper(difficultyName(b.heat))+"    /    "+trials[k],right,cy+221,20.7f,accents[k],false,1.84f,a);
    }
    text(ui.pad?"A    SKIP":"SPACE    SKIP",right,cy+289,18,muted,false,1.82f,a);
}

void visit(const Battle& b)const{
    bool smith=b.room.realm()==2;
    Hue c=smith?0xffba70:0x68ffdc;
    art(Art::Aura,cx,71,854,252,.98f,ink);
    text("HAVEN   /   "+upper(realmName(b.room.realm())),cx,46,19.5f,c,false,3);
    text(b.room.name(),cx,93,42.4f,ivory,true,1.53f);
    rule(cx,127,336,c);
    art(Art::Aura,cx,h-96,869,269,.987f,ink);
    bool walking=b.walkingTo==3;
    std::string label=walking?"APPROACHING ":ui.pad?"A    MEET ":"F    MEET ";
    caption(cx,h-108,357,label+upper(b.room.traveler()),true,c);
    text(walking?"Move to cancel":ui.pad?"Walk into the ring or press A.":"Walk into the ring, click the traveler or press F.",
        cx,h-54,21,ivory,false,.41f);
    wallet(b,h-93,467);
}
void pact(const Battle& b)const{
    int k=b.room.realm()-1;
    const Hue c=k?0xffb76b:0x65ffe1;
    float x=cx+242;
    auto& host=b.room;
    const auto button=ui.layout.visitorToggle();
    const float px=button.x;
    const bool live=ui.liveGift(b);
    if(live){
        // Leave the left of the frame open to the shoulder camera.
        const float split=cx-122;
        rect((w+split)*.5f,cy,w-split,h,0x050415,.894f);
        art(Art::Shade,split-75,cy,h,150,.86f,0x050415,pi*.5f);
        art(Art::Shade,px,cy+392,split*1.35f,297,.945f,0x050415,pi);
        rect(split,cy,1.3f,771,c,.61f);
        for(float sign:{-1.f,1.f}){
            rhombus(split,cy+sign*386,8,c);
            rhombus(split,cy+sign*386,4.2f,ink);
        }
    }else{
        rect(cx,cy,w,h,0x030312,.84f);
        art(Art::Aura,px,cy,812,1058,.41f,c);
        frame(px,cy-45,461,613,c);
        illustration(Art::Havens,k,px,cy-45,443,596);
    }
    caption(px,button.z,256,std::string(ui.pad?"Y    ":"V    ")+(live?"ILLUSTRATION":"LIVE PORTRAIT"),false,c);
    text(k?"THE STARSMITH":"THE FERRY KEEPER",x,cy-349,18.3f,c,false,3.8f);
    text(host.traveler(),x,cy-282,73,ivory,true,2.4f);
    rule(x,cy-228,383,c);
    const char* voices[][3]={
        {"These fish remember the sun. Take one of my charms and see if they remember the way.",
         "The dead pay for passage. You still have a pulse. That makes this one a gift.",
         "Bront kept my boat chained for a century. For that broken lock, you deserve a little luck."},
        {"Avar took the sky. I kept a few of the stars. Tell me where to put one.",
         "Everyone asks for a sharper blade. Have you ever tried dropping a star on someone?",
         "That crack in your armor? Leave it. The dawn will need a way to get out."}
    };
    const char* greeting=voices[k][host.seed%3];
    if(k&&b.has(Gift::Shoal))greeting="Nema sent her fish? Keep them out of the forge. I lost a whole sky to them once.";
    else if(k&&b.has(Gift::Toll))greeting="River gold is soft. Let me show you something that holds an edge.";
    else if(!k&&b.hero.hp<40)greeting="Sit by the lantern for a moment. That knot will hold you together if you let it.";
    else if(!k&&ui.profile().wins)greeting="Look. The river has a color again. We have you to thank for that.";
    paragraph(greeting,x,cy-190,609,24.5f,0xf6e6d2);
    for(int i=0;i<3;i++){
        V q=ui.layout.pact(i);
        Gift g=b.offers[i];
        auto& info=giftInfo(g);
        Hue tone=patron(info.house).color;
        bool active=ui.card==i;
        if(active)art(Art::Aura,q.x,q.z,809,207,.32f,tone);
        frame(q.x,q.z,647,124,active?ivory:0x9e865a,1,false);
        if(active)rect(q.x,q.z,640,117,tone,.114f);
        rhombus(q.x-270,q.z,51,tone);rhombus(q.x-270,q.z,46,ink);
        text(std::to_string(i+1),q.x-270,q.z,27,tone,true,1.21f);
        text(info.name,q.x+22,q.z-31,28.7f,tone,true,.32f);
        paragraph(info.description,q.x+22,q.z+5,509,21.32f,ivory);
    }
    text("CHOOSE ONE KEEPSAKE",x,cy+340,19.8f,gold,false,2.11f);
    text(ui.pad?"A    Choose       /       View    Your build":"Click or press 1 - 3     /     Tab    Your build",
        x,cy+376,19.7f,ivory,false,.54f);
    text(std::to_string(b.hero.hp)+" / "+std::to_string(b.capacity())+"  HP       /       "+std::to_string(b.gold)+"  GOLD",
        px,cy+368,21.3f,gold,false,1.21f);
}
