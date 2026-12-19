#include "Cove.h"
#include <algorithm>

namespace cove {
namespace {
using Ink=uint32_t;
constexpr Ink oak=0x875236,walnut=0x4b2c20,tar=0x202528,iron=0x354146,teal=0x326062,
    brass=0xe2a453,rope=0xc29b68,cream=0xe6dbbd,brick=0x9c3428,slate=0x47505a,
    warm=0xffc36b,white=0xfff5d2;
Ink shade(Ink c,float k){
    Ink out=0;
    for(int n=0;n<24;n+=8)out|=Ink(bound(float((c>>n)&255)*k,0,255))<<n;
    return out;
}
struct Builder {
    World& w;
    Part part=Island;
    uint32_t seed=429;
    explicit Builder(World& world):w(world){}
    float randf(float a=0,float b=1){
        seed=1664525*seed+1013904223;
        return a+(b-a)*(float(seed>>8)/16777216.f);
    }
    void set(Part id,V pivot={}){
        part=id;
        w.batches[id].pivot=pivot;
    }
    void poly(V a,V b,V c,V d,Ink color,Finish f,bool tri=false){
        V u=unit(b-a),n=unit(cross(b-a,c-a)),v=cross(n,u);
        if(std::abs(u.y)>.8f&&f==Plank){V tmp=v;v=u;u=tmp;}
        auto& buf=w.batches[part].vertices;
        auto emit=[&](V p){buf.push_back({p,n,dot(p,u),dot(p,v),color,f});};
        emit(a);emit(b);emit(c);
        if(!tri){emit(a);emit(c);emit(d);}
    }
    void block(V center,V x,V y,V z,Ink color,Finish m=Plank){
        V a=center-x-y-z,b=center+x-y-z,c=center+x+y-z,d=center-x+y-z;
        V e=a+z*2,f=b+z*2,g=c+z*2,h=d+z*2;
        poly(e,f,g,h,color,m);poly(b,a,d,c,color,m);
        poly(f,b,c,g,color,m);poly(a,e,h,d,color,m);
        poly(h,g,c,d,color,m);poly(a,b,f,e,color,m);
    }
    void box(V center,V size,Ink color,Finish m=Plank,float angle=0){
        block(center,radial(angle,size.x*.5f),up*(size.y*.5f),radial(angle+pi/2,size.z*.5f),color,m);
    }
    void solid(V p,V size,Ink c,Finish m=Plank){
        box(p,size,c,m);w.obstacles.push_back({p,size*.5f});
    }
    void tube(V a,V b,float r,Ink c,Finish m=Alloy,int sides=12,float end=-1){
        if(end<0)end=r;
        V axis=unit(b-a);
        V u=unit(cross(axis,std::abs(axis.y)<.8f?up:V{0,0,1})),v=cross(axis,u);
        V last=u;
        for(int i=1;i<=sides;i++){
            float angle=2*pi*i/sides;
            V p=u*std::cos(angle)+v*std::sin(angle);
            poly(a+last*r,a+p*r,b+p*end,b+last*end,c,m);
            poly(b,b+last*end,b+p*end,b,c,m,true);
            poly(a,a+p*r,a+last*r,a,c,m,true);
            last=p;
        }
    }
    void cyl(V base,float h,float r,Ink c,Finish m=Alloy,int sides=16,float top=-1){
        tube(base,base+up*h,r,c,m,sides,top);
    }
    void hoop(V p,float r,float thickness,Ink c,Finish m=Alloy,int sides=48){
        for(int i=0;i<sides;i++){
            float t=2*pi*i/sides;
            tube(p+radial(t,r),p+radial(t+2*pi/sides,r),thickness,c,m,6);
        }
    }
    void lamp(V p,float radius=4,int kind=0){
        cyl(p-up*.22f,.055f,.157f,tar);
        cyl(p-up*.165f,.33f,.113f,warm,Lit,10);
        cyl(p+up*.165f,.115f,.18f,brass,Alloy,10,.074f);
        cyl(p+up*.28f,.056f,.045f,tar);
        for(int j=0;j<4;j++)cyl(p+radial(j*pi/2,.124f)-up*.17f,.34f,.014f,iron);
        w.lights.push_back({p,radius,kind});
    }
    void barrel(V p){
        cyl(p,.49f,.34f,oak,Plank,16,.397f);cyl(p+up*.49f,.49f,.397f,oak,Plank,16,.34f);
        for(float h:{.06f,.28f,.66f,.88f})cyl(p+up*h,.051f,.358f+.1f*(.48f-std::abs(h-.48f)),iron);
        cyl(p+up*.982f,.025f,.28f,walnut,Plank);
        w.obstacles.push_back({p+up*.5f,{.38f,.5f,.38f}});
    }
    void sea(){
        set(Sky); // double-sided, closed, world-space sky
        V a{0,-120,0},b{0,165,0};
        tube(a,b,255,0x64859b,Clouds,36);
        set(Sea);
        for(int ix=-56;ix<56;ix++){
            auto grid=[](int n){return .24f*n+.00094f*n*n*n;};
            for(int iz=-56;iz<56;iz++){
                const float x=grid(ix),z=grid(iz),xx=grid(ix+1),zz=grid(iz+1);
                // Leave the cellar dry below sea level.
                if(x<-4.9f&&xx>-13.55f&&z<9.1f&&zz>4.5f)continue;
                poly({x,-1.3f,z},{x,-1.3f,zz},{xx,-1.3f,zz},{xx,-1.3f,z},0x204653,Waves);
            }
        }
        set(Island);
        for(int j=0;j<250;j++){
            float t=randf(-pi,pi),r=randf(72,145),h=randf(3,16)*(1+.58f*std::sin(t*8));
            if(j<130){t=randf(-pi-.14f,.18f);r=randf(6,15);h=randf(1.2f,3.8f);}
            if(j>=130&&j<172){r=randf(5,14);t=randf(.18f,pi-.18f);h=randf(1.1f,2.8f);}
            V center=radial(t,r)-up*2.f;
            if(j<172&&center.z>2&&std::abs(center.x)<6.35f)continue;
            if(j>=172&&std::abs(t+pi/2-shipBearing)<.22f)continue;
            if(center.x< -3.f&&center.x> -16&&center.z>2&&center.z<11)continue;
            V high=center+V{randf(-.5f,.5f)*h,h,randf(-.25f,.25f)*h};
            tube(center,high,h*randf(.53f,1.1f),shade(slate,randf(.45f,.92f)),Stone,7,h*.27f);
        }
        cyl({0,-2,0},2,5.9f,slate,Stone,32,5.35f);
        box({0,-1.22f,8},{9.95f,2.32f,10},slate,Stone);
        box({-9,-1.98f,8.96f},{8,3.84f,.35f},slate,Stone);
        // The trawler has a raised bow, two masts and a light visible from the lantern.
        box(ship+V{0,.6f,0},{13,1.55f,4},brick,Alloy);
        box(ship+V{0,1.39f,0},{13.4f,.18f,4.15f},cream);
        box(ship+V{-2,2.5f,0},{4,2.1f,3},cream);
        box(ship+V{-2,3.56f,0},{4.5f,.16f,3.4f},tar);
        for(int i=-3;i<=-1;i++)box(ship+V{float(i),2.85f,1.51f},{.83f,.66f,.04f},warm,Lit);
        for(float x:{-4.3f,2.8f}){
            cyl(ship+V{x,1,0},7,.093f,oak);
            tube(ship+V{x,7.6f,0},ship+V{6,1.5f,0},.032f,tar);
        }
        cyl(ship+V{2.8f,8,0},.46f,.245f,0xff351a,Lit);
        set(Rescue);
        box(ship+V{0,1.55f,2.1f},{12,.22f,.1f},white,Lit);
        cyl(ship+up*6,1.6f,.6f,warm,Lit);
        w.lights.push_back({ship+up*6,15,3});set(Island);
    }
    void quay(){
        for(int j=0;j<56;j++){
            float z=10.14f+j*.266f,r=z<13?6:3.6f;
            float split=randf(-1,1);
            for(int side:{-1,1}){
                box({(side*r+split)/2,randf(-.087f,-.075f),z},{r-side*split-.016f,.15f,.252f},shade(0x806653,randf(.65f,1.18f)));
                for(float x:{r-.39f,r*.46f})cyl({x*side,.001f,z},.008f,.023f,iron,Alloy,6);
            }
        }
        for(int side:{-1,1}){
            for(int j=0;j<=5;j++){
                V p{side*3.56f,0,13.1f+j*2.32f};
                cyl(p-up*2,3.15f,.135f,walnut,Plank);
                for(float h:{.18f,.84f,1.09f})cyl(p+up*h,.06f,.149f,iron);
                for(int k=0;k<4;k++)cyl(p+up*(.66f+k*.042f),.042f,.155f,rope,Fabric,10);
                if((j==1&&side<0)||(j==3&&side>0))lamp(p+up*1.37f,4.7f);
                if(j==5)break;
                for(int k=0;k<10;k++){
                    auto ropeAt=[&](float t){return p+V{0,.74f-.26f*std::sin(pi*t),t*2.32f};};
                    tube(ropeAt(k*.1f),ropeAt((k+1)*.1f),.038f,rope,Fabric,6);
                }
            }
        }
        barrel({-4.46f,0,10.9f});barrel({-3.69f,0,11.29f});barrel({4.3f,0,11});
        barrel({-2.81f,0,16.6f});
        // Mooring line wound on the dock.
        for(int i=0;i<6;i++)hoop({-2.62f,.045f,17.75f},.18f+.052f*i,.029f,rope,Fabric,22);
    }
    void cottage(){
        for(int side:{-1,1}){
            // Dark backing behind the overlapping cladding keeps indoor light out of the seams.
            box({side*3.04f,2,10},{4.03f,4,.094f},tar);
            box({side*3.54f,2,3.55f},{3.01f,4,.092f},tar);
        }
        for(int i=0;i<20;i++){
            float h=.105f+.204f*i;
            for(int s:{-1,1}){
                box({s*3.035f,h,10},{4.08f,.197f,.2f},shade(teal,randf(.76f,1.1f)));
                box({s*3.53f,h,3.55f},{3.04f,.196f,.19f},oak);
                if(s>0||i>12)box({s*5.f,h,6.79f},{.19f,.197f,6.58f},oak);
                else for(float z:{4.57f,9.02f})box({-5,h,z},{.19f,.197f,2.15f},oak);
            }
            if(h>2.72f)box({0,h,10},{2,.197f,.19f},teal);
        }
        for(int i=0;i<33;i++)box({0,-.066f,3.65f+.197f*i},{10,.124f,.19f},shade(oak,randf(.63f,1.06f)));
        box({0,4.1f,6.8f},{10.5f,.18f,6.7f},walnut);
        for(float z:{3.65f,5.48f,7.33f,9.81f}){
            box({0,3.82f,z},{10,.28f,.24f},walnut);
            for(int s:{-1,1})box({s*4.79f,1.95f,z},{.24f,3.9f,.24f},walnut);
        }
        for(int s:{-1,1}){
            // Pitched roof with overlapping courses, trimmed rafters and a fascia.
            for(int j=0;j<15;j++){
                V p{0,5.55f-j*.109f,6.8f+s*(j+.5f)*.26f};
                block(p,{5.46f,0,0},{0,.07f,.027f*s},{0,-.066f,.144f*s},shade(slate,randf(.57f,.91f)),Stone);
            }
            box({0,3.92f,6.8f+s*3.98f},{11,.22f,.19f},walnut);
            for(float x:{-4.89f,-1.02f,1.02f,4.89f})box({x,2,10.17f},{.18f,4,.23f},walnut);
            for(int j=0;j<9;j++)box({s*5.f,4.13f+.15f*j,6.8f},{.21f,.142f,6.65f-.72f*j},teal);
            for(float z:{9.865f,10.135f}){
                const float x=3*s;
                box({x,1.94f,z},{1.58f,1.99f,.05f},walnut);
                const float face=z<10?-.044f:.044f;
                for(int row=-1;row<=1;row++)for(int col:{-1,1}){
                    box({x+col*.347f,1.94f+.583f*row,z+face},{.612f,.524f,.026f},z<10?0x7493a6:warm,z<10?Alloy:Lit);
                }
                box({x,.95f,z},{1.97f,.113f,.38f},oak);
                box({x,2.96f,z},{1.8f,.14f,.19f},walnut);
            }
            for(int side:{-1,1}){
                float x=3*s+side*1.12f;
                box({x,1.94f,10.21f},{.53f,1.94f,.088f},brick);
                for(float h:{1.24f,2.6f})box({x,h,10.27f},{.55f,.11f,.07f},iron);
            }
        }
        box({0,5.64f,6.8f},{11,.19f,.3f},iron);
        box({3.84f,5.47f,6.1f},{.74f,2.64f,.83f},slate,Stone);
        box({3.84f,6.87f,6.1f},{.95f,.2f,1},iron);
        box({0,2.84f,10.25f},{2.36f,.23f,.46f},walnut);
        for(float x:{-1.42f,1.42f})box({x,2.52f,10.35f},{.071f,.056f,.52f},iron,Alloy);
        // Brass compass inset above the lintel.
        tube({0,3.36f,10.1f},{0,3.36f,10.23f},.35f,brass,Alloy,32);
        tube({0,3.36f,10.225f},{0,3.36f,10.244f},.29f,tar,Alloy,32);
        for(int i=0;i<8;i++){
            float t=i*pi/4;
            V p{0,3.36f,10.248f},a{.077f*std::sin(t),-.077f*std::cos(t),0};
            V b=V{std::cos(t),std::sin(t),0}*(i%2?.185f:.282f);
            poly(p+a,p+b,p-a,p,brass,Alloy,true);
        }
        lamp({-1.42f,2.23f,10.52f},5);lamp({1.42f,2.23f,10.52f},5);
        set(Entrance,{-1,0,10});
        for(int i=0;i<9;i++)box({-.88f+i*.22f,1.345f,10},{.213f,2.69f,.135f},shade(oak,randf(.77f,1.04f)));
        for(int s:{-1,1}){
            for(float h:{.37f,2.29f}){
                box({-.22f,h,10+s*.081f},{1.58f,.145f,.058f},tar,Alloy);
                for(int i=0;i<5;i++)box({-.87f+.32f*i,h,10+s*.115f},{.04f,.04f,.03f},brass,Alloy);
            }
            box({.67f,1.23f,10+s*.08f},{.2f,.36f,.055f},brass,Alloy);
            tube({.67f,1.23f,10},{.67f,1.23f,10+s*.21f},.072f,brass);
        }
        set(Island);
        w.targets.push_back({OpenDoor,{0,1.45f,10.13f},1.03f});
        // Insulated exterior of the old pump house.
        box({-9,1.36f,4.41f},{8,3.9f,.31f},slate,Stone);
        box({-13.55f,.8f,6.8f},{.24f,5.1f,5.1f},slate,Stone);
        box({-9,1.63f,9.16f},{8,3.3f,.4f},slate,Stone);
        box({-9,3.23f,6.8f},{8.5f,.34f,5.3f},iron);
        for(int i=0;i<13;i++){
            float h=3.53f+i*.074f;
            box({-9,h,9.56f-i*.225f},{8.72f,.143f,.27f},shade(tar,randf(.66f,1.3f)),Alloy);
            box({-9,h,4.05f+i*.225f},{8.72f,.143f,.27f},shade(tar,randf(.66f,1.3f)),Alloy);
        }
        for(int j=0;j<4;j++){
            float x=-6.18f-j*1.91f;
            box({x,1.94f,9.41f},{1.45f,1.58f,.11f},tar);
            for(int row=0;row<3;row++)for(int col=0;col<3;col++){
                V p{x-.417f+.417f*col,1.48f+.457f*row,9.49f};
                box(p,{.362f,.405f,.074f},shade(0x4e7077,randf(.5f,1.1f)),Alloy);
                set(BeaconGlow);box(p+V{0,0,.045f},{.361f,.403f,.015f},warm,Lit);set(Island);
            }
            box({x,1.12f,9.41f},{1.76f,.115f,.41f},oak);
        }
        for(float x:{-12.96f,-9.02f,-5.07f})cyl({x,-1.13f,9.68f},4.59f,.129f,iron);
        lamp({-9,2.61f,9.92f},4.9f);
        box({-9,2.97f,9.5f},{.12f,.08f,.9f},iron,Alloy);
    }
    void desk(){
        solid({2.85f,.91f,4.28f},{3.5f,.14f,1.28f},oak);
        for(float x:{1.31f,4.37f})for(float z:{3.88f,4.68f})box({x,.46f,z},{.171f,.92f,.171f},walnut);
        for(float x:{1.61f,3.96f})solid({x,.43f,4.32f},{.79f,.83f,1.01f},walnut);
        // Open book with gilded spine, page edges and ink.
        for(int s:{-1,1}){
            box({1.72f+.177f*s,1.015f,4.57f},{.35f,.071f,.48f},cream,Fabric);
            for(int i=0;i<10;i++)box({1.72f+.177f*s,1.054f,4.41f+.034f*i},{randf(.12f,.26f),.003f,.009f},walnut);
        }
        box({1.72f,1.04f,4.57f},{.02f,.04f,.5f},brick);
        w.targets.push_back({Journal,{1.7f,1.08f,4.56f},.31f});
        for(int j=0;j<6;j++){
            V p{randf(2.4f,3.2f),.988f+.005f*j,randf(4.04f,4.61f)};
            box(p,{.45f,.006f,.31f},shade(cream,randf(.7f,1)),Fabric,randf(-.4f,.4f));
        }
        lamp({2.15f,1.205f,4.16f},5.4f);
        cyl({3.4f,.98f,4.55f},.185f,.09f,cream);cyl({3.4f,1.16f,4.55f},.01f,.077f,walnut);
        box({4.03f,1.275f,4.33f},{.91f,.57f,.525f},walnut);
        for(int i=0;i<7;i++)box({3.685f+.047f*i,1.28f,4.61f},{.026f,.41f,.03f},brass,Alloy);
        box({4.21f,1.4f,4.608f},{.37f,.15f,.023f},warm,Lit);
        for(float x:{4.1f,4.32f})tube({x,1.17f,4.57f},{x,1.17f,4.69f},.081f,brass);
        tube({4.31f,1.56f,4.29f},{4.47f,2.32f,4.31f},.012f,brass);
        w.targets.push_back({Radio,{4,1.29f,4.55f},.43f});
        set(Drawer);
        box({2.78f,.525f,4.55f},{1.36f,.075f,.68f},walnut);
        box({2.78f,.68f,4.91f},{1.42f,.31f,.078f},oak);
        for(float x:{2.12f,3.44f})box({x,.69f,4.56f},{.055f,.26f,.68f},oak);
        for(float x:{2.61f,2.95f})tube({x,.69f,4.92f},{x,.69f,5.04f},.025f,brass);
        tube({2.61f,.69f,5.04f},{2.95f,.69f,5.04f},.025f,brass);
        w.targets.push_back({OpenDrawer,{2.78f,.68f,5},.42f});
        set(Key);
        hoop({2.66f,.596f,4.61f},.089f,.023f,brass,Alloy,12);
        tube({2.74f,.598f,4.61f},{3.02f,.598f,4.61f},.026f,brass);
        for(float x:{2.92f,3.f})box({x,.596f,4.656f},{.032f,.047f,.1f},brass,Alloy);
        w.targets.push_back({TakeKey,{2.8f,.67f,4.61f},.25f});
        set(Island);
        // Faded woven runner with a compass rose.
        box({0,.005f,6.82f},{3.1f,.02f,4.36f},0x82372b,Fabric);
        for(int s:{-1,1}){
            box({s*1.42f,.019f,6.82f},{.043f,.006f,4.25f},rope,Fabric);
            box({0,.019f,6.82f+s*2},{2.95f,.006f,.055f},rope,Fabric);
        }
        V p{0,.026f,6.82f};
        for(int j=0;j<16;j++){
            float t=j*pi/8;
            poly(p+radial(t-.17f,.24f),p+radial(t,j%2?.64f:1.12f),p+radial(t+.17f,.24f),p,
                 j%2?walnut:rope,Fabric);
        }
        // Stove and pipe.
        solid({-3.72f,.63f,4.56f},{1.05f,1.2f,1.12f},iron,Alloy);
        cyl({-3.72f,1.15f,4.56f},2.99f,.17f,tar);
        box({-3.72f,.68f,5.14f},{.86f,.72f,.09f},tar,Alloy);
        set(Hearth);box({-3.72f,.64f,5.2f},{.7f,.49f,.04f},0xff8034,Lit);set(Island);
        for(int j=-3;j<=3;j++)box({-3.72f+.094f*j,.64f,5.23f},{.03f,.55f,.035f},tar,Alloy);
        w.lights.push_back({{-3.72f,.74f,5.39f},4.3f,2});
        w.targets.push_back({Stove,{-3.72f,1,5.15f},.59f});
        lamp({-2.1f,2.04f,9.51f},4.3f);
        for(int i=0;i<4;i++){
            int n=9+i%2;
            for(int j=0;j<n;j++){
                float h=randf(.31f,.56f);
                box({4.47f,.39f+i*.65f+h/2,5.91f+j*.14f},{.42f,h,.134f},shade(i%2?teal:walnut,randf(.6f,1.5f)));
            }
            box({4.54f,.35f+i*.65f,6.5f},{.79f,.08f,1.71f},oak);
        }
        solid({4.76f,1.51f,6.5f},{.25f,3,1.8f},walnut);
        set(Shelf);
        box({-4.98f,1.44f,6.8f},{.18f,2.88f,2.32f},walnut);
        for(float z:{5.7f,7.9f})box({-4.71f,1.44f,z},{.56f,2.88f,.127f},oak);
        for(int i=0;i<5;i++){
            float y=.14f+.65f*i;
            box({-4.72f,y,6.8f},{.59f,.117f,2.27f},oak);
            if(i==4)break;
            for(int j=0;j<14;j++){
                if((i==1&&j>7)||(i==3&&j<5))continue;
                bool red=i==2&&j==6;
                const float h=red?.51f:randf(.31f,.53f);
                V b{-4.69f+(red?.18f:0),y+.063f+h*.5f,5.86f+.144f*j};
                box(b,{.37f,h,.134f},red?0xd22d1c:shade(randf()<.5f?teal:walnut,randf(.58f,1.37f)),Fabric);
                for(int s:{-1,1})box(b+V{.187f,s*h*.29f,0},{.009f,.025f,.127f},red?warm:brass,red?Lit:Alloy);
            }
        }
        set(Island);
        w.targets.push_back({Book,{-4.32f,1.73f,6.724f},.34f});
        lamp({-4.22f,2.84f,7.63f},3.95f);
    }
    void basement(){
        for(int i=0;i<18;i++)box({-5.12f-i*.24f,-.17f-.15f*i,6.8f},{.24f,.21f,2.17f},slate,Stone);
        for(int s:{-1,1}){
            box({-7.2f,-.17f,6.8f+s*1.17f},{4.4f,5.72f,.18f},slate,Stone);
            box({-11.26f,-1,6.8f+s*2.f},{4.02f,3.7f,.22f},slate,Stone);
            for(int j=0;j<4;j++){
                V p{-5.56f,-.9f+.22f*j,6.8f+s*1.04f};
                tube(p,p+V{-3.75f,-1.84f,0},.081f,shade(brass,.53f));
            }
        }
        box({-7.23f,2.8f,6.8f},{4.5f,.3f,2.5f},walnut);
        box({-11.24f,.74f,6.8f},{4.33f,.25f,4.22f},tar,Stone);
        box({-11.26f,-2.87f,6.8f},{4.04f,.34f,4},slate,Stone);
        box({-13.3f,-1,6.8f},{.27f,3.7f,4.1f},slate,Stone);
        lamp({-7.84f,.22f,7.5f},4.3f);
        lamp({-11.7f,-.16f,5.74f},4.65f);
        // A cast iron switchboard with one cartridge socket and three knife switches.
        box({-13,-1.43f,6.8f},{.59f,2.48f,2.92f},iron,Alloy);
        box({-12.695f,-1.39f,6.8f},{.056f,2.12f,2.54f},0x25403e,Alloy);
        for(float z:{5.72f,7.88f})tube({-12.86f,-.34f,z},{-12.86f,.66f,z},.111f,brass);
        for(int j=0;j<3;j++){
            const float z=6.8f+(j-1)*.72f;
            V p{-12.54f,-1.56f,z};
            box(p+V{-.09f,0,0},{.139f,.78f,.51f},tar,Alloy);
            for(int s:{-1,1})box(p+V{.002f,s*.295f,0},{.12f,.06f,.29f},brass,Alloy);
            tube(p,p+V{.118f,0,0},.16f,brass);
            // Facing west, port is south (+Z).
            set(Part(SwitchC-j),p);
            box(p+V{.19f,0,0},{.38f,.086f,.078f},brass,Alloy);
            box(p+V{.38f,0,0},{.127f,.15f,.36f},brick,Alloy);set(Island);
            w.targets.push_back({Action(Right-j),p+V{.15f,0,0},.317f});
        }
        for(float z:{6.48f,7.12f})box({-12.55f,-.706f,z},{.26f,.31f,.131f},brass,Alloy);
        set(Cartridge);
        tube({-12.48f,-.71f,6.51f},{-12.48f,-.71f,7.09f},.084f,cream);
        set(Island);
        w.targets.push_back({Insert,{-12.52f,-.71f,6.8f},.45f});
        w.lights.push_back({{-11.2f,-.31f,7.4f},5,1});
    }
    void tower(){
        constexpr int seg=48;
        for(int i=0;i<seg;i++){
            float t=(i+.5f)*2*pi/seg;
            for(int j=0;j<15;j++){
                if(j<5&&std::sin(t)>.8f)continue;
                if(j>=9&&j<13&&(i%12==5||i%12==6))continue;
                float r=4.48f-j*.012f;
                box(radial(t,r)+up*(.31f+j*.62f),{.49f,.616f,r*.138f},shade(j>=10&&j<=12?brick:cream,randf(.78f,1.05f)),Stone,t);
            }
            if(i%2==0){
                V p=radial(t,4.98f)+up*9.16f;
                cyl(p,1.16f,.041f,tar);
                tube(p-up*.17f,p-up*1.43f-radial(t,.6f),.082f,tar);
            }
            if(i%3==0)cyl(radial(t,4.04f)+up*9.03f,3.47f,.073f,tar);
        }
        for(float h:{5.86f,8.19f,8.84f})hoop({0,h,0},h<6?4.65f:4.58f,.091f,tar);
        for(float h:{9.38f,9.88f,10.31f})hoop({0,h,0},4.98f,.036f,iron);
        cyl({0,-.35f,0},.345f,4.56f,slate,Stone,48);
        for(int floor=0;floor<2;floor++){
            float base=floor*level;
            float h=base+level;
            cyl({0,h-.187f,0},.18f,2.25f,oak,Plank,48);
            // A 270 degree climb leaves a quarter turn for the landing.
            for(int j=0;j<48;j++){
                float a=2*pi*j/48,b=2*pi*(j+1)/48;
                float inner=(j>=18&&j<36)?2.25f:2.21f;
                float outer=floor==1?5.12f:4.28f;
                V q=up*h;
                if(j<18||j>=36){
                    poly(q+radial(a,inner),q+radial(b,inner),q+radial(b,outer),q+radial(a,outer),oak,Plank);
                    q=q-up*.17f;
                    poly(q+radial(a,inner),q+radial(a,outer),q+radial(b,outer),q+radial(b,inner),walnut,Plank);
                }else if(floor==1){
                    poly(q+radial(a,4.2f),q+radial(b,4.2f),q+radial(b,outer),q+radial(a,outer),iron,Alloy);
                }
            }
            for(int i=0;i<30;i++){
                auto at=[&](float n,float r){return radial(pi/2+n*pi/20,r)+up*(base+n*.15f);};
                float t=pi/2+(i+.5f)*pi/20;
                box(radial(t,3.19f)+up*(base+(i+.5f)*.15f-.067f),{1.95f,.131f,.587f},shade(oak,randf(.8f,1.22f)),Plank,t);
                box(at(float(i),3.18f)+up*.075f,{1.87f,.019f,.039f},brass,Alloy,t);
                cyl(at(float(i),2.238f),1.032f,.032f,iron,Alloy,7);
                tube(at(float(i),2.238f)+up,at(float(i+1),2.238f)+up,.065f,brass,Alloy,8);
                tube(at(float(i),2.238f),at(float(i+1),2.238f),.081f,iron,Alloy,7);
            }
            lamp({-3.68f,base+2.82f,.02f},4.6f);
            lamp({.02f,base+4.37f,-3.74f},4.3f);
        }
        cyl({0,0,0},9.02f,.297f,iron);
        w.obstacles.push_back({{0,4.5f,0},{.285f,4.5f,.285f}});
        for(float h:{.14f,3.88f,4.69f,8.53f})cyl({0,h,0},.127f,.348f,brass);
        lamp({.47f,1.68f,.3f},3.5f);
        for(int i=0;i<4;i++){
            float t=pi/4+i*pi/2;
            V p=radial(t,4.43f)+up*6.82f;
            box(p,{.085f,2.47f,1.21f},0x738c95,Alloy,t);
            box(p-radial(t,.12f),{.45f,2.48f,.078f},walnut,Plank,t);
            box(p-radial(t,.12f),{.45f,.085f,1.24f},walnut,Plank,t);
        }
        // Keeper's berth, locker and bedside lamp.
        solid({-.82f,4.76f,-.41f},{1.05f,.52f,2.02f},walnut);
        box({-.82f,5.09f,-.41f},{1.02f,.17f,2},cream,Fabric);
        box({-.82f,5.23f,-1.07f},{.83f,.16f,.43f},cream,Fabric);
        box({-.83f,5.19f,-.01f},{1.09f,.13f,1.27f},teal,Fabric);
        for(int j=0;j<5;j++)box({-.83f,5.26f,.49f-j*.08f},{1.09f,.013f,.024f},rope,Fabric);
        lamp({.18f,6.28f,.5f},5.4f);
        solid({1.14f,4.61f,1.03f},{1.41f,.22f,.84f},walnut);
        for(int s:{-1,1}){
            box({1.14f,4.88f,1.03f+s*.405f},{1.42f,.48f,.084f},oak);
            box({1.14f+s*.677f,4.87f,1.03f},{.076f,.5f,.83f},oak);
            box({1.14f+s*.446f,4.836f,1.487f},{.12f,.57f,.044f},brass,Alloy);
        }
        box({1.14f,5.014f,1.499f},{.21f,.205f,.05f},brass,Alloy);
        set(Chest,{1.14f,5.14f,.59f});
        box({1.14f,5.25f,1.03f},{1.49f,.237f,.93f},oak);
        for(int s:{-1,1})box({1.14f+s*.446f,5.25f,1.03f},{.13f,.261f,.952f},brass,Alloy);
        set(Fuse);
        tube({.82f,4.97f,1.08f},{1.46f,4.97f,1.08f},.092f,white,Lit);
        for(float x:{.79f,1.43f})tube({x,4.97f,1.08f},{x+.093f,4.97f,1.08f},.105f,brass);
        set(Island);
        w.targets.push_back({OpenChest,{1.14f,5.13f,1.19f},.61f});
        w.targets.push_back({TakeFuse,{1.14f,5.02f,1.08f},.47f});
        // Fog bell.
        tube({-1.82f,2.36f,2.72f},{-1.82f,2.36f,3.33f},.045f,tar);
        cyl({-1.82f,1.84f,3},.49f,.254f,brass,Alloy,15,.126f);
        cyl({-1.82f,1.79f,3},.069f,.301f,brass);
        cyl({-1.82f,1.1f,3},.75f,.025f,rope,Fabric);
        w.targets.push_back({Bell,{-1.82f,1.88f,3},.39f});
        // Lantern gallery and stepped copper cap.
        cyl({0,8.98f,0},.89f,1.13f,iron,Alloy,32,.89f);
        w.obstacles.push_back({{0,10,0},{.93f,1,.93f}});
        for(float y:{9.05f,9.68f,9.88f})hoop(up*y,1.01f,.071f,brass);
        for(float y:{9.12f,9.45f,12.37f,12.53f})hoop(up*y,4.16f,.104f,iron);
        cyl({0,12.5f,0},.19f,4.57f,iron,Alloy,48);
        cyl({0,12.69f,0},2.06f,4.56f,0x7d3726,Alloy,48,.52f);
        cyl({0,14.74f,0},.29f,.52f,brass);cyl({0,14.92f,0},1.73f,.046f,iron);
        for(int i=0;i<8;i++){
            auto flag=[&](int n){return V{n*.259f,16.54f-.053f*n,.27f*std::sin(n*.8f)};};
            poly(flag(i),flag(i+1),flag(i+1)-up*(.79f-.092f*(i+1)),flag(i)-up*(.79f-.092f*i),brick,Fabric);
        }
        for(int i=0;i<16;i++)tube(radial(pi*i/8,4.52f)+up*12.74f,up*14.91f,.049f,tar);
        lamp({.94f,10.76f,1.07f},4.3f);
        w.lights.push_back({{0,11,0},10,1});
        // Ship's wheel on the south side of the lantern.
        V hub{0,10.19f,1.281f};
        for(int j=0;j<24;j++){
            auto pt=[&](int n){return hub+V{.46f*std::cos(n*pi/12),.46f*std::sin(n*pi/12),0};};
            tube(pt(j),pt(j+1),.042f,brass,Alloy,8);
            if(j%3==0)tube(hub,hub+(pt(j)-hub)*1.34f,.031f,oak,Plank,8);
        }
        tube(hub-V{0,0,.53f},hub+V{0,0,.11f},.127f,brass);
        w.targets.push_back({Signal,hub,.73f});
        set(Lantern);
        for(int s:{-1,1})cyl({s*.86f,9.84f,0},2.35f,.067f,brass);
        cyl({0,10.98f,0},1.09f,.9f,brass,Alloy,32,.59f);
        cyl({0,12.07f,0},.34f,.63f,iron);
        for(int i=0;i<8;i++)hoop(up*(10.03f+i*.127f),.809f,.042f,brass,Alloy,24);
        set(Lens);
        cyl({0,9.92f,0},1.11f,.766f,white,Lit,32);
        set(BeaconGlow);
        cyl({0,12.3f,0},.076f,4.04f,warm,Lit,36);
        set(Island);
    }
};
}
World::World(){
    Builder b(*this);b.sea();b.quay();b.cottage();b.desk();b.basement();b.tower();
}
}
