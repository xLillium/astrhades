void shelf()const{
    V p=ui.layout.bookshelf();
    caption(p.x,p.z,286,ui.pad?"Y    COLLECTION":"G    COLLECTION",false);
}

// Show the full catalogue, including how to find a power before discovering it.
// Only a finished descent adds to the permanent record.
void collection(const Battle& b)const{
    uint64_t active=ui.screen==Screen::Build?b.book.mask:0;
    uint64_t discovered=ui.profile().discovered|active;
    auto known=[&](Gift g){return (discovered&(1ull<<int(g)))!=0;};
    int total=0;
    for(int i=0;i<giftCount;i++)total+=known(Gift(i));
    frame(cx,cy,1192,797,gold);
    text("Book of Powers",cx,cy-335,47,ivory,true,1.66f);
    text("DISCOVERED   "+std::to_string(total)+" / "+std::to_string(giftCount),cx+540,cy-335,19.5f,gold,false,1.29f,1,WIFALIGN_RIGHT);
    text(ui.pad?"LB  /  RB    PATRON":"LEFT  /  RIGHT    PATRON",cx-540,cy-335,17.4f,muted,false,1.32f,1,WIFALIGN_LEFT);
    for(int i=0;i<patronCount;++i){
        V q=ui.layout.domain(i);
        const auto& god=patron(House(i));
        int count=0;
        for(auto g:catalog(House(i)))count+=known(g);
        bool selected=i==ui.library;
        if(selected)art(Art::Aura,q.x,q.z,327,244,.58f,god.color);
        frame(q.x,q.z,168,113,selected?ivory:god.color,1,false);
        if(selected)rect(q.x,q.z,163,108,god.color,.153f);
        illustration(Art::Patrons,i,q.x-42,q.z,75,103,1,selected?0xffffff:0xd9cdde,1,.43f);
        text(god.name,q.x+39,q.z-21,22.9f,god.color,true,.09f);
        text(std::to_string(count)+" / 8",q.x+39,q.z+14,19,count==8?cyan:ivory,false,.62f);
        if(selected)rhombus(q.x,q.z+55,10.5f,gold);
    }
    const auto list=catalog(House(ui.library));
    const auto& god=patron(House(ui.library));
    const Hue c=god.color;
    const char* grades[]={"BLESSING","RARE","BOND","KEEPSAKE","MASTERY"};
    for(int i=0;i<perHouse;++i){
        V q=ui.layout.entry(i);
        Gift g=list[i];
        bool hover=i==ui.highlight,ready=known(g);
        Hue tone=active&(1ull<<int(g))?cyan:ready?c:0x957970;
        rect(q.x,q.z,444,47,hover?ivory:ready?0x806444:0x3e3442);
        rect(q.x,q.z,441,44,hover?0x4c1d32:0x14121f);
        rhombus(q.x-196,q.z,12,tone);
        if(!ready)rhombus(q.x-196,q.z,8.8f,ink);
        text(giftInfo(g).name,q.x-173,q.z+1,22.4f,hover?ivory:ready?c:0xd5c4ba,true,.06f,1,WIFALIGN_LEFT);
        text(grades[int(rarity(g))],q.x+200,q.z+.5f,15.8f,hover?ivory:tone,false,1.22f,1,WIFALIGN_RIGHT);
    }
    Gift g=list[ui.highlight];
    const auto& gift=giftInfo(g);
    auto grade=rarity(g);
    bool technique=grade==GradeOfGift::Mastery;
    bool visitor=grade==GradeOfGift::Keepsake;
    bool bond=grade==GradeOfGift::Bond;
    float x=cx+239;
    frame(x,cy+68,592,420,c);
    float px=x-177,py=cy-29;
    rect(px,py,167,167,c);
    if(technique)illustration(Art::Masteries,int(g)-int(Gift::Sunwheel),px,py,163,163);
    else if(visitor)illustration(Art::Havens,g>=Gift::Crescent,px,py,163,163,1,0xffffff,1,.19f);
    else illustration(Art::Patrons,ui.library,px,py,163,163);
    if(bond){
        rect(px+61,py+57,75,75,patron(gift.partner).color);
        illustration(Art::Patrons,int(gift.partner),px+61,py+57,71,71);
    }
    text(gift.focus,x+89,cy-88,17.3f,c,false,1.78f);
    text(gift.name,x+89,cy-36,32.1f,ivory,true,.21f);
    bool equipped=bool(active&(1ull<<int(g)));
    text(equipped?"IN THIS RUN":known(g)?"DISCOVERED":"UNDISCOVERED",
        x+89,cy+17,18.3f,equipped?cyan:known(g)?gold:muted,false,1.69f);
    paragraph(gift.description,x,cy+95,519,22.8f,ivory);
    rule(x,cy+169,321,c);
    std::string where=std::string("Look for ")+god.name+" at the gates and on blessing cards.";
    if(grade==GradeOfGift::Rare)where="Earn rare choices from ward chambers, elite hunts and guardians.";
    if(bond)where=std::string("Choose a power from both ")+god.name+" and "+patron(gift.partner).name+" to add this bond to future draws.";
    if(visitor)where=g>=Gift::Crescent?"Visit Ione in the Star Forge after defeating Thessa.":"Meet Nema at Lantern Quay after defeating Bront.";
    if(technique)where=std::string("Enter with ")+aspect(masteryArm(g)).name+" and defeat Bront or Thessa. A redraw can change the mastery.";
    paragraph(where,x,cy+207,513,20.7f,0xf2cb91);
    caption(cx,cy+339,309,ui.pad?"B    RETURN":"ESC    RETURN",true);
    text(ui.pad?"D-pad    Browse":"Up / Down    Browse",cx-535,cy+339,19.7f,muted,false,.42f,1,WIFALIGN_LEFT);
    text("Finish a run to keep discoveries.",cx+535,cy+339,18.4f,muted,false,.23f,1,WIFALIGN_RIGHT);
}
