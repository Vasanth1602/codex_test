#pragma once
#include "Cove.h"
namespace cove {
void buildDistrict(World& world);
namespace geometry {
using Ink=uint32_t;
constexpr Ink oak=0x875236,walnut=0x4b2c20,tar=0x202528,iron=0x354146,teal=0x326062,
    brass=0xe2a453,rope=0xc29b68,cream=0xe6dbbd,brick=0x9c3428,slate=0x47505a,
    warm=0xffc36b,white=0xfff5d2;
inline Ink shade(Ink c,float k){
    Ink out=0;
    for(int n=0;n<24;n+=8)out|=Ink(bound(float((c>>n)&255)*k,0,255))<<n;
    return out;
}
struct Geometry {
    World& w;
    Part part=Island;
    uint32_t seed=429;
    explicit Geometry(World& world):w(world){}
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
};
}
}
