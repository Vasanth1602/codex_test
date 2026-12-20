#include "Geometry.h"
#include <algorithm>
#include <string_view>

namespace cove {
namespace {
using namespace geometry;
constexpr Ink emerald=0x33857a,rose=0xcf4f32,copper=0xbc7037,indigo=0x233c56,
    mint=0x8ee9da,sand=0xbf9768,leaf=0x4e904b,ivory=0xffdb8f;
struct District : Geometry {
    using Geometry::Geometry;
    void target(Action a,V p,float r=.36f){w.targets.push_back({a,p,r});}
    void ring(V p,float radius,float width,Ink c,Finish m=Alloy,int n=24){
        auto pt=[&](int i){float t=i*2*pi/n;return p+V{std::sin(t),std::cos(t),0}*radius;};
        for(int i=0;i<n;i++)tube(pt(i),pt(i+1),width,c,m,6);
    }
    void disc(V p,float r,Ink c,Finish m=Alloy,float depth=.08f){
        tube(p-V{0,0,depth/2},p+V{0,0,depth/2},r,c,m,28);
    }
    void wheel(V p,float r,Ink c,int n=8){
        ring(p,r,.043f,c);disc(p,r*.21f,brass,Alloy,.16f);
        for(int i=0;i<n;i++){
            float t=i*2*pi/n;
            V d{std::cos(t),std::sin(t),0};
            tube(p,p+d*r*1.17f,.023f,c,Alloy,8);
            tube(p+d*r,p+d*(r*1.18f),.044f,brass,Alloy,8);
        }
    }
    void gear(V p,float r){
        wheel(p,r,brass,6);
        for(int j=0;j<18;j++){
            float a=j*pi/9;
            V u{std::cos(a),std::sin(a),0};
            block(p+u*(r+.052f),u*.059f,V{-u.y,u.x,0}*(.079f*r),{0,0,.045f},brass,Alloy);
        }
    }
    void rail(V a,V b,int n,float h=1.f){
        for(int i=0;i<=n;i++)cyl(a+(b-a)*(float(i)/n),h,.052f,iron,Alloy,7);
        for(float k:{.37f,.7f,1.f})tube(a+up*(h*k),b+up*(h*k),.033f,k==1?brass:iron,Alloy,7);
    }
    // Cast lettering is geometry so navigation and clues survive in both renderers.
    void sign(V p,std::string_view str,float size,int face=-1){
        // Stroke coordinates on a 4 by 6 grid, with spaces for pen lifts.
        static constexpr std::string_view glyphs[]={
            "062046 1434","06003041423303 3344453606","4130100105163645",
            "06002041452606","40000646 0333","400006 0333","41301001051535454323",
            "0006 4046 0343","0040 2026 0646","004046 4045361605","0006 400346",
            "000646","0600234046","06004640","103041453616050110","06003041423303",
            "103041453616050110 2446","06003041423303 2346","413010010213334445361605",
            "0040 2026","000516364540","002640","0006234640","0046 0640","002340 2326","00400646",
            "103041453616050110 0541","012026 0646","01103041420646","003041423313 3344453606",
            "3630030444","4000033344453606","403010010516364544331303","004026",
            "103041423313020110 1304051636454433","434130100102133343453616",
            "400346","004306","0343"};
        static constexpr std::string_view letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789<>-";
        static_assert(sizeof(glyphs)/sizeof(*glyphs)==letters.size());
        const float width=(6*str.size()+2)*size;
        box(p,{width+size,10*size,.09f},brass,Alloy);
        p.z+=face*.049f;
        box(p,{width,9.3f*size,.03f},0x152834,Plank);
        p.z+=face*.019f;
        for(size_t n=0;n<str.size();n++){
            auto index=letters.find(str[n]);if(index==letters.npos)continue;
            auto strokes=glyphs[index];
            V prev{};bool down=false;
            for(size_t j=0;j<strokes.size();){
                if(strokes[j]==' '){down=false;++j;continue;}
                float x=float(n)*6.f-3.f*str.size()+1.f+(strokes[j]-'0');
                V next=p+V{x*face*size,(3.f-(strokes[j+1]-'0'))*size,0};
                if(down){
                    V u=unit(next-prev)*(.36f*size),v{-u.y,u.x,0};
                    poly(prev-u-v,next+u-v,next+u+v,prev-u+v,ivory,Lit);
                }
                prev=next;down=true;j+=2;
            }
        }
    }
    void doorFrame(float x,float z){
        for(int s:{-1,1})box({x+s*1.31f,1.53f,z},{.18f,3.12f,.41f},walnut);
        box({x,3.11f,z},{3.01f,.21f,.44f},oak);
    }
    void cottage(float x,float z,float width,Ink color){
        float h=randf(4.45f,6.3f);
        solid({x,h/2,z+2},{width,h,4},color);
        for(float dy=0;dy<h;dy+=.23f)box({x,dy,z-.02f},{width,.026f,.047f},shade(color,.58f));
        for(int s:{-1,1}){
            V ridge{x,h+1.5f,z+2};
            block(ridge+V{0,-.72f,1.29f*s},{width*.55f,0,0},{0,.09f,0},{0,-.81f,1.33f*s},indigo,Stone);
            box({x+s*(width/2-.08f),h/2,z-.12f},{.14f,h,.19f},walnut);
            V end{x+s*width/2,h,z};
            poly(end,end+V{0,1.5f,2},end+V{0,0,4},end,color,Plank,true);
            for(float y:{1.69f,h-1.15f}){
                V p{x+s*width*.31f,y,z-.115f};
                box(p,{1.21f,1.57f,.15f},walnut);
                for(int k:{-1,1})for(int j=-1;j<=1;j++)
                    box(p+V{k*.252f,j*.438f,-.087f},{.436f,.392f,.033f},shade(warm,randf(.5f,.88f)),Lit);
                box(p+V{0,-.83f,0},{1.42f,.09f,.51f},oak);
            }
        }
        box({x,1.21f,z-.11f},{1.46f,2.42f,.22f},walnut);
        for(float y:{.74f,1.74f})box({x,y,z-.24f},{1.07f,.72f,.053f},shade(oak,.85f));
        box({x+.91f,h+1,z+2},{.58f,3,.67f},slate,Stone);
        lamp({x,2.88f,z-.54f},5.4f);
    }
    void town(){
        set(Village);
        // A continuous causeway beyond the old end of the pier.
        for(int i=0;i<26;i++)box({0,-.087f,25.03f+i*.248f},{7.21f,.172f,.238f},shade(oak,randf(.69f,1.14f)));
        rail({-3.57f,0,24.64f},{-3.57f,0,31.2f},5);
        box({.5f,-1.12f,38},{29,2.2f,14.02f},slate,Stone);
        for(int i=0;i<22;i++)for(int j=0;j<27;j++)
            box({-13.55f+j*1.1f+(i%2)*.25f,-.055f,31.31f+i*.638f},{1.089f,.11f,.628f},shade(0x72685e,randf(.75f,1.22f)),Stone);
        rail({-13.89f,0,31.09f},{-3.64f,0,31.09f},6);
        rail({-13.95f,0,31.1f},{-13.95f,0,34.74f},2);
        rail({-13.95f,0,37.26f},{-13.95f,0,44.85f},4);
        for(float x:{-10.4f,0.f,10.4f}){
            cyl({x,0,32.18f},2.52f,.091f,iron);
            cyl({x,0,32.18f},.42f,.17f,brass);
            lamp({x,2.76f,32.18f},6);
            w.obstacles.push_back({{x,1,32.18f},{.13f,1,.13f}});
        }
        // The lamps mark the central crossroads. Facing south, east is on the left.
        sign({0,2.13f,32.03f},"< CLOCK    MARLIN >",.033f);
        sign({0,1.67f,32.03f},"VILLAGE",.032f);
        sign({0,1.64f,32.34f},"LIGHTHOUSE",.034f,1);
        target(MapBoard,{0,1.84f,32.05f},.76f);
        cottage(-11.77f,39.7f,4.2f,0x86382a);
        cottage(-.86f,40.5f,4.55f,teal);
        cottage(12.1f,39.63f,5.12f,0x946140);
        sign({-.86f,3.42f,40.43f},"KEEPERS HALL",.04f);
        for(float x:{-6.55f,5.12f}){
            V prev{x-3,4.62f,38};
            for(int i=0;i<13;i++){
                V p{x-3+.51f*i,4.62f-.66f*std::sin(i*pi/12),38};
                cyl(p,.118f,.068f,ivory,Lit,7,.047f);
                if(i)tube(prev,p,.011f,iron,Alloy,4);
                prev=p;
            }
            for(int s:{-1,1}){
                V p{x+s*3.06f,0,38};
                cyl(p,4.81f,.052f,iron);
                w.obstacles.push_back({p+up*2,{.06f,2,.06f}});
            }
        }
        solid({-.86f,.56f,39.68f},{2.8f,1.13f,.85f},slate,Stone);
        box({-.86f,1.48f,39.69f},{2.61f,.74f,.22f},brass,Alloy);
        sign({-.86f,1.5f,39.54f},"LOST AT SEA",.03f);
        target(Memorial,{-.86f,1.54f,39.53f},.78f);
        set(Dawn);
        sign({-.86f,1.51f,39.39f},"KIT AND BEN",.032f);
        for(int s:{-1,1})lamp({-.86f+s*1.16f,1.42f,39.43f},4,5);
        set(Village);
        // The speaking horn gives a lead even before the rescue.
        solid({-5.9f,.59f,32.36f},{.72f,1.18f,.81f},teal);
        cyl({-5.9f,1.16f,32.36f},.7f,.089f,brass);
        tube({-5.9f,1.74f,32.36f},{-5.9f,1.9f,31.51f},.092f,brass,Alloy,16,.37f);
        target(HarbourCall,{-5.9f,1.64f,32.34f});
        barrel({-12.8f,0,38.81f});barrel({8.9f,0,41});
        solid({-13.12f,.59f,34.23f},{.87f,1.17f,.65f},teal);
        sign({-13.1f,.71f,34.62f},"WINCH",.017f,1);
        V pivot{-13.1f,1.41f,34.68f};
        set(Winch,pivot);wheel(pivot,.41f,brass);target(LowerBridge,pivot,.5f);
        set(Gangway,{-13.93f,.014f,36});
        for(int i=0;i<14;i++)box({-14.06f-i*.24f,.013f,36},{.229f,.1f,2.31f},oak);
        for(int s:{-1,1})rail({-13.92f,0,36+1.15f*s},{-17.34f,0,36+1.15f*s},3,.82f);
        set(LineCoil);
        for(int j=0;j<6;j++)hoop({-12,.044f+j*.045f,37.89f},.348f,.03f,rope,Fabric,16);
        target(GetLine,{-12,.18f,37.89f},.48f);
    }
    void beach(){
        set(Shore);
        box({8.8f,-1,27.71f},{10.82f,1.98f,7.38f},sand,Stone);
        for(int i=0;i<42;i++){
            float r=randf(.16f,.6f);
            V p{randf(4.4f,14.3f),-.28f,randf(23.3f,24.47f)};
            cyl(p,r*1.8f,r,slate,Stone,7,r*.56f);
        }
        V pool{5.6f,.025f,27.2f};
        cyl(pool,.034f,1.31f,0x1a747f,Alloy,30);
        for(int j=0;j<19;j++)cyl(pool+radial(2*pi*j/19,1.34f),randf(.12f,.34f),.25f,slate,Stone,6,.15f);
        for(int i=0;i<3;i++){
            hoop(pool+up*.041f,.41f+.14f*i,.013f,mint,Lit,20);
        }
        target(TidePool,pool,.9f);
        V star{8.6f,1.12f,25.7f};
        solid(star-up*.52f,{1.32f,1.52f,.78f},slate,Stone);
        star.z+=.42f;
        for(int i=0;i<5;i++){
            float t=i*2*pi/5;
            V a{std::cos(t),-std::sin(t),0},b{std::sin(t),std::cos(t),0};
            poly(star-a*.155f,star+b*.55f,star+a*.155f,star,brass,Alloy);
        }
        target(CliffStar,star,.58f);
        solid({11.62f,1.09f,25.72f},{.42f,2.18f,.44f},walnut);
        disc({11.62f,2.12f,25.96f},.53f,white,Lit);
        disc({11.81f,2.28f,26.03f},.452f,indigo,Alloy);
        target(MoonStone,{11.62f,2.14f,26},.53f);
        solid({12.35f,.56f,29.38f},{1.73f,1.12f,1.16f},walnut);
        box({12.35f,1.29f,29.31f},{.74f,.31f,.49f},teal,Alloy);
        box({12.35f,1.46f,29.31f},{.66f,.03f,.4f},cream,Fabric);
        target(Tin,{12.35f,1.42f,29.39f},.48f);
        lamp({12.92f,1.34f,29.25f});
        set(CacheLid,{12.35f,1.49f,29.05f});
        box({12.35f,1.5f,29.32f},{.78f,.09f,.54f},brass,Alloy);
    }
    void shipyard(){
        set(Vessel);
        // A raised forecastle, cutwater, oak deck and rigging surround the cabin.
        box({-21,-.81f,35.15f},{8.27f,1.48f,19.92f},brick,Alloy);
        for(int i=0;i<26;i++)box({-24.99f+.319f*i,-.054f,35.14f},{.31f,.108f,20},shade(oak,randf(.72f,1.24f)));
        for(int s:{-1,1}){
            float x=-21+4.1f*s;
            V bow{-21,0,48};
            V p{x,0,45};
            poly(p,{-21,0,45},bow,p,oak,Plank,true);
            poly(p,p-up*1.8f,bow-up*1.8f,bow,brick,Alloy);
            rail(p,bow,4);
            rail({x,0,37.22f},p,6);
            rail({x,0,25.25f},{x,0,34.83f},6);
            for(float z:{34.6f,44.3f})tube({x,.2f,z},{-21,9.83f,40.5f},.03f,rope,Fabric,5);
            for(int i=0;i<5;i++)tube({x,.96f,39.f+i*.7f},{-21,9.82f,40.5f},.024f,rope,Fabric,6);
        }
        rail({-25.1f,0,34.7f},{-25.1f,0,37.31f},2);
        cyl({-21,0,40.5f},11,.211f,oak,Plank,14,.113f);
        w.obstacles.push_back({{-21,1,40.5f},{.3f,1,.3f}});
        tube({-24.89f,8.4f,40.5f},{-17.11f,8.4f,40.5f},.106f,oak,Plank);
        cyl({-21,11,40.5f},.3f,.16f,rose,Lit);
        for(int j=0;j<12;j++)cyl({-21,.23f+j*.067f,40.5f},.064f,.246f,rope,Fabric);
        lamp({-21,2.16f,40.14f},5.2f,4);
        // Mooring lanterns and the starboard rail draw the eye to the cabin.
        lamp({-17.12f,1.35f,34.55f},4.8f,4);
        lamp({-17.12f,1.35f,37.42f},4.8f,4);
        for(int i=0;i<3;i++){
            V p{-17.22f,2.11f,27.49f+i*2.42f};
            tube(p,p+V{.12f,0,0},.577f,brass,Alloy,24);
            tube(p,p+V{.141f,0,0},.442f,warm,Lit,24);
            box(p+V{.17f,0,0},{.065f,.887f,.064f},iron,Alloy);
            box(p+V{.17f,0,0},{.065f,.065f,.887f},iron,Alloy);
        }
        for(int i=0;i<14;i++)box({-17.3f,.12f+i*.234f,30},{.091f,.026f,8.16f},tar);
        for(float z:{27.f,32.f})tube({-17.23f,.36f,z},{-17.23f,3.44f,z},.071f,brass);
        // No static collision projects through the doorway.
        for(int s:{-1,1}){
            float x=-21+s*3.65f;
            for(int i=0;i<15;i++){
                float y=.118f+.234f*i;
                box({x,y,30},{.19f,.228f,8.19f},shade(walnut,randf(.8f,1.32f)));
                box({-21+s*2.39f,y,34},{2.47f,.229f,.18f},teal);
            }
            for(int i=0;i<3;i++){
                V p{x-s*.14f,2.14f,27.3f+i*2.46f};
                tube(p,p-V{s*.085f,0,0},.469f,brass);
                tube(p,p-V{s*.108f,0,0},.385f,0x476477,Alloy);
            }
            V window{-21+s*2.38f,1.99f,34.12f};
            disc(window,.59f,brass);disc(window+V{0,0,.048f},.481f,warm,Lit);
            box(window+V{0,0,.121f},{.062f,.96f,.04f},walnut);
            box(window+V{0,0,.121f},{.96f,.062f,.04f},walnut);
        }
        box({-21,1.75f,26},{7.47f,3.5f,.21f},oak);
        box({-21,3.52f,30},{8.14f,.21f,8.76f},walnut);
        box({-21,3.19f,34},{2.39f,.64f,.2f},teal);
        sign({-21,3.19f,34.18f},"MARLIN",.045f,1);
        for(float z:{27.28f,29.61f,32.23f})box({-21,3.32f,z},{7.42f,.24f,.25f},walnut);
        for(int j=0;j<5;j++){
            V p{-23.62f+1.31f*j,2.42f,26.17f};
            disc(p,.48f,brass);disc(p+V{0,0,.051f},.42f,indigo);
            ring(p+V{0,0,.096f},.377f,.018f,mint,Lit);
        }
        solid({-23.56f,.33f,30.17f},{1.37f,.66f,.91f},walnut);
        for(int s:{-1,1})box({-23.56f+s*.43f,.35f,30.66f},{.086f,.69f,.058f},brass,Alloy);
        target(OpenLocker,{-23.56f,.73f,30.29f},.6f);
        solid({-18.63f,.53f,29.87f},{1.6f,1.06f,2.66f},teal);
        box({-18.63f,1.12f,29.87f},{1.86f,.13f,2.88f},oak);
        for(int j=0;j<4;j++)box({-18.75f,1.202f+j*.009f,29.52f},{.67f,.008f,1.11f},cream,Fabric,.3f*j);
        lamp({-18.79f,1.44f,30.75f},5.61f,4);
        target(CabinLight,{-18.79f,1.46f,30.75f},.41f);
        lamp({-23.76f,2.41f,29.67f},4.6f,4);
        lamp({-21,2.68f,27.11f},4.2f,4);
        for(int s:{-1,1})solid({-21+s*.66f,.74f,27.27f},{.18f,1.48f,.31f},walnut);
        box({-21,1.36f,27.26f},{1.55f,.32f,.31f},oak);
        sign({-21,2.46f,27.76f},"N",.038f,1);
        sign({-21,.38f,27.76f},"S",.038f,1);
        sign({-22.08f,1.41f,27.76f},"W",.038f,1);
        sign({-19.92f,1.41f,27.76f},"E",.038f,1);
        V hub{-21,1.41f,27.73f};
        target(Steer,hub,.72f);
        for(int s:{-1,1})box({-21+s*.7f,.056f,28.76f},{.085f,.104f,1.38f},brass,Alloy);
        box({-21,.018f,28.76f},{1.36f,.04f,1.31f},tar,Alloy);
        target(FishCog,{-21,.15f,28.76f},.55f);
        set(LockerLid,{-23.56f,.71f,29.72f});
        box({-23.56f,.8f,30.17f},{1.46f,.237f,.96f},oak);
        for(int s:{-1,1})box({-23.56f+s*.43f,.8f,30.17f},{.089f,.26f,.98f},brass,Alloy);
        set(Hook);
        hoop({-23.64f,.699f,30.27f},.14f,.033f,brass,Alloy,14);
        tube({-23.51f,.7f,30.27f},{-23.16f,.7f,30.27f},.039f,brass);
        target(GetHook,{-23.56f,.74f,30.24f},.34f);
        set(HelmWheel,hub);wheel(hub,.685f,oak,10);
        tube(hub,hub+up*.68f,.047f,brass);disc(hub+up*.69f,.088f,white,Lit);
        set(Grating);
        for(int i=0;i<9;i++)box({-21.57f+.143f*i,.142f,28.76f},{.054f,.05f,1.29f},iron,Alloy);
        for(int s:{-1,1})box({-21,.144f,28.76f+s*.55f},{1.32f,.061f,.095f},iron,Alloy);
        set(Cog);
        hoop({-21,.078f,28.75f},.245f,.034f,brass,Alloy,14);
        for(int j=0;j<8;j++)tube({-21,.078f,28.75f},V{-21,.078f,28.75f}+radial(j*pi/4,.31f),.032f,brass);
    }
    void belfry(){
        set(Tower);
        box({20,-1.18f,36},{10,2.35f,10},slate,Stone);
        for(int i=0;i<19;i++)box({20,-.038f,31.26f+.526f*i},{10,.076f,.51f},shade(oak,randf(.69f,1.f)));
        for(int side:{-1,1}){
            float x=20+side*5;
            box({20+side*3.16f,2.08f,41},{3.71f,4.2f,.27f},slate,Stone);
            box({15,2,36+3.15f*side},{.27f,4.1f,3.74f},slate,Stone);
            for(int sz:{-1,1}){
                box({x,6.8f,36+5.f*sz},{.58f,13.6f,.58f},walnut);
                cyl({20+4.51f*side,0,36+4.5f*sz},7.68f,.216f,oak,Plank);
            }
        }
        box({25,2.01f,36},{.27f,4.07f,10},slate,Stone);
        box({20,2.01f,31},{10,4.07f,.27f},slate,Stone);
        for(int s:{-1,1}){
            box({20,8.42f,36+5.f*s},{10,8.86f,.27f},slate,Stone);
            box({20+5.f*s,8.42f,36},{.27f,8.86f,10},slate,Stone);
        }
        for(float y:{3.9f,7.74f,12.85f})box({20,y,36},{10.69f,.24f,10.69f},walnut);
        cyl({20,13,36},5.4f,7.46f,indigo,Alloy,8,.33f);
        cyl({20,18.35f,36},1.65f,.085f,brass);
        for(int j=0;j<4;j++){
            V n=radial(j*pi/2),u=radial(j*pi/2+pi/2);
            V p=V{20,10.12f,36}+n*5.23f;
            tube(p,p+n*.14f,2.1f,brass,Alloy,36);tube(p+n*.14f,p+n*.18f,1.9f,warm,Lit,36);
            p=p+n*.23f;
            for(int i=0;i<12;i++){
                float t=i*pi/6;V dir=u*std::sin(t)+up*std::cos(t);
                tube(p+dir*1.5f,p+dir*1.8f,.059f,tar);
            }
            tube(p,p+u*.78f+up*.87f,.088f,tar);
            tube(p,p-u*1.38f+up*.25f,.067f,tar);
        }
        // Ribbed masonry, inset windows and a cross beam above the clock entrance.
        for(int side:{-1,1}){
            V p{14.81f,2.26f,36+side*3.18f};
            box(p,{.16f,3.66f,1.74f},walnut);
            for(int i=0;i<5;i++)for(int j:{-1,1})
                box(p+V{-.113f,(i-2)*.615f,j*.343f},{.058f,.53f,.57f},shade(warm,.64f),Lit);
            for(float a:{1.35f,4.55f}){
                cyl({14.69f,0,36+side*a},7.7f,.222f,slate,Stone);
                for(float y:{.18f,3.61f,7.54f})cyl({14.69f,y,36+side*a},.23f,.31f,brass);
            }
        }
        for(float y=.24f;y<7.5f;y+=.48f){
            for(int side:{-1,1})box({14.858f,y,36+side*3.23f},{.038f,.039f,3.61f},iron,Stone);
        }
        tube({14.83f,5.84f,36},{14.68f,5.84f,36},1.26f,brass,Alloy,28);
        tube({14.71f,5.84f,36},{14.6f,5.84f,36},1.1f,indigo,Alloy,28);
        for(int i=0;i<8;i++){
            V mid{14.55f,5.84f,36},u{0,std::cos(i*pi/4),std::sin(i*pi/4)};
            V v{0,-u.z,u.y};
            poly(mid-v*.16f,mid+u*(i%2?.65f:.97f),mid+v*.16f,mid,ivory,Lit);
        }
        lamp({14.41f,2.88f,34.67f},4.6f);lamp({14.41f,2.88f,37.33f},4.6f);
        for(float x:{17.5f,20.f,22.5f}){
            V a{x,2.11f,31.22f};disc(a,1.07f,brass);disc(a+V{0,0,.069f},.928f,teal);
            ring(a+V{0,0,.124f},.846f,.041f,warm,Lit);
        }
        w.lights.push_back({{20,2.66f,33.69f},4.3f,6});
        sign({20,2.95f,40.7f},"ARCHIVE",.045f,-1);
        lamp({15.42f,2.73f,34.45f},5.5f);
        lamp({23.93f,2.36f,32.46f},5.22f);
        lamp({19.96f,2.5f,39.91f},6);
        for(int i=0;i<3;i++){
            V p{17.62f+i*2.38f,3.31f,32.23f};
            box({p.x,3.54f,32.2f},{2.38f,.28f,.49f},oak);
            set(Part(Bass+i),p);
            float r=.82f-.137f*i;
            cyl(p-up*1.47f,1.04f,r,brass,Alloy,26,r*.49f);
            cyl(p-up*1.54f,.113f,r+.117f,brass,Alloy,28,r);
            cyl(p-up*.46f,.23f,r*.49f,brass,Alloy,20,.11f);
            cyl(p-up*1.78f,1.83f,.074f,iron);
            cyl(p-up*2.61f,1.01f,.038f,rope,Fabric,7);
            hoop(p-up*2.59f,.115f,.027f,brass,Alloy,10);
            target(Action(RingLow+i),p-up*1.78f,.78f);
            set(Tower);
            sign({p.x,.52f,31.25f},i==0?"LOW":i==1?"MID":"HIGH",.042f,1);
        }
        solid({16.55f,.62f,38.33f},{1.49f,1.23f,1},walnut);
        box({16.55f,1.252f,38.33f},{1.29f,.034f,.71f},cream,Fabric);
        for(int j=0;j<4;j++)cyl({16.09f+.298f*j,1.285f,38.17f+(j==3?.35f:j==1?.167f:0)},.016f,.064f,tar);
        target(ReadScore,{16.55f,1.31f,38.27f},.56f);
        solid({23.05f,1.7f,38.89f},{2.65f,3.4f,.64f},walnut);
        disc({22.54f,1.85f,38.52f},.63f,tar);
        disc({22.54f,1.85f,38.49f},.1f,brass);
        target(MountCog,{22.54f,1.85f,38.39f},.57f);
        gear({22.09f,2.69f,38.39f},.336f);
        set(Drive,{22.54f,1.85f,38.34f});gear({22.54f,1.85f,38.34f},.47f);
        V pivot{23.65f,2.84f,38.22f};
        set(PendulumArm,pivot);cyl(pivot-up*1.69f,1.69f,.046f,brass);disc(pivot-up*1.65f,.28f,brass);
        target(ReadSwing,pivot-up*1.43f,.54f);
        set(TideKey);ring({20,.29f,33.05f},.146f,.034f,brass);cyl({20,.025f,33.05f},.18f,.034f,brass);
        box({20.06f,.046f,33.05f},{.136f,.056f,.07f},brass,Alloy);
        target(CatchKey,{20,.24f,33.06f},.36f);
        set(Grille);
        for(int j=-5;j<=5;j++)cyl({20+j*.25f,0,41},2.83f,.054f,iron);
        for(float h:{.16f,1.26f,2.73f})box({20,h,41},{2.77f,.142f,.152f},iron,Alloy);
        disc({20,1.28f,40.87f},.248f,brass);target(LiftGate,{20,1.38f,40.81f},.93f);
    }
    void tunnel(){
        set(Tunnel);
        for(int j=0;j<28;j++){
            box({20,-.164f-j*.15f,41.125f+j*.25f},{2.79f,.175f,.25f},shade(slate,randf(.67f,1.3f)),Stone);
            box({20,2.69f-j*.15f,41.125f+j*.25f},{3.24f,.285f,.26f},walnut);
        }
        for(int s:{-1,1}){
            box({20+s*1.45f,-.65f,45.56f},{.24f,7.29f,9.32f},slate,Stone);
            for(int j=0;j<3;j++){
                V a{20+s*1.19f,.64f+.33f*j,41},b=a+V{0,-4.2f,7};
                tube(a,b,.077f,copper);tube(b,b+V{0,0,2.21f},.077f,copper);
                for(int k=1;k<=4;k++){
                    V p=a+(b-a)*(.2f*k);
                    tube(p,p+unit(b-a)*.1f,.118f,brass);
                }
            }
        }
        box({20,-4.33f,49.12f},{2.83f,.24f,2.42f},slate,Stone);
        box({20,-1.19f,49.13f},{3.1f,.29f,2.51f},walnut);
        for(int j=0;j<5;j++){
            float z=41.43f+j*1.74f;
            float y=-std::min(4.2f,(z-41)*.6f);
            box({20,y+2.39f,z},{2.88f,.17f,.19f},iron,Alloy);
            if(j%2==0)lamp({21,y+1.98f,z},3.92f);
        }
        sign({20,.68f,43.52f},"WAVE  2",.031f);
        target(ReadWall,{20,.68f,43.47f},.53f);
        const V v{19.09f,-2.63f,47.69f};
        box(v+V{0,0,.2f},{.62f,.63f,.23f},iron,Alloy);
        set(PipeWheel,v);wheel(v,.355f,rose,6);target(TurnPipe,v,.5f);
        set(Sluice);
        box({20,-2.87f,49.02f},{2.77f,2.66f,.21f},teal,Alloy);
        for(int j=-3;j<=3;j++)box({20+j*.36f,-2.87f,48.89f},{.076f,2.66f,.062f},brass,Alloy);
    }
    void books(float x,float z){
        solid({x,-2.42f,z},{.84f,3.56f,2.9f},walnut);
        for(int j=0;j<6;j++){
            V p{x,-3.75f+.52f*j,z};
            box(p,{1.08f,.075f,2.96f},oak);
            for(int k=0;k<17;k++){
                if(randf()<.11f)continue;
                float height=randf(.294f,.449f);
                constexpr Ink colors[]={teal,rope,brick,indigo,emerald};
                V c=p+V{0,.036f+height/2,-1.32f+.163f*k};
                box(c,{1.012f,height,.144f},shade(colors[k%5],randf(.68f,1.06f)),Fabric);
                if(k%2==0)box(c+up*(height*.22f),{1.026f,.019f,.139f},brass,Alloy);
            }
        }
    }
    void archive(){
        set(Archive);
        box({20,-4.38f,60.5f},{14,.34f,21.22f},slate,Stone);
        box({20,1.37f,57},{14.51f,.39f,14.45f},indigo,Stone);
        for(int s:{-1,1}){
            box({20+7.f*s,-1.55f,57},{.32f,5.72f,14.25f},teal,Stone);
            for(float z:{50.f,64.f})box({20+4.14f*s,-1.49f,z},{5.72f,5.72f,.28f},slate,Stone);
            for(float z:{54.f,60.f}){
                books(20+5.68f*s,z);
                books(20+3.38f*s,z);
            }
            box({20+4.f*s,-2.06f,67.5f},{.31f,4.54f,7.44f},teal,Stone);
        }
        for(float z:{50.f,64.f})box({20,.05f,z},{3,2.51f,.34f},slate,Stone);
        for(int i=0;i<4;i++){
            float z=51.76f+i*3.49f;
            for(int s:{-1,1}){
                V p{20+2.26f*s,-4.22f,z};
                cyl(p,3.52f,.208f,slate,Stone);
                for(float h:{.32f,3.04f,3.39f})cyl(p+up*h,.119f,.31f,brass);
                w.obstacles.push_back({p+up,{.23f,1,.23f}});
                lamp(p+V{-.32f*s,2.04f,0},4.82f);
            }
            for(int j=0;j<14;j++){
                auto point=[&](int k){return V{20+2.26f*std::cos(pi*k/14),-.89f+1.84f*std::sin(pi*k/14),z};};
                tube(point(j),point(j+1),.212f,slate,Stone,8);
            }
            w.lights.push_back({{20,-.56f,z},5.84f,6});
        }
        solid({15.29f,-3.64f,51.29f},{1.72f,1.21f,1.06f},walnut);
        box({15.29f,-2.87f,51.29f},{1.13f,.35f,.62f},emerald,Alloy);
        disc({15.29f,-2.88f,51.64f},.156f,brass);
        target(OpenBox,{15.29f,-2.84f,51.57f},.52f);
        lamp({14.21f,-2.18f,51.52f});
        set(LockBox,{15.29f,-2.62f,51.61f});
        box({15.29f,-2.62f,51.29f},{1.17f,.11f,.72f},brass,Alloy);
        set(Archive);
        V pump{24.36f,-2.79f,57.54f};
        solid(pump+V{0,.04f,.33f},{2.9f,2.99f,.55f},teal,Alloy);
        sign(pump+up*1.21f,"PUMP",.044f);
        for(int n=0;n<6;n++){
            float a=n*pi/3;
            sign(pump+V{-.728f*std::sin(a),.728f*std::cos(a),-.041f},std::to_string(n),.023f);
        }
        box(pump+V{1.03f,0,-.09f},{.15f,.85f,.19f},brass,Alloy);
        lamp(pump+V{-1.26f,.88f,-.25f},4.52f);
        set(PumpLever);
        box(pump+V{1.03f,.3f,-.16f},{.36f,.137f,.22f},rose,Alloy);
        target(Drain,pump+V{1.03f,.3f,-.16f},.29f);
        set(PumpWheel,pump);wheel(pump,.44f,rose,6);
        disc(pump+V{0,.518f,-.061f},.071f,mint,Lit);target(SetPump,pump,.56f);
        set(Archive);
        // Celestial globe, armillary and etched vault plates.
        V orb{15.14f,-2.68f,57.01f};
        cyl(orb-up*1.53f,.94f,.33f,oak,Plank);
        for(int j=-5;j<=5;j++){
            float h=j*.102f;
            cyl(orb+up*h,.1f,std::sqrt(.36f-h*h),indigo,Alloy,25);
        }
        ring(orb,.72f,.039f,brass);hoop(orb,.729f,.036f,brass,Alloy,24);
        lamp(orb+V{-.81f,.48f,0},4.7f);
        target(Globe,orb,.66f);
        for(int i=0;i<3;i++){
            V p{22.18f+i*1.32f,-2.85f,63.64f};
            disc(p,.494f,brass);
            set(Part(StarPlate+i));
            disc(p-V{0,0,.062f},.405f,indigo);
            sign(p-V{0,0,.151f},i==0?"STAR":i==1?"BELL":"WAVE",.025f);
            target(Action(SealStar+i),p,.474f);
            set(Archive);
        }
        lamp({24,-1.6f,63.28f},6);
        set(Flood);
        box({20,-3.78f,57},{13.81f,.071f,13.81f},0x186481,Waves);
        set(VaultDoor);
        box({20,-2.48f,64},{2.91f,3.5f,.265f},teal,Alloy);
        for(int s:{-1,1})box({20+1.23f*s,-2.52f,63.83f},{.126f,3.29f,.142f},brass,Alloy);
        gear({20,-2.61f,63.68f},.894f);
        set(Archive);
        box({20,-2.18f,71},{8.37f,4.35f,.31f},walnut);
        box({20,.07f,67.54f},{8.38f,.31f,7.34f},iron);
        solid({20,-3.59f,68.62f},{2.99f,1.21f,1.35f},walnut);
        for(int i=0;i<19;i++){
            V p{16.7f+.368f*i,-3.84f,70.73f};
            box(p+up*1.38f,{.35f,3.07f,.18f},shade(oak,randf(.6f,1.4f)));
            for(int j=0;j<8;j++)box(p+up*(j*.39f)-V{0,0,.14f},{.166f,.087f,.081f},brass,Alloy);
        }
        sign({20,-1.12f,70.55f},"THOSE WHO CAME HOME",.045f);
        lamp({18.97f,-2.73f,68.55f},5.12f);
        lamp({21.03f,-2.73f,68.55f},5.12f);
        set(Ledger);
        box({20,-2.87f,68.66f},{1.08f,.168f,.686f},cream,Fabric);
        box({20,-2.76f,68.66f},{1.13f,.075f,.71f},brick);
        for(int i:{-1,1})box({20+.39f*i,-2.715f,68.66f},{.053f,.031f,.719f},brass,Alloy);
        target(TakeLog,{20,-2.76f,68.66f},.56f);
    }
    void facade(float x,const char* title,Ink tint){
        box({x,-1.34f,50},{10.2f,2.66f,10.5f},slate,Stone);
        for(int i=0;i<25;i++)box({x,-.052f,45.2f+.4f*i},{10.12f,.104f,.39f},shade(tint,randf(.65f,1.1f)),Stone);
        for(int s:{-1,1}){
            box({x+s*3.13f,1.76f,45},{3.81f,3.519f,.22f},tint,Stone);
            for(int j=-1;j<=1;j++){
                V p{x+s*3.16f+j*1.06f,1.86f,44.85f};
                box(p,{.92f,2.22f,.167f},walnut);
                for(int k=-1;k<=1;k++)box(p+up*(k*.66f)-V{0,0,.093f},{.79f,.596f,.044f},shade(mint,randf(.49f,.79f)),Lit);
            }
            box({x+5*s,.66f,50},{.25f,1.39f,10.22f},tint,Stone);
            for(int j=0;j<9;j++)box({x+5*s,2.14f,45+1.25f*j},{.137f,4.37f,.122f},brass,Alloy);
            for(float y:{1.39f,2.64f,4.2f})box({x+5*s,y,50},{.15f,.11f,10.27f},iron,Alloy);
        }
        doorFrame(x,45);
        box({x,3.67f,45},{10.2f,1.04f,.31f},tint,Stone);
        sign({x,3.67f,44.79f},title,.063f);
        box({x,2.16f,55},{10.23f,4.31f,.29f},tint,Stone);
    }
    void pot(V p){
        cyl(p,.41f,.188f,copper,Stone,9,.276f);
        cyl(p+up*.387f,.061f,.306f,brick,Stone,9);
    }
    void plant(V p,float h,Ink flower,bool potted=true){
        if(potted)pot(p);
        V bud=p+up*h;
        tube(p+up*.405f,bud,.019f,leaf,Plank,5);
        for(int i=0;i<11;i++){
            float a=i*2.4f;
            V stem=p+up*(.42f+i*(h-.48f)/11);
            V tip=stem+radial(a,randf(.29f,.53f))+up*randf(.14f,.32f);
            V v=radial(a+pi/2,.13f);
            V mid=(stem+tip)*.5f+up*.052f;
            poly(stem,mid-v,tip,mid+v,shade(leaf,randf(.55f,1.38f)),Fabric);
            if(flower&&i<8)poly(bud,bud+v*.47f+up*.1f,bud+radial(i*pi/4,.22f)+up*.14f,bud-v*.47f+up*.09f,flower,Fabric);
        }
        if(flower)cyl(bud,.137f,.065f,warm,Lit,7);
    }
    void garden(){
        set(Garden);facade(-8,"SALT GLASSHOUSE",emerald);
        // A ribbed conservatory with a high clear skylight.
        for(int j=0;j<=8;j++){
            float z=45+1.25f*j;
            for(int s:{-1,1}){
                V a{-8+5.f*s,4.16f,z},b{-8,6.73f,z};
                tube(a,b,.072f,brass);
                if(j==8)poly(a,b,{-8,4.16f,z},a,teal,Stone,true);
            }
            if(j==0||j==8)tube({-13,4.19f,z},{-3,4.19f,z},.12f,iron);
        }
        for(int j=-3;j<=3;j++)tube({-8+j*1.28f,6.73f-.657f*std::abs(j),45},
            {-8+j*1.28f,6.73f-.657f*std::abs(j),55},.041f,iron);
        for(int s:{-1,1}){
            solid({-8+s*4.1f,.32f,49.74f},{1.29f,.64f,7.67f},teal,Stone);
            for(int j=0;j<11;j++){
                plant({-8+s*4.38f,.65f,46.42f+j*.641f},randf(1.22f,2.72f),j%3==0?rose:0);
                plant({-8+s*3.59f,.65f,46.39f+j*.644f},randf(.75f,1.43f),j%2?cream:0);
            }
            for(int j=0;j<6;j++){
                V p{-8+s*3.29f,3.43f+randf(-.33f,.48f),46.46f+j*1.42f};
                tube(p,p+up*1.61f,.017f,brass);
                plant(p,.812f,0);
            }
            lamp({-8+2.03f*s,2.48f,51.49f},5.25f);
            tube({-8+2.03f*s,2.71f,51.49f},{-8+2.03f*s,5.72f,51.49f},.018f,brass);
        }
        // Thin hanging chains support the inspection lights.
        for(V p: {V{-10.92f,2.77f,47.32f},V{-4.94f,2.7f,48.2f}})
            cyl(p,.04f+4.88f-p.y,.021f,brass);
        lamp({-10.92f,2.77f,47.32f},5.5f);
        lamp({-4.94f,2.7f,48.2f},4.8f);
        V cage{-10.83f,1.02f,47.73f};
        cyl(cage,.091f,.47f,brass);
        for(int i=0;i<14;i++){
            V side=radial(i*pi/7,.456f);
            tube(cage+side,cage+side+up*.81f,.018f,brass);
            tube(cage+side+up*.81f,cage+up*1.23f,.018f,brass);
        }
        hoop(cage+up*.81f,.46f,.032f,brass,Alloy,16);
        plant(cage+up*.101f,.86f,0);target(Birdcage,cage+up*.55f,.57f);
        V pool{-4.98f,.8f,48.56f};
        cyl(pool,.19f,.68f,0x197885,Alloy,22);hoop(pool+up*.189f,.682f,.074f,brass);
        for(int i=0;i<4;i++)cyl(pool+up*.21f+radial(i*pi/2,.39f),.019f,.137f,ivory,Lit,8);
        target(Lilies,pool+up*.24f,.68f);
        V window{-8,2.58f,54.73f};
        disc(window,1.53f,brass);disc(window-V{0,0,.06f},1.42f,0x276676,Lit);
        ring(window-V{0,0,.121f},1.24f,.024f,warm,Lit);
        for(int i=0;i<12;i++){
            V q{std::cos(i*pi/6),std::sin(i*pi/6),0};
            tube(window+q*1.01f-V{0,0,.16f},window+q*1.42f-V{0,0,.16f},.031f,brass);
        }
        for(int s:{-1,1}){
            V p=window-V{0,0,.18f};
            poly(p+up*.15f,p+V{s*.95f,.75f,0},p+V{.52f*s,-.07f,0},p-up*.23f,ivory,Lit);
            poly(p-up*.12f,p+V{s*.32f,-.81f,0},p-up*.39f,p,cream,Lit,true);
        }
        target(Window,window,.98f);
        solid({-8,.52f,52.21f},{4.05f,1.04f,1.04f},walnut);
        for(int i=0;i<3;i++){
            V p{-6.54f-i*1.46f,1.07f,52.13f};
            set(Garden);
            pot(p);
            // Only the foliage and the float in the measuring tube rise with the water.
            V meter=p+V{.45f,.27f,-.22f};
            cyl(meter,.552f,.046f,brass);
            cyl(p+up*.39f,.56f,.028f,leaf,Plank,7);
            sign(p-V{0,.207f,.57f},i==0?"IVY":i==1?"LILY":"FERN",.027f);
            for(int k=0;k<=4;k++)box(meter+up*(.114f*k),{.169f,.023f,.088f},brass,Alloy);
            set(Part(IvyLevel+i));
            cyl(meter-up*.035f,.07f,.079f,mint,Lit);
            plant(p,.82f,i==1?rose:0,false);
            target(Action(Ivy+i),p+up*.42f,.521f);
        }
        set(Garden);
        solid({-8,.551f,48.35f},{1.48f,1.102f,.88f},teal);
        box({-8,1.15f,48.35f},{.87f,.101f,.62f},walnut);
        box({-8,1.209f,48.35f},{.78f,.025f,.52f},cream,Fabric);
        target(PressJournal,{-8,1.23f,48.31f},.57f);
        sign({-8,.71f,47.88f},"JOURNAL",.024f);
        set(Bird);
        for(int s:{-1,1})poly({-8,1.26f,48.1f},{-8+.28f*s,1.37f,48.42f},{-8,1.26f,48.49f},{-8,1.26f,48.1f},ivory,Fabric,true);
    }
    void observatory(){
        set(Dome);facade(6,"TIDE OBSERVATORY",indigo);
        w.lights.push_back({{6,3.13f,47.31f},5.12f,6});
        V center{6,4.16f,50};
        for(int j=0;j<18;j++){
            float t=j*pi/9;
            auto rib=[&](int k){return center+radial(t,5.06f*std::cos(k*.17f))+up*(4.31f*std::sin(k*.17f));};
            for(int i=0;i<9;i++){
                V p=rib(i),q=rib(i+1);
                tube(p,q,.057f,brass,Alloy,6);
                if(i<4){
                    V b=center+rotate(p-center,pi/9),c=center+rotate(q-center,pi/9);
                    poly(p,q,c,b,shade(indigo,.66f),Alloy);
                }
            }
        }
        hoop(center,5.1f,.14f,copper);hoop(center+up*2.72f,3.95f,.082f,brass);
        for(int j=0;j<74;j++){
            V p=center+radial(randf(0,2*pi),randf(2.5f,4.59f))+up*randf(.18f,2.37f);
            cyl(p,.041f,.027f,white,Lit,5);
        }
        V stand{6,.05f,49.32f};
        cyl(stand,.224f,.792f,iron);cyl(stand,.282f,.64f,brass);
        cyl(stand,1.75f,.233f,teal);
        w.obstacles.push_back({stand+up,{.68f,1,.68f}});
        for(int i=0;i<3;i++){
            V v=stand+radial(i*pi*2/3,.92f);
            tube(stand+up*1.34f,v,.073f,brass);
        }
        V scope=stand+up*1.92f;
        set(Telescope,scope);
        V aim=unit({0,.59f,-1});
        tube(scope-aim*1.22f,scope+aim*1.99f,.174f,brass,Alloy,24,.339f);
        for(float t:{-1.15f,-.7f,.05f,1.31f,1.93f})
            tube(scope+aim*t,scope+aim*(t+.09f),.281f+t*.057f,iron,Alloy,24);
        tube(scope+aim*2.05f,scope+aim*2.12f,.293f,mint,Lit,24);
        target(LookStars,scope,.84f);
        set(Dome);
        lamp({3.48f,2.79f,47.1f},5.68f);lamp({8.86f,2.31f,51.52f},5.47f);
        lamp({3.21f,2.32f,54.23f},4.9f);
        solid({2.72f,.78f,48.8f},{1.12f,1.56f,1.12f},teal);
        V dial{2.72f,1.64f,48.8f};
        cyl(dial,.05f,.556f,brass);cyl(dial+up*.052f,.042f,.486f,indigo);
        tube(dial+up*.112f,dial+V{.32f,.112f,-.32f},.037f,ivory,Lit);
        target(TideDial,dial,.542f);
        V moon{9.11f,2.01f,48.6f};
        disc(moon,.72f,white,Lit);disc(moon+V{-.26f,.119f,-.102f},.659f,indigo);
        tube(moon+up*.67f,moon+up*3.11f,.021f,brass);
        target(Crescent,moon,.658f);
        for(int i=0;i<3;i++){
            V p{8.01f-i*2.01f,1.88f,54.51f};
            disc(p,.898f,brass);disc(p-V{0,0,.065f},.807f,indigo);
            for(int n=0;n<8;n++){
                float a=-n*pi/4;
                disc(p+V{.701f*std::sin(a),.701f*std::cos(a),-.14f},.043f,n?brass:mint,n?Alloy:Lit);
            }
            sign(p-V{0,1.09f,.13f},i==0?"WAVE":i==1?"MOON":"STAR",.033f);
            set(Part(WaveHand+i),p);
            tube(p-V{0,0,.175f},p+V{0,.618f,-.175f},.048f,warm,Lit);
            disc(p-V{0,0,.2f},.141f,brass);
            target(Action(AimWave+i),p,.78f);
            set(Dome);
        }
        solid({9.68f,.579f,53.47f},{1.44f,1.158f,1.28f},oak);
        box({9.68f,1.31f,53.47f},{1.13f,.32f,.82f},iron,Alloy);
        cyl({9.68f,1.47f,53.24f},.182f,.089f,brass);
        cyl({9.68f,1.64f,53.24f},.09f,.177f,rose);
        target(Telegraph,{9.68f,1.59f,53.29f},.49f);
        set(Message);box({9.65f,1.5f,53.74f},{.87f,.03f,.26f},cream,Fabric);
    }
};
}

void buildDistrict(World& world){
    District builder(world);
    builder.town();builder.beach();builder.shipyard();builder.belfry();
    builder.tunnel();builder.archive();builder.garden();builder.observatory();
}
}
