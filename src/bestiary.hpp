#pragma once
#include "combat.hpp"

namespace vow::bestiary {
// Preserve the encounter enum order on disk. The book puts the three
// guardians first, then the creatures and the two travelers.
struct Action {
    const char* clip;
    const char* label;
    const char* tell;
};
struct Page {
    int role;
    const char *name,*title,*story;
    unsigned color;
    float scale,half,height;
    Action moves[8];
    int count()const{
        int i=0;
        while(i<8&&moves[i].clip)++i;
        return i;
    }
};
inline constexpr Action guard={"Guard","Sanctuary","While the seal holds, hunt the creatures that keep it alive."};
inline constexpr Action sweep={"Sweep","Reaping arc","Watch the shoulders turn. Leave the red circle before the return swing."};
inline constexpr Action dash={"Dash","Charge","When the line locks, dash across it. The charge carries straight through."};
inline constexpr Action quake={"Quake","Rupture","Watch for the raised arms. Get clear of the marked ground before the blow."};
inline constexpr Action fan={"Fan","Scatter","The spread opens as it travels. Slip between the outer bolts."};
inline constexpr Action orbit={"Orbit","Procession","The sparks travel in a ring. Find a gap before stepping inside."};
inline constexpr Action surge={"Surge","Surge","Follow the first wave out. Watch for the next one as you move back in."};
inline constexpr Page pages[]={
    {7,"Bront","THE CHAINKEEPER",
     "For a century he held a little boat fast to the quay. The river rose until the dead could walk across.",
     0xff9766,.85f,1.66f,1.28f,
     {dash,sweep,quake,surge,guard,{"Move","Pursuit","Heavy feet announce the Keeper long before you see his horns."}}},
    {8,"Thessa","THE UNDERTOW",
     "She wears one pearl for every voice that called to her from the deep. The oldest ones still sing.",
     0x72ffeb,.84f,1.787f,1.478f,
     {surge,fan,{"Whirlpool","Whirlpool","Step out of the first mark. Watch the ripples for the circle that follows."},orbit,guard}},
    {3,"Avar","THE SUN EATER",
     "When he swallowed the last dawn, the eclipse stayed behind. Ione still finds splinters of daylight in the ash.",
     0xffca63,.805f,1.775f,1.281f,
     {dash,quake,{"Nova","Nova","The pinions open wide. Look for a lane between the spokes of light."},
      {"Judgment","Judgment","Six marks surround the first. Leave the center and watch the outer ring."},orbit,sweep,surge,guard}},
    {0,"Ash Hound","BRONT'S PACK",
     "The Keeper broke the first collar himself. Ever since, the pack has brought the links back to his door.",
     0xff9556,1.23f,1.41f,.84f,
     {{"Bite","Pounce","When the haunches sink and the muzzle drops, move across the marked lane."},
      {"Move","Pursuit","Listen for two pairs of footfalls. A second hound is rarely far away."}}},
    {1,"Seer","FUNERARY ORACLE",
     "A sculptor made each mourner a face that could never weep. He left two narrow slits for the light to escape.",
     0xd49dff,1.04f,1.673f,1.435f,{fan}},
    {2,"Titan","KEEPER OF THE KILN",
     "The first titans stood inside the furnace doors. When the fires died, they carried the heat out into the courts.",
     0xffbd63,1.04f,1.67f,1.29f,
     {{"Hammer","Anvil","A long windup marks a single patch of ground. Circle behind the Titan as it commits."},
      {"Move","Pursuit","The burden of all that bronze slows each turn."}}},
    {4,"Harpy","CRIMSON CHOIR",
     "They learned their songs from the rigging of a wreck. In the Halls the wind still answers every note.",
     0xff7792,.964f,1.87f,1.36f,
     {{"Dive","Swoop","When the wings fold, clear the lane. The Harpy lands well beyond its mark."},fan}},
    {6,"Reaper","THE LAST MOURNER",
     "Only one guest remained when the funeral ended. By morning the masks were gone and a red thread led into the dark.",
     0xfd7264,.958f,1.788f,1.42f,
     {sweep,{"Dive","Passage","A red lane marks the crossing. Wait for the Reaper to pass before giving chase."}}},
    {5,"Soul Ward","THE WATCHFUL SEAL",
     "A sliver of the first eclipse hangs inside the stone. Its gaze can cross a court in the space of a heartbeat.",
     0xcf85ff,1.107f,1.51f,1.18f,
     {{"Hex","Hex","The eye marks the floor underfoot. Move out of the circle before it closes."}}},
    {9,"Nema","LANTERN QUAY",
     "Nema still keeps a place in her boat for anyone who remembers the color of the river before the eclipse.",
     0x66e8eb,1.13f,1.54f,1.24f,
     {{"Gift","River blessing","Look for Lantern Quay after the Chainkeeper. Nema offers a choice of three keepsakes."}}},
    {10,"Ione","THE STAR FORGE",
     "Avar took the sky. Ione took a hammer to the pieces he left behind and made a forge among the stars.",
     0xffad6a,1.13f,1.55f,1.26f,
     {{"Gift","Star blessing","Find the Star Forge beyond the Undertow. Ione can set a star into your armor."}}}
};
inline constexpr int count=int(std::size(pages));
inline constexpr int jump(int value,int total){return (value+total)%total;}
}
