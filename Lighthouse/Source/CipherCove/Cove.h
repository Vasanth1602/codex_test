#pragma once

#include "Voyage.h"
#include <array>
#include <cstdint>
#include <cmath>
#include <string>
#include <vector>

// Metres. The pier runs north (-Z), Y is up. Shared by both renderers.
namespace cove {
constexpr float pi=3.14159265f, level=4.5f;
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float k)const{return {x*k,y*k,z*k};}
};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V a){return std::sqrt(dot(a,a));}
inline V unit(V a){return a*(1.f/(.000001f+len(a)));}
inline V radial(float t,float r=1){return {r*std::cos(t),0,r*std::sin(t)};}
inline V rotate(V a,float t){return {a.x*std::cos(t)-a.z*std::sin(t),a.y,a.x*std::sin(t)+a.z*std::cos(t)};}
inline V front(float t){return {std::sin(t),0,-std::cos(t)};}
inline float bound(float x,float a,float b){return x<a?a:x>b?b:x;}
constexpr V up{0,1,0};
enum Part { Island, Entrance, Drawer, Key, Chest, Fuse, Shelf, Cartridge, SwitchA, SwitchB, SwitchC,
            Lantern, Lens, Rescue, Hearth, BeaconGlow, Sea, Sky,
            Offshore, Village, Shore, CacheLid, Winch, Gangway, LineCoil, Vessel, LockerLid,
            Hook, HelmWheel, Grating, Cog, Tower, Drive, PendulumArm, Bass, Tenor, Treble, TideKey,
            Grille, Tunnel, PipeWheel, Sluice, Archive, Flood, LockBox, PumpWheel, PumpLever, StarPlate, BellPlate, WavePlate, VaultDoor,
            Ledger, Garden, IvyLevel, LilyLevel, FernLevel, Bird, Dome, Telescope, WaveHand,
            MoonHand, StarHand, Message, Dawn, PartCount };
enum Finish { Plank, Stone, Alloy, Fabric, Lit, Waves, Clouds };
struct Vertex { V p,n; float u,v; uint32_t rgb; Finish surface; };
struct Batch { std::vector<Vertex> vertices; V pivot; };
struct Light { V p; float reach; int kind=0; };
struct Box { V p,extent; };
enum Action { None, OpenDoor, OpenDrawer, TakeKey, Journal, Radio, OpenChest, TakeFuse, Book,
              Insert, Left, Middle, Right, Signal, Stove, Bell,
              MapBoard, HarbourCall, TidePool, CliffStar, MoonStone, Tin,
              LowerBridge, GetLine, OpenLocker, GetHook, CabinLight, Steer, FishCog,
              MountCog, ReadScore, ReadSwing, RingLow, RingMid, RingHigh, CatchKey, LiftGate,
              TurnPipe, ReadWall, OpenBox, Globe, SetPump, Drain, SealStar, SealBell, SealWave, TakeLog,
              Birdcage, Lilies, Window, Ivy, Lily, Fern, PressJournal,
              TideDial, Crescent, LookStars, AimWave, AimMoon, AimStar, Telegraph, Memorial };
struct Target {Action action; V p; float radius;};
struct World {
    std::array<Batch,PartCount> batches;
    std::vector<Light> lights;
    std::vector<Box> obstacles;
    std::vector<Target> targets;
    World();
};
struct Pose {V shift{}; float yaw=0,tilt=0; bool visible=true;float roll=0;};
struct Input {
    float walk=0,strafe=0,turn=0,look=0;
    bool run=false,use=false,flash=false,book=false;
};
enum Sound { Quiet, Step, Timber, Chime, Knock, Reset, Power, Horn, Click, Thunder, SignalBell, LowNote, MidNote, HighNote, PumpSound, SoundCount };
inline constexpr const char* soundFiles[]={"rain","step","timber","chime","knock","trip","power","horn","click","thunder","bell","low","mid","high","pump"};
struct Game {
    const World& world;
    V pos{2.7f,0,22};
    float yaw=-.19f,pitch=.135f,time=0,walkPhase=0,bob=0;
    float door=0,drawer=0,lid=0,shelf=0,spin=-.74f,elevation=-.016f,lock=0,ending=0,noticeTime=0,flashTime=0;
    bool torch=false,opened=false,pulled=false,key=false,read=false,chest=false,fuse=false,passage=false;
    bool inserted=false,aiming=false,saved=false,fire=true,notes=false;
    int breakers=0,steps=0;
    Voyage voyage;
    Action focus=None;
    std::string notice;
    std::vector<Sound> sounds;
    explicit Game(const World& w):world(w){}
    void update(Input i,float dt);
    bool docked()const{return saved&&!aiming;}
    bool available(Action a)const;
    Pose districtPose(Part part)const;
    void operate(Action a);
    void steer(Input input);
    std::string helmHint()const;
    bool districtFloor(float x,float z,float& height)const;
    const char* districtGoal()const;
    const char* districtPrompt()const;
    std::string fieldNotes()const;
    bool hasProgress()const;
    void startHarbour();
    void act(Action a);
    V eye()const;
    V direction()const;
    Pose pose(Part p)const;
    Action target()const;
    bool move(float x,float z);
    bool powered()const{return breakers==3;}
    float lightning()const;
    V beamDirection()const;
    bool active(int k)const;
    const char* place()const;
    const char* prompt()const;
    const char* objective()const;
    std::string journal()const;
    void tell(const char* txt,Sound sound,float seconds=4);
    std::string checkpoint()const;
    bool restore(const std::string& data);
};
constexpr V ship{43,-.65f,-58};
constexpr float shipBearing=.638f;
}
