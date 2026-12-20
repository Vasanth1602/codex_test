// A complete walk using only movement and camera input, including sight tests and both stair descents.
#include "Cove.h"
#include <cstdlib>
#include <iostream>
#include <set>
std::set<cove::Action> visited;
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
    visited.insert(a);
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
void resume(){
    Game next(world);
    require(next.restore(game.checkpoint()),"Rejected valid progress");
    require(next.checkpoint()==game.checkpoint(),"Changed progress on load");
    require(next.move(next.pos.x+.012f,next.pos.z),"Spawn inside obstacle");
}
void bearing(int turn){
    Input i;i.strafe=float(turn);game.update(i,.016f);
    waitFor(.4f);i={};i.use=true;game.update(i,.016f);waitFor(.12f);
}
void harbour(){
    Game imported(world);
    require(imported.restore("COVE2 111111131")&&imported.docked(),"Legacy rescue migration");
    Game skip(world);skip.startHarbour();
    require(skip.docked()&&skip.checkpoint()==imported.checkpoint(),"Harbour start");
    float height=0;
    require(!skip.districtFloor(-15,36,height),"Walked across raised gangplank");
    require(!skip.districtFloor(20,41,height),"Walked through locked grille");
    require(!skip.districtFloor(20,49,height),"Walked through closed sluice");
    require(!skip.districtFloor(20,65,height),"Entered locked vault");
    std::string corrupt=skip.checkpoint();
    corrupt[15+3]='1'; // Opened the locker without ever boarding.
    require(!skip.restore(corrupt)&&skip.checkpoint()==imported.checkpoint(),"Invalid progress changed game");
    game.startHarbour();require(game.pos.z<24,"Shortcut clobbered existing save");
    go(.25f,28);go(5.64f,28.84f);use(TidePool);
    go(8.55f,27.43f);use(CliffStar);go(11.34f,27.37f);use(MoonStone);
    use(Tin);require(game.voyage.shore==3,"Missed postcard");
    go(10.39f,29);go(8.8f,34);go(.75f,33.81f);use(MapBoard);
    go(-5.13f,33.9f);use(HarbourCall);
    go(-11.92f,35.94f);use(LowerBridge);waitFor(1);use(GetLine);resume();
    go(-21,36);go(-21,31.45f);go(-22.29f,31.32f);use(OpenLocker);use(GetHook);
    go(-20.08f,31.39f);use(CabinLight);go(-21,30.11f);use(Steer);
    bearing(1);require(game.voyage.helm==0,"Wrong bearing accepted");
    bearing(-1);bearing(-1);bearing(1);resume();bearing(1);bearing(1);
    require(!game.voyage.steering&&game.voyage.helm==4,"Helm jammed");
    waitFor(1);use(FishCog);require(game.voyage.cog&&game.pose(Cog).visible==false,"Cog pickup");
    go(-21,36);go(16.4f,36);resume();
    std::cout<<"Shore, village, harbour, boarding, lantern, helm and grapnel passed.\n";
}
void underground(){
    go(20,36);
    require(game.journal().find("Low   Mid")==std::string::npos,"Unseen music roll in journal");
    go(20,39.94f);use(LiftGate);require(!game.voyage.gate,"Skipped lock");
    go(20,36);go(22.52f,36.84f);use(MountCog);use(ReadSwing);go(16.87f,36.76f);use(ReadScore);
    require(game.journal().find("Low   Mid")!=std::string::npos,"Missing music roll");
    go(17.62f,33.96f);use(RingLow);require(!game.voyage.notes,"Wrong bell accepted");
    go(22.38f,33.88f);use(RingHigh);go(17.62f,33.88f);use(RingLow);
    go(20,33.88f);use(RingMid);go(17.62f,33.88f);use(RingLow);
    go(20,34.03f);use(CatchKey);go(20,39.7f);use(LiftGate);waitFor(1);resume();
    go(20,42.09f);use(ReadWall);go(20,46.63f);use(TurnPipe);waitFor(1);
    go(20,52.29f);go(15.22f,52.29f);use(OpenBox);go(15.26f,55.78f);use(Globe);
    go(15.26f,56.41f);go(24.72f,56.41f);use(Drain);require(!game.voyage.drained,"Wrong pump setting accepted");
    use(SetPump);use(SetPump);use(Drain);waitFor(2);resume();
    require(!game.pose(Flood).visible,"Flood not drained");
    go(20,56.41f);go(20,63.08f);go(23.44f,63.08f);
    use(SealStar);require(!game.voyage.seals,"Wrong seal accepted");
    use(SealWave);require(game.pose(WavePlate).shift.z>0&&game.pose(StarPlate).shift.z==0,"Seal feedback");
    use(SealStar);use(SealBell);waitFor(1.48f);resume();
    go(20,63.08f);go(20,67.08f);use(TakeLog);require(game.voyage.log,"Missing logbook");
    go(20,36);go(2,36);go(-.86f,38.39f);use(Memorial);
    require(game.voyage.memorial==1,"First ending missing");resume();
    std::cout<<"Clock repair, chime, tunnel, pump, seals, vault, return and memorial passed.\n";
}
void sideRooms(){
    go(-7.95f,38.6f);go(-7.95f,46.47f);go(-10,47.35f);use(Birdcage);
    go(-10,50.22f);go(-5.88f,50.22f);use(Lilies);go(-5.23f,50.22f);go(-5.23f,53.16f);go(-8,53.6f);use(Window);
    go(-5.23f,53.45f);go(-5.23f,50.73f);go(-6.54f,50.74f);use(Ivy);use(Ivy);
    require(game.pose(IvyLevel).shift.y==game.pose(LilyLevel).shift.y&&game.pose(FernLevel).shift.y==0,"Wrong water levels");
    go(-8,50.74f);use(Lily);use(Lily);resume();
    go(-9.46f,50.74f);use(Fern);go(-8,49.74f);use(PressJournal);
    require(game.voyage.swallow,"Swallow missing");
    go(-6.31f,49.74f);go(-6.36f,46.2f);go(-8,46.2f);go(-8,36.41f);go(6,36.41f);go(6,47.37f);
    use(LookStars);go(4,48.41f);use(TideDial);go(4,51.15f);go(8.52f,51.11f);go(8.52f,49.76f);use(Crescent);
    go(7.99f,52.96f);use(AimWave);go(6,52.96f);
    for(int i=0;i<3;i++)use(AimMoon);
    go(3.96f,52.96f);for(int i=0;i<4;i++)use(AimStar);
    go(8.37f,52.64f);use(Telegraph);require(game.voyage.telegram,"Telegram missing");
    go(8.62f,47.24f);go(6,47.24f);go(6,42.6f);go(3.54f,42.6f);go(3.54f,37.13f);
    require(game.voyage.memorial==1,"Ending changed before returning to memorial");resume();
    go(-.86f,38.39f);use(Memorial);resume();
    require(game.voyage.memorial==2,"Missing second ending milestone");
    require(game.notice.find("Two keepers")!=std::string::npos,"Hidden ending missing");
    std::cout<<"Glasshouse, observatory, linked evidence and second ending passed.\n";
}
int main(){
    require(!game.restore("COVE2 000001001"),"Invalid checkpoint accepted");
    require(!game.restore("COVE3 0000000001111111111111111111111111111"),"Invalid voyage accepted");
    require(!game.districtFloor(-15,36,game.bob),"Crossed to a missing ship");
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
    std::cout<<"Pier to rescue and back passed.\n";
    harbour();underground();sideRooms();
    for(int i=MapBoard;i<=Memorial;i++)require(visited.count(Action(i)),"Untested action");
    std::cout<<"All "<<(Memorial-MapBoard+1)<<" extra interactions covered.\n";
}
