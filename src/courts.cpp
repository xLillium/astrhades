#include "temple.hpp"
#include "fx.hpp"

namespace vow {
namespace {
const Paint stone{0x47374e,Stone},obsidian{0x221f35,Stone},gilt{0xf7c273,Ingot},brass{0x986135,Ingot};
const Paint gilded{0xffd26e,LightGold},glass[3]={{0xff6a17,Fire},{0x43fada,Cyan},{0xff4095,Rose}};
const Hue lights[3]={0xff621d,0x33efec,0xff448e};

void gutters(Shape& m){
    // A lip set into the floor. The inner surface shares the animated realm fluid.
    m.ring(Y*.029f,.79f,1.012f,.106f,32,obsidian);
    m.ring(Y*.136f,.863f,.912f,.026f,32,gilt);
    m.ring(Y*.122f,.762f,.819f,.028f,32,brass);
    m.cylinder(Y*.058f,.804f,.804f,.037f,32,{0x15101a,Magma});
    m.cylinder(Y*.096f,.788f,.788f,.011f,32,{0x15101a,Foam});
    for(int i=0;i<24;i++){
        P n=lift(dir(i*tau/24)),s=cross(Y,n);
        m.gem(n*.777f+Y*.133f,n*(i%3?.986f:1.108f)+Y*.149f,s*.081f,Y*.06f,i%3?brass:gilt);
    }
}
void orrery(Shape& m){
    m.cylinder({},1.544f,1.524f,.109f,14,obsidian);
    m.cylinder(Y*.108f,1.403f,1.348f,.156f,14,stone);
    m.ring(Y*.248f,1.11f,1.294f,.057f,14,brass);
    m.cylinder(Y*.264f,1.108f,.672f,.317f,12,obsidian);
    m.cylinder(Y*.561f,.72f,.715f,.057f,12,gilt);
    m.cylinder(Y*.621f,.638f,.575f,.412f,12,stone);
    m.cylinder(Y*1.034f,.812f,.938f,.24f,12,brass);
    m.cylinder(Y*1.264f,.796f,.751f,.069f,12,obsidian);
    for(int i=0;i<6;i++){
        P n=lift(dir(tau*i/6)),s=cross(Y,n);
        m.gem(n*.957f+Y*.182f,n*1.146f+Y*1.563f,s*.177f,n*.188f,brass,.654f);
        m.gem(n*1.138f+Y*.723f,n*1.142f+Y*1.484f,s*.078f,n*.128f,gilt);
    }
}
void obelisk(Shape& m){
    m.cylinder({},1.113f,1.018f,.226f,8,stone);
    m.cylinder(Y*.213f,1.018f,.943f,.094f,8,brass);
    m.box(Y*.432f,{1.447f,.273f,1.427f},obsidian,.041f);
    m.lathe({},{{.512f,.893f,.893f},{.866f,.783f,.783f},{2.817f,.6f,.6f},{3.463f,.016f,.016f}},4,obsidian,pi*.25f);
    m.cylinder(Y*2.694f,.667f,.658f,.12f,4,brass,pi*.25f);
    m.cylinder(Y*2.818f,.668f,.008f,.72f,4,gilt,pi*.25f);
    for(int i=0;i<4;i++){
        P d=lift(dir(i*tau/4)),n=cross(Y,d);
        m.gem(d*.562f+Y*.784f,d*.432f+Y*2.721f,n*.242f,d*.073f,brass);
        m.gem(d*.604f+Y*.89f,d*.471f+Y*2.547f,n*.121f,d*.075f,gilded);
        for(float sign:{-1.f,1.f})m.rod(d*.568f+n*.546f*sign+Y*.794f,
            d*.438f+n*.418f*sign+Y*2.729f,.042f,.039f,gilt,6);
    }
}

void tracing(Shape& m,int plan){
    const auto& f=layoutFloor(plan);
    float r=plan==0?5.69f:plan==1?3.927f:plan==3?4.7f:plan==5?3.606f:6.697f;
    // Flush brass inlay. The center stays clear of tall geometry and bright details.
    auto band=[&](P a,P b,float width,Paint p){
        P n=cross(Y,(b-a).unit())*(width*.5f);
        m.quad(a-n,a+n,b+n,b-n,p,Y);
    };
    float thickness=plan==6?.036f:.021f;
    if(plan!=2){
        for(int i=0;i<24;i++){
            P a=lift(dir(tau*i/24),0);
            P b=lift(dir(tau*(i+1)/24),0);
            P mid=(a+b).unit(),base=Y*.007f;
            float peak=i%3==0?.671f:.231f;
            P tip=base+mid*std::min(r+peak,std::min(f.x,f.z)-.456f);
            band(a*r+base,tip,thickness,brass);
            band(b*r+base,tip,thickness,brass);
            if(i%3==0)m.gem(tip-mid*.365f,tip+mid*.119f,cross(Y,mid)*.109f,Y*.005f,brass);
        }
    }
    for(float side:{-1.f,1.f})for(float sign:{-1.f,1.f}){
        V d=V{side*(f.x-f.cut*.69f),sign*(f.z-f.cut*.69f)}.unit(),s=d.right();
        V corner={side*(f.x-f.cut*.5f),sign*(f.z-f.cut*.5f)};
        V p=corner-d*(plan==6?1.932f:1.571f);
        P center=lift(p,.007f);
        float len=plan==2||plan==5?1.35f:.91f;
        for(int i=0;i<12;i++){
            V n=d.rot(i*pi/6);
            P nib=lift(n);
            m.gem(center+nib*.113f,center+nib*len*(i%2?.472f:1),lift(n.right())*.078f,Y*.005f,
                i%4==0?brass:obsidian);
        }
        m.ring(center,.66f*len,.676f*len,.004f,24,brass);
        if(plan==1||plan==4||plan==5)for(float k:{-1.f,1.f}){
            P a=lift(corner-d*.13f+s*k*1.126f,.008f);
            P b=lift(corner-d*1.36f+s*k*1.126f,.008f);
            band(a,b,.076f,brass);
        }
    }
    if(plan==1||plan==2||plan==5)for(float sign:{-1.f,1.f}){
        V extent=plan==2?V{f.x-.423f,0}:V{0,f.z-.389f};
        V s=extent.unit().right();
        for(float k:{1.19f,1.32f}){
            P a=lift(s*(k*sign),.006f),u=lift(extent);
            band(a-u,a+u,k<1.22f?.017f:.038f,brass);
        }
        for(int j=-4;j<=4;j++){
            P center=lift(s*(1.249f*sign)+extent*(j*.224f),.014f);
            m.gem(center-lift(s)*.125f,center+lift(s)*.125f,lift(extent.unit())*.22f,Y*.005f,brass);
        }
    }
}
}
void Temple::landmarks(){
    Shape m;
    gutters(m);Id pool=m.bake("Sunken spring");
    for(auto& id:basin)id=instance(pool,{},false);
    for(int i=0;i<3;i++){
        m.gem(-Y*.859f,Y*.934f,X*.316f,Z*.297f,glass[i],.45f);
        for(int j=0;j<4;j++){
            P n=lift(dir(j*pi/2));
            m.rod(-Y*.874f,n*.362f,.032f,.037f,gilt);
            m.rod(Y*.953f,n*.362f,.021f,.037f,gilt);
            m.gem(n*.438f-Y*.313f,n*.643f+Y*.338f,cross(Y,n)*.078f,n*.098f,glass[i]);
        }
        crystal[i]=m.build("Heart of the realm");
    }
    m.ring({},1.144f,1.211f,.083f,48,gilt);
    m.ring({},1.073f,1.092f,.064f,48,brass);
    for(int i=0;i<8;i++){
        P n=lift(dir(i*tau/8));
        m.gem(n*.982f,n*1.426f,cross(Y,n)*.115f,Y*.073f,gilt);
    }
    belfry=m.build("Orrery");
    orrery(m);plinth=m.build("Altar");
    obelisk(m);Id needle=m.bake("Ruin spindle");
    for(auto& id:cairns)id=instance(needle);
    for(int i=0;i<7;i++){
        tracing(m,i);tracery[i]=m.build("Pavement inlay");
    }
    for(auto& id:siteLight)id=lamp({},0xff9951,0,4.14f,.593f);
}

void Temple::detail(const Battle& world,float t){
    auto& sc=stage();const auto& r=world.room;
    int plan=r.haven()?-1:layout;
    bool shrine=plan==3;
    float dt=std::clamp(world.clock-obstacleClock,0.f,.089f);obstacleClock=world.clock;
    for(int i=0;i<7;i++)show(tracery[i],plan==i);
    for(int i=0;i<2;++i){
        show(cairns[i],plan==4);
        show(basin[i],r.pool(i));
        auto& light=*sc.lights.GetComponent(siteLight[i]);
        light.intensity=0;light.color=xyz(linear(lights[realm]));
    }
    show(plinth,shrine);show(belfry,shrine);
    for(int k=0;k<3;k++)show(crystal[k],shrine&&realm==k);
    using namespace fx;
    Ink tint=color(lights[realm],.71f,2.638f);
    for(int i=0;i<r.columnCount;i++){
        auto& c=r.columns[i];V d=world.hero.pos-c.pos;
        bool hide=std::abs(d.x)<c.radius+.57f&&d.z>-.12f&&d.z<3.07f*c.radius;
        float& height=coverHeight[i];
        height=mix(height,hide?.194f:1.f,approach(hide?24.f:11.f,dt));
        P p=lift(c.pos);
        if(plan==4){
            Frame f=(move(p)*yaw(i?-.19f:.19f)).scaled(c.radius);
            f.y*=height;place(cairns[i],f);
            flare(f({0,3.319f,0}),.481f,alpha(tint,height*.77f));
        }
        if(plan==1){
            P tip=p+Y*2.311f*c.radius*height;
            float q=.78f+.173f*std::sin(t*3+i);
            flare(tip,.536f,alpha(tint,q*height));
            if(height>.51f)fire(tip,.321f*height,t,i,realm);
        }
        if(r.pool(i)){
            place(basin[i],move(p).scaled(c.radius));
            place(siteLight[i],move(p+Y*.77f));
            sc.lights.GetComponent(siteLight[i])->intensity=2.8f+.92f*std::sin(t*3.23f+i);
            P o=p+Y*.214f;
            for(int j=0;j<3;j++){
                float q=frac(t*.52f+j*.3333f);
                circle(o,(.2f+.581f*q)*c.radius,.036f,alpha(tint,.64f*(1-q)),24);
            }
            for(int j=0;j<12;j++){
                float q=frac(t*1.12f+j*.15f);
                P a=o+lift(dir(t*.86f+float(j)))*c.radius*(.221f+.507f*sq(std::sin(j*26.719f)))+Y*(1.15f*q);
                spark(a,Y*.087f,X*.028f,alpha(tint,1-q),alpha(tint,0));
            }
        }
        if(shrine){
            Frame base=move(p);
            base.y*=height;place(plinth,base);
            P heart=p+Y*(2.489f+.092f*std::sin(t*2.47f))*height;
            Frame ring=move(heart)*roll(t*1.14f)*pitch(1.159f+.28f*std::sin(t*1.275f))*yaw(-t*1.57f);
            place(belfry,ring.scaled(height));
            place(crystal[realm],(move(heart)*yaw(t*1.39f)*roll(.163f*std::sin(t*1.17f))).scaled(height));
            place(siteLight[0],move(heart));
            sc.lights.GetComponent(siteLight[0])->intensity=(4.72f+1.7f*std::sin(t*2.32f))*height;
            flare(heart,1.623f*height,alpha(tint,.342f));
            for(int k=0;k<3;k++)star(ring(lift(dir(tau*k/3)*1.107f*height)),.197f*height,tint);
        }
    }
}
}
