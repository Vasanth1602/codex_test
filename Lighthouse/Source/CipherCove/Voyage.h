#pragma once
#include <string>

namespace cove {
// Partial mechanisms live alongside the player's finds. Animation offsets are derived.
struct Voyage {
    int shore=0,bridge=0,line=0,locker=0,hook=0,course=0,helm=0,cog=0;
    int drive=0,notes=0,tideKey=0,gate=0,pipe=0,plate=0,pressure=0;
    int drained=0,seals=0,log=0;
    int water[3]={},swallow=0,heading[3]={0,0,3},telegram=0,memorial=0;
    int direction=0;
    int score=0,pendulum=0,mark=0,globe=0,cage=0,lilies=0,window=0,tide=0,moon=0,star=0;
    bool steering=false;
    float bridgeAngle=0,lid=0,grate=0,keyDrop=0,gateLift=0,sluice=0,flood=0,vault=0;
    float swing[3]={},levels[3]={},azimuth=0,helmAngle=0,pressureAngle=0;
    Voyage();
    void animate(float dt);
    std::string encode()const;
    bool decode(const std::string& data,bool rescued);
};
enum class Area { Light, Quay, Beach, Town, Deck, Cabin, Belfry, Passage, Stacks, Vault, Glass, Stars, Void };
Area areaAt(float x,float z);
bool sheltered(float x,float z);
}
