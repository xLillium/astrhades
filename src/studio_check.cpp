#include "studio_render.hpp"

namespace vow::studio {
namespace {
// Fingerprint rendered joints and all CPU transient effects at a fixed tick.
// GPU spark buffers have their own clock and are checked separately.
std::vector<float> sample(const Presentation& g,const Desk& d){
    std::vector<float> values;
    auto point=[&](P v){values.push_back(v.x);values.push_back(v.y);values.push_back(v.z);};
    for(auto& role:g.actors.company.roles)for(auto& skin:role.pool)if(skin.visible)
        for(auto id:skin.joints){
            auto& t=*stage().transforms.GetComponent(id);
            auto v=t.translation_local;point({v.x,v.y,v.z});
            auto q=t.rotation_local;point({q.x,q.y,q.z});values.push_back(q.w);
        }
    for(auto& t:d.jointScreen)point(lift(t));
    for(auto v:g.actors.boots)point(v);
    point(g.actors.bladeTip);point(g.actors.otherTip);point(g.actors.bladeBase);
    for(auto& m:g.effects.motes){point(m.pos);point(m.velocity);values.push_back(m.age);}
    for(auto& p:g.effects.pulses)values.push_back(p.age);
    for(const auto& pool:g.effects.particles.recorded()){
        values.push_back(float(pool.size()));
        for(const auto& p:pool){
            point({p.position.x,p.position.y,p.position.z});
            point({p.velocity.x,p.velocity.y,p.velocity.z});
            values.push_back(p.life);
            values.push_back(p.maxLife);
            values.push_back(p.sizeBeginEnd.x);
        }
    }
    for(auto* stroke:{&g.actors.trail,&g.actors.secondTrail}){
        for(int i=0;i<stroke->count;++i){point(stroke->path[i].tip);point(stroke->path[i].center);}
    }
    return values;
}
bool equivalent(const std::vector<float>& left,const std::vector<float>& right){
    if(left.size()!=right.size())return false;
    for(size_t i=0;i<left.size();++i)if(std::abs(left[i]-right[i])>.00003f||!std::isfinite(left[i]))return false;
    return !left.empty();
}
void capture(Presentation& g,const std::string& name){
    g.snap="studio-"+name;
}
}
void Desk::runChecks(Presentation& g){
    int f=g.frame;
    if(exportTest&&f==4){
        exportDialog(g);
        beginLoop(g);
    }
    if(showcase){
        const int i=(f-1)/14;
        if(f%14==1&&i<=bestiary::count){
            choose(g,i,Shelf::Motion);
            tr.seek(tape.last/3);
        }
        if(f%14==11&&i<=bestiary::count)capture(g,id());
    }
    if(sweepTest){
        const int j=(f-1)/samples,k=(f-1)%samples;
        const auto& m=index[j];
        if(!k){
            arm=m.arm;choose(g,m.actor,m.tab,m.id);
            rig=true;
        }
        tr.seek(samples==4&&k==1?tape.last/2:samples==4&&k==2?tape.last*3/4:k*tape.last/(samples-1));
        if(k==1&&wi::arguments::HasArgument("--contact-sheet"))
            capture(g,"sheet-"+std::to_string(j)+"-"+id()+"-"+scene().id);
        return;
    }
    if(!playbackTest)return;
    g.device.pointerMoved=false;
    const auto key=[&](int code){g.device.press[code]=true;};
    auto cursor=[&](V at){
        g.device.mouse={at.x/layout.w,at.z/layout.h};
        g.device.pointerMoved=true;
    };
    auto click=[&](Tool t,int n=0){
        auto it=std::find_if(buttons.begin(),buttons.end(),[&](const Button& btn){return btn.action==t&&btn.index==n;});
        if(it==buttons.end()){g.check(false,"missing Studio control");return;}
        cursor({it->rect.cx(),it->rect.cy()});key(VK_LBUTTON);
    };
    auto play=[&](const char* command){
        g.check(open(g,command),"Studio direct take command");
    };
    if(f==1){
        int count=0;
        for(auto& m:index)if(m.tab==Shelf::Source||(m.actor&&m.tab==Shelf::Motion))++count;
        g.check(count==82,"all hero and cast source takes indexed");
        g.check(!open(g,"--actor=../../missing --take=cast"),"reject unknown actor");
        g.check(!open(g,"--actor=hero --take=wrong"),"reject unknown take");
    }
    if(f==9)key(VK_F2);
    if(f==19)key(VK_SPACE);
    if(f==23)click(Tool::Card,2);
    if(f==27)click(Tool::Category,1);
    if(f==30){
        click(Tool::Action,list[2]);
    }
    if(f==33)click(Tool::Arena);
    if(f==36){
        cursor({scrubX(95),layout.timeline.y+36});
        key(VK_LBUTTON);
    }
    if(f==44)key(VK_RIGHT);
    if(f==45)key(VK_LEFT);
    if(f==47){key(VK_SHIFT);key(VK_RIGHT);}
    if(f==48)key('I');
    if(f==49)key(VK_END);
    if(f==51)key(VK_LEFT);
    if(f==52)key('P');
    if(f==54)click(Tool::Clear);
    if(f==57)click(Tool::Stage);
    if(f==59){key(VK_CONTROL);key('F');}
    if(f==62)for(auto c:std::wstring(L"talons back left"))character(c);
    if(f==68)key(VK_RETURN);
    if(f==71)key(VK_SPACE);
    if(f==72)click(Tool::Speed,1);
    if(f==74)click(Tool::Rig);
    if(f==75)click(Tool::Camera,2);
    if(f==78){cursor({layout.viewport.cx(),layout.viewport.cy()});g.device.wheel=1;}
    if(f==80)click(Tool::Category,1);
    if(f==83)click(Tool::Action,list[0]);
    if(f==86)tr.seek(122);
    if(f==93)tr.seek(206);
    if(f==95)tr.seek(122);
    if(f==99)tr.seek(1);
    if(f==100)tr.seek(122);
    if(f==102)click(Tool::VFX);
    if(f==103)click(Tool::Solo);
    if(f==105)click(Tool::Solo);
    if(f==107)click(Tool::VFX);
    if(f==108)click(Tool::Rig);
    if(f==109)click(Tool::Sound);
    if(f==112)click(Tool::Rewind);
    if(f==113)click(Tool::Speed,3);
    if(f==114)click(Tool::Play);
    if(f==187)key(VK_SPACE);
    if(f==191)click(Tool::Help);
    if(f==197)key(VK_ESCAPE);
    if(f==199)play("--actor=bront --take=clip-quake --frame=74 --rig=1");
    if(f==203){
        g.check(!jointScreen.empty(),"Studio cast skeleton present");
        if(!jointScreen.empty()){
            auto armJoint=std::find(boneNames.begin(),boneNames.end(),"Arm0");
            g.check(armJoint!=boneNames.end(),"Bront arm joint");
            if(armJoint!=boneNames.end())cursor(jointScreen[size_t(armJoint-boneNames.begin())]);
            key(VK_CONTROL);key(VK_LBUTTON);
        }
    }
    if(f==205)for(auto c:std::wstring(L"Check the collar as the arm rises."))character(c);
    if(f==211)key(VK_RETURN);
    if(f==214)click(Tool::Actor,6);
    if(f==216)key('B');
    if(f==221)key(VK_RETURN);
    if(f==223)key('H');
    if(f==225)key(VK_ESCAPE);
    XINPUT_STATE state{};
    const bool gamepad=f>=227&&f<=244;
    if(gamepad){
        if(f==227)state.Gamepad.wButtons=XINPUT_GAMEPAD_RIGHT_SHOULDER;
        if(f==229)state.Gamepad.wButtons=XINPUT_GAMEPAD_Y;
        if(f==231)state.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;
        if(f==233)state.Gamepad.wButtons=XINPUT_GAMEPAD_A;
        if(f==235)state.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_RIGHT;
        if(f==237){state.Gamepad.sThumbRX=28000;state.Gamepad.bRightTrigger=222;}
        if(f==239)state.Gamepad.wButtons=XINPUT_GAMEPAD_RIGHT_THUMB;
        if(f==241)state.Gamepad.wButtons=XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_Y;
        if(f==243)state.Gamepad.wButtons=XINPUT_GAMEPAD_BACK;
    }
    if(f==245){g.device.usePad=g.device.connected=g.device.pad=false;}
    if(f==246)play("--actor=hero --weapon=meridian --take=gift-47 --frame=159");
    if(f==253)play("--actor=avar --take=rage-nova --frame=114 --set=arena");
    if(f==260)play("--actor=thessa --take=seal --frame=171 --set=arena");
    if(f==267)play("--actor=hero --take=raw-stride_bl --frame=29 --rig=1");
    if(f==274)play("--actor=hero --take=run-sw --weapon=talons --frame=131 --rig=1");
    if(f==282)play("--actor=nema --take=offering --frame=135");
    if(f==289)play("--actor=ione --take=offering --frame=144");
    if(f==296)play("--actor=ward --take=reinforce --frame=179 --set=arena");
    if(f==305)play("--actor=titan --take=hammer --frame=118 --rig=1 --solo=1 --fx=0 --follow=1 --camera=0.36,0.22,0.99,0,0");
    if(f==309)tr.seek(226);
    if(f==311)tr.seek(118);
    if(f==316)play("--actor=hero --take=combo --weapon=talons --frame=123 --camera=0.71,0.16,1.31,0,0 --fx=1 --solo=1 --follow=1");
    if(f==323)play("--actor=bront --take=clip-idle --frame=135");
    if(f==328)click(Tool::Reverse);
    if(f==334)click(Tool::Play);
    if(f==335)key(VK_ESCAPE);
    if(f==340)key(VK_ESCAPE);
    if(f==341)play("--actor=bront --take=clip-quake --frame=74 --rig=0 --fx=0");
    if(f==342)key('B');
    if(f==343)click(Tool::Against,0);
    if(f==345){click(Tool::Divider);g.device.down[VK_LBUTTON]=true;}
    if(f==346)cursor({layout.left+.447f*layout.viewport.w,layout.viewport.cy()+25});
    if(f==347){g.device.down[VK_LBUTTON]=false;cursor({layout.left+.447f*layout.viewport.w,layout.viewport.cy()+40});}
    if(f==350)key('C');
    if(f==351)key(VK_F2);
    if(f==360)play("--actor=hero --take=combo --frame=129 --in=21 --out=177 --weapon=talons --follow=1 --solo=1 --camera=0.46,0.27,0.94,0,0");
    if(f==363)click(Tool::Export);
    if(f==365)click(Tool::Confirm);
    if(f==367)key(VK_ESCAPE);
    if(f==370)key('E');
    if(f==374)key(VK_RETURN);
    if(f==437)key('B');
    if(f==441)key(VK_RETURN);
    if(f==447)dropped=std::filesystem::u8path(std::string(reviewFolder())+reference.name+".png");
    if(f==451&&!pins.empty())dropped=std::filesystem::u8path(std::string(reviewFolder())+pins.front().name+".gif");
    if(f==457)play("--actor=bront --take=clip-idle --frame=37 --camera=0.28,0.154,1.58,0,0.78");
    if(f==462)click(Tool::View);
    if(f==466)click(Tool::Pass,int(Pass::Clay));
    if(f==474)key(VK_F3);
    if(f==476)key(VK_DOWN);
    if(f==478)key(VK_RETURN);
    if(f==486)play("--actor=bront --take=clip-idle --frame=37 --camera=0.28,0.154,1.58,0,0.78 --view=wire");
    if(f==494)click(Tool::View);
    if(f==496)click(Tool::Pass,int(Pass::Shaded));
    if(f==505)play("--actor=hero --take=combo --frame=123 --camera=0.71,0.16,1.31,0,0 --weapon=talons --follow=1 --view=fx");
    if(f==514)key('V');
    if(f==518)play("--actor=hero --take=idle --frame=99 --weapon=talons --view=clay");
    if(f==526)key(VK_F2);
    if(f==532)play("--actor=hero --take=idle --frame=99 --weapon=talons");
    g.device.sample(g.window,1.f/60.f,true,gamepad?&state:nullptr);
}

void Desk::measure(Presentation& g){
    const int f=g.frame;
    auto& a=g.actors;
    const auto& sc=stage();
    g.check(tr.frame>=0&&tr.frame<=tape.last&&tr.first<tr.last,"Studio frame and loop");
    g.check(focused()>=0&&offset+shown()<=int(list.size()),"Studio selected take is present");
    g.check(std::isfinite(set->eye.len2())&&set->half>0,"Studio camera");
    if(grid){
        g.check(g.camera->IsOrtho(),"cast in orthographic view");
        for(auto& p:a.company.roles)g.check(!p.pool.empty()&&p.pool.front().visible,"live cast card visible");
    }else{
        g.check(!g.camera->IsOrtho(),"inspector uses perspective");
    }
    if(sweepTest){
        const auto& m=index[(f-1)/samples];
        g.check(m.actor==actor&&m.id==scene().id&&m.tab==shelf,"indexed take and category");
        if(scene().playsHero()||scene().single()){
            g.check(jointScreen.size()==(scene().playsHero()?66:a.company.roles[role()].rig.bones.size()),"all review joints");
            for(auto p:jointScreen)g.check(std::isfinite(p.len2()),"finite joint screen point");
        }
        if(!scene().single()&&scene().playsHero())g.check(a.bladeTip.len2()<225,"hero attachment near the stage");
        if(wi::arguments::HasArgument("--framing")){
            auto bottom=layout.viewport.bottom(),top=layout.viewport.y;
            float margin=2000;
            std::string closest;
            auto test=[&](V p,const std::string& tag){
                float extent=std::min({p.x-layout.left,layout.right-p.x,p.z-top,bottom-p.z});
                if(extent<margin){margin=extent;closest=tag;}
            };
            for(size_t i=0;i<jointScreen.size();++i)test(jointScreen[i],boneNames[i]);
            if(scene().playsHero()&&!scene().source()){
                test(set->project(a.bladeTip,layout),"attachment");
                test(set->project(a.otherTip,layout),"secondary");
            }
            if(margin<18)g.report+="Margin "+std::to_string(int(margin))+" "+m.id+" "+id()+" "
               +std::to_string(int(m.arm))+" f"+std::to_string(tr.frame)+" "+closest+"\n";
        }
        if((f-1)%samples==1){
            auto cmd=cue();
            g.check(cmd.find("--take="+m.id+" ")!=std::string::npos,"cue includes reviewed take");
        }
    }
    if(!playbackTest&&!showcase&&!sweepTest&&!exportTest&&f==std::max(3,g.frames-3))
        capture(g,grid?"overview":std::string(id())+"-"+scene().id);
    if(playbackTest){
        static std::vector<float> sample1,sample2;
        static std::string review;
        switch(f){
        case 6:capture(g,"start");break;
        case 18:capture(g,"overview");break;
        case 19:g.check(grid&&!animating,"pause live lineup");break;
        case 23:g.check(!grid&&actor==2,"open Thessa from cast overview");break;
        case 30:g.check(scene().id=="whirlpool","choose Whirlpool");break;
        case 36:g.check(arena&&!tr.running&&tr.frame==95,"scrub to the tell");break;
        case 41:capture(g,"whirlpool");break;
        case 44:g.check(tr.frame==96,"step forward");break;
        case 45:g.check(tr.frame==95,"step back");break;
        case 47:g.check(tr.frame==tape.adjacent(95,1)&&tr.frame>95,"jump to next beat");break;
        case 52:g.check(tr.first>95&&tr.last==tape.last-1&&tr.loop,"trimmed loop");break;
        case 54:g.check(tr.first==0&&tr.last==tape.last,"restore loop");break;
        case 66:g.check(popup==Popup::Search&&!matches.empty(),"find a take");capture(g,"find");break;
        case 68:g.check(!actor&&arm==Arm::Talons&&(scene().id=="run-sw"||scene().id=="walk-sw"),"search selects direction and loadout");break;
        case 78:g.check(!tr.running&&tr.speed==.25f&&rig&&lens.zoom>1&&lens.yaw>1.5f,"speed, zoom, side camera and rig");break;
        case 86:g.check(!actor&&scene().id=="combo"&&rig,"hero combo with skeleton");
            g.check(!g.effects.particles.recorded()[0].empty()&&g.effects.particles.frozen(),"fine sparks on a held contact");
            sample1=sample(g,*this);break;
        case 91:capture(g,"combo-frame");break;
        case 95:case 100:
            g.check(equivalent(sample1,sample(g,*this)),"exact reconstructed combo after backward and forward seeks");
            if(f==100)capture(g,"reconstructed");
            break;
        case 103:g.check(!fx&&solo&&!a.company.visible()&&g.effects.particles.hidden(),"isolate hero without particles");break;
        case 107:g.check(fx&&!solo&&a.company.visible(),"restore FX and targets");break;
        case 127:g.check(sound&&tr.running&&tr.speed==1,"one-speed playback with sound");break;
        case 140:capture(g,"slash");break;
        case 195:g.check(popup==Popup::Help,"Studio hotkeys");capture(g,"help");break;
        case 207:g.check(marked&&joint>=0&&popup==Popup::Note&&!comment.empty(),"joint annotation");
            review=cue();capture(g,"annotation");break;
        case 212:g.check(!saving&&popup==Popup::None,"screenshot callback complete");break;
        case 218:g.check(popup==Popup::History&&!pins.empty()&&pins[0].args==review,"load recent review cue");
            capture(g,"recent");break;
        case 221:g.check(!tr.running&&marked&&cue()==review&&actor==1,"restore exact reviewed frame from disk");break;
        case 223:g.check(clean,"clean view");break;
        case 225:g.check(!clean&&popup==Popup::None,"escape clean view");break;
        case 227:g.check(actor==2&&!marked&&g.device.usePad,"controller shoulder changes character");break;
        case 231:g.check(shelf==Shelf::Actions&&focused()==1,"controller switches tab and take");break;
        case 235:g.check(!tr.running&&tr.frame==3,"controller pause and step");break;
        case 237:g.check(lens.zoom>1&&lens.yaw<1.05f,"controller orbit and zoom");break;
        case 239:g.check(lens.zoom==1,"controller camera reset");break;
        case 241:g.check(grid,"controller opens cast");break;
        case 243:g.check(!grid,"controller returns to inspector");break;
        case 251:g.check(powers()&&scene().gift()==Gift::Gravity&&tape.at(tr.frame).arm==Arm::Meridian,"Meridian mastery");capture(g,"skills");break;
        case 258:capture(g,"nova");break;
        case 265:capture(g,"sanctuary");break;
        case 272:g.check(scene().source()&&!actor&&jointScreen.size()==66,"source Mixamo rig");capture(g,"source");break;
        case 279:capture(g,"locomotion");break;
        case 287:capture(g,"nema-offer");break;
        case 294:capture(g,"ione-offer");break;
        case 301:capture(g,"ward-call");break;
        case 305:sample2=sample(g,*this);break;
        case 311:g.check(equivalent(sample2,sample(g,*this)),"Titan IK is repeatable on rewind");break;
        case 314:capture(g,"rig");break;
        case 321:capture(g,"talons");break;
        case 332:g.check(tr.direction==-1&&tr.frame<135,"reverse playback");break;
        case 337:g.check(popup==Popup::Exit,"Studio exit confirmation");capture(g,"exit");break;
        case 340:g.check(popup==Popup::None,"resume after exit cancel");break;
        case 344:g.check(comparing&&still.IsValid()&&!rig&&!fx&&scene().id=="clip-quake","compare a saved frame with live");break;
        case 349:g.check(comparing&&drag==Drag::None&&std::abs(split-.447f)<.001f,"drag reference divider");capture(g,"compare");break;
        case 350:g.check(!comparing,"release saved reference");break;
        case 357:g.check(grid,"back in gallery");capture(g,"lineup");break;
        case 366:g.check(recording!=nullptr,"GIF started");break;
        case 368:g.check(!recording&&tr.frame==129,"cancel restores frame");break;
        case 372:g.check(popup==Popup::Export,"GIF dialog");capture(g,"export");break;
        case 389:g.check(recording&&progress()>0&&progress()<1,"in-progress GIF capture");capture(g,"export-progress");break;
        case 432:g.check(!recording&&tr.frame==129&&!tr.running,"GIF range completed");break;
        case 439:g.check(!pins.empty()&&pins.front().movie,"saved loop cue in history");break;
        case 445:g.check(tr.first==21&&tr.last==177&&tr.frame==129,"reopened recorded loop");capture(g,"review-loop");break;
        case 449:g.check(actor==1&&tr.frame==74&&rig&&joint>=0&&marked&&cue()==review&&
                         savedNote=="Check the collar as the arm rises.","PNG carries the original note and rig marker");break;
        case 454:g.check(!actor&&tr.first==21&&tr.last==177&&tr.frame==129&&solo&&
                         arm==Arm::Talons&&scene().id=="combo","GIF reopens from embedded loop data");break;
        case 461:sample1=sample(g,*this);capture(g,"painted");break;
        case 464:g.check(popup==Popup::View&&triangles>80000&&joints==51&&clips==9,"Bront mesh summary");capture(g,"surface");break;
        case 472:g.check(pass==Pass::Clay&&!fx&&equivalent(sample1,sample(g,*this)),"Clay preview preserves Bront pose");capture(g,"clay");break;
        case 484:g.check(pass==Pass::Unlit&&!fx&&equivalent(sample1,sample(g,*this)),"Unlit preview by keyboard");capture(g,"unlit");break;
        case 492:g.check(pass==Pass::Wire&&wi::renderer::GetWireframeMode()==wi::renderer::WIREFRAME_OVERLAY&&
                         equivalent(sample1,sample(g,*this)),"wire overlay");capture(g,"wire");break;
        case 502:g.check(pass==Pass::Shaded&&fx&&equivalent(sample1,sample(g,*this))&&projector->display.subsets.empty(),
                         "restore materials");capture(g,"painted-return");break;
        case 511:g.check(effectsOnly()&&!a.company.visible()&&!sc.objects.GetComponent(a.hero.object())->IsRenderable()&&
                         !g.effects.particles.hidden(),"effects isolation");capture(g,"fx");break;
        case 515:g.check(pass==Pass::Shaded&&!fx&&a.company.visible(),"restore all actors");break;
        case 524:g.check(!projector->display.subsets.empty()&&joints==66&&clips==21,"hero mesh and attachments");capture(g,"sculpt");break;
        case 529:g.check(grid&&projector->display.subsets.empty(),"cast wall uses ordinary materials");break;
        case 538:g.check(!grid&&pass==Pass::Shaded&&projector->display.subsets.empty()&&
                          sc.objects.GetComponent(a.hero.object())->IsRenderable(),"restore hero materials");capture(g,"restored");break;
        }
    }
    if(f>=g.frames){
        g.report+="Studio "+label()+"\n"+cue()+"\n";
        g.report+="Studio library "+std::to_string(index.size())+" entries, "+std::to_string(sourceCount)+" source clips\n";
        if(sweepTest)g.report+="Inspected "+std::to_string(f/samples)+" takes at "+std::to_string(samples)+" frames each\n";
        g.done=true;
    }
}
}
