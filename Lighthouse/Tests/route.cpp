// A complete walk using only movement and camera input, including sight tests and both stair descents.
#include "Cove.h"
#include <cstdlib>
#include <iostream>
using namespace cove;
World world;
Game game(world);
void require(bool pass,const char* message){
    if(!pass){
        auto p=game.pos;
        std::cerr<<message<<" at "<<p.x<<" "<<p.y<<" "<<p.z<<", focus "<<game.prompt()<<"\n";
        std::exit(1);
    }
}
void waitFor(float seconds){for(int i=0;i<seconds*60;i++)game.update({},1/60.f);}
void go(float x,float z){
    for(int i=0;i<1600;i++){
        V d={x-game.pos.x,0,z-game.pos.z};
        if(len(d)<.035f)return;
        Input in;in.walk=1;in.turn=std::atan2(d.x,-d.z)-game.yaw;game.update(in,1/60.f);
    }
    std::cerr<<"Could not reach "<<x<<" "<<z<<"\n";require(false,"Path blocked");
}
void use(Action a){
    for(const auto& t:world.targets)if(t.action==a){
        V d=t.p-game.eye();
        if(a==TakeKey)d.z+=.55f;
        Input in;in.turn=std::atan2(d.x,-d.z)-game.yaw;in.look=std::asin(unit(d).y)-game.pitch;
        game.update(in,1/60.f);
        if(game.focus!=a)std::cerr<<"Expected "<<a<<", got "<<game.focus<<"\n";
        require(game.focus==a,"Interaction blocked");
        in={};in.use=true;game.update(in,1/60.f);waitFor(.8f);
        return;
    }
    require(false,"Missing interaction");
}
void stairs(int from,bool ascend){
    for(int n=0;n<=64;n++){
        V p=radial(pi*.5f+pi*1.5f*(ascend?n:64-n)/64.f,3.08f);
        go(p.x,p.z);
    }
    require(std::abs(game.pos.y-(from+(ascend?1:-1))*level)<.06f,"Wrong landing");
}
int main(){
    require(!game.restore("COVE2 000001001"),"Invalid checkpoint accepted");
    go(0,11.4f);use(OpenDoor);go(0,8);go(2.53f,6.14f);
    use(Journal);use(OpenDrawer);use(TakeKey);
    require(game.key,"Key missing");go(.45f,5.97f);go(.4f,3.1f);
    stairs(0,true);go(2.76f,1.39f);use(OpenChest);use(TakeFuse);require(game.fuse,"Fuse missing");
    go(3.1f,.18f);stairs(1,false);go(0,6.76f);go(-3,6.76f);use(Book);go(-11.1f,6.8f);
    use(Insert);use(Left);require(!game.breakers,"Incorrect switch accepted");
    use(Right);use(Left);
    Game resumed(world);require(resumed.restore(game.checkpoint())&&resumed.breakers==2&&resumed.shelf==1,"Lost progress");
    use(Middle);require(game.powered(),"Generator failed");go(.3f,6.8f);go(.4f,3.1f);
    stairs(0,true);go(2.79f,1.3f);go(2.3f,2.32f);go(.1f,3.07f);stairs(1,true);
    go(2.58f,2.25f);go(0,2.84f);use(Signal);
    require(game.aiming,"No optical control");
    Input in;in.strafe=1;for(int n=0;n<180&&game.spin<shipBearing;n++)game.update(in,1/60.f);
    waitFor(2.1f);require(!game.saved,"Beam is too high for the ship");
    in.strafe=0;in.walk=-1;
    for(int n=0;n<38;n++)game.update(in,1/60.f);
    waitFor(2.15f);require(game.saved,"Ship stranded");
    waitFor(9);go(2.64f,2.39f);go(3,.18f);stairs(2,false);
    go(2.79f,1.3f);go(2.3f,2.32f);go(.1f,3.07f);stairs(1,false);
    go(.42f,6.68f);go(.25f,12);
    std::cout<<"Pier to rescue and back passed. "<<game.checkpoint()<<"\n";
}
