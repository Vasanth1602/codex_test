#include "Cove.h"
#include "Checkpoint.h"
#include <algorithm>
#include <sstream>

namespace cove {
V Game::eye()const{
    if(aiming)return V{0,11.36f,0}+front(spin)*1.44f;
    return pos+up*(1.63f+bob);
}
V Game::beamDirection()const{
    return front(spin)*std::cos(elevation)+up*std::sin(elevation);
}
V Game::direction()const{
    if(aiming)return beamDirection();
    return front(yaw)*std::cos(pitch)+up*std::sin(pitch);
}
Pose Game::pose(Part p)const{
    if(p>=Offshore)return districtPose(p);
    Pose a;
    switch(p){
        case Entrance:a.yaw=-door*1.55f;break;
        case Drawer:case Key:a.shift={0,0,drawer*.55f};a.visible=p==Drawer||!key;break;
        case Chest:a.tilt=-lid*1.42f;break;
        case Fuse:a.visible=!fuse;break;
        case Shelf:a.shift={0,0,-2.35f*shelf};break;
        case Cartridge:a.visible=inserted;break;
        case SwitchA:case SwitchB:case SwitchC:{
            const int rank=p==SwitchA?2:p==SwitchB?3:1;
            a.tilt=breakers>=rank?.7f:-.7f;
            break;
        }
        case Lantern:case Lens:a.yaw=spin;a.visible=p==Lantern||powered();break;
        case Rescue:a.visible=active(3);break;
        case Hearth:a.visible=fire;break;
        case BeaconGlow:a.visible=powered();break;
        default:break;
    }
    return a;
}
bool Game::active(int k)const{
    if(k==6)return true;
    if(k==4)return docked();
    if(k==5)return voyage.memorial;
    if(k==3&&docked())return false;
    return k==0||(k==1&&powered())||(k==2&&fire)||(k==3&&saved&&(ending<3.5f||std::fmod(8-ending,1.5f)<.73f));
}
float Game::lightning()const{
    const float t=std::fmod(time+9.f,26.f);
    return bound(1.f-std::abs(t-20.f)*6.f,0,1)+bound(.64f-std::abs(t-20.38f)*5.f,0,1);
}
const char* Game::place()const{
    switch(areaAt(pos.x,pos.z)){
        case Area::Quay:return "CLIFFSIDE PATH";
        case Area::Beach:return "LIGHTHOUSE SHORE";
        case Area::Town:return pos.z<38?"COVE HARBOUR":"COASTAL VILLAGE";
        case Area::Deck:return "THE MARLIN";
        case Area::Cabin:return "NAVIGATOR'S CABIN";
        case Area::Belfry:return "CLOCKTOWER   /   BELL CHAMBER";
        case Area::Passage:return "UNDERGROUND TUNNEL";
        case Area::Stacks:return "FLOODED STACKS";
        case Area::Vault:return "SECRET VAULT";
        case Area::Glass:return "SALT GLASSHOUSE";
        case Area::Stars:return "TIDE OBSERVATORY";
        default:break;
    }
    if(aiming||pos.y>8.96f)return "LANTERN ROOM";
    if(pos.y>=4.48f)return "KEEPER'S QUARTERS";
    if(pos.x<-5)return "DYNAMO CELLAR";
    if(pos.z>10)return "SUNDIAL PIER";
    return pos.z>3.55f?"CHART ROOM":"TOWER STAIR";
}
const char* Game::objective()const{
    if(saved||pos.z>=24.4f)return districtGoal();
    if(aiming)return "Hold the beam on the Marlin until she signals.";
    if(powered())return "Climb to the lantern and take the wheel.";
    if(inserted)return read?"Throw the breakers in the order from Ada's log.":"The log on the desk has the start sequence.";
    if(passage)return "Fit the fuse in the dynamo below the study.";
    if(fuse)return "Pull the red volume in the chart room.";
    if(chest)return "Take the porcelain fuse from the trunk.";
    if(key)return "Find Ada's trunk on the first landing.";
    if(pulled)return "Look inside the open drawer.";
    if(opened)return "Search the keeper's desk by the lamp.";
    return "Get inside the lighthouse. The Marlin is adrift.";
}
std::string Game::journal()const{
    if(saved||pos.z>=24.4f)return fieldNotes();
    std::string s=objective();
    s+="\n\nEVIDENCE\n";
    if(!key&&!read)s+="The keeper left the pier lights burning.\n";
    if(read)s+="Ada's log    /    Starboard first. Centre last.\n";
    if(key)s+="Brass key    /    Stamped with a lighthouse.\n";
    if(fuse)s+="Fuse wrapper    /    Pull the red tide tables.\n";
    if(passage)s+="Dynamo    /    Port is left. Starboard is right.\n";
    if(powered())s+="Radio    /    A mast light, north-east of the tower.\n";
    s+="South of the pier    /    Shore, harbour and village.\n";
    return s;
}
const char* Game::prompt()const{
    switch(focus){
        case OpenDoor:return "Push open the oak door";
        case OpenDrawer:return pulled?"Slide drawer shut":"Pull desk drawer";
        case TakeKey:return "Take brass key";
        case Journal:return "Read Ada's log";
        case Radio:return "Tune the wireless";
        case OpenChest:return key?"Unlock the trunk":"Inspect locked trunk";
        case TakeFuse:return "Take spare fuse";
        case Book:return "Pull red tide tables";
        case Insert:return "Fit porcelain fuse";
        case Left:return "Throw port breaker";
        case Middle:return "Throw centre breaker";
        case Right:return "Throw starboard breaker";
        case Signal:return powered()?"Take the signal wheel":"Inspect lamp drive";
        case Stove:return fire?"Close stove damper":"Open stove damper";
        case Bell:return "Ring the fog bell";
        default:return districtPrompt();
    }
}
Action Game::target()const{
    float best=100;
    Action result=None;
    for(const auto& t:world.targets){
        const Action a=t.action;
        if(a>=MapBoard&&!available(a))continue;
        if((a==OpenDoor&&opened)||(a==OpenChest&&chest)||(a==TakeFuse&&(!chest||fuse))||
           (a==TakeKey&&(!pulled||key))||(a==Book&&passage)||(a==Insert&&inserted)||
           (a>=Left&&a<=Right&&powered())||(a==Signal&&saved))continue;
        V v=t.p;
        if(a==TakeKey||a==OpenDrawer)v.z+=drawer*.55f;
        if(a<MapBoard&&((pos.z>10&&v.z<9.95f)||(pos.x>-5&&v.x<-5)))continue;
        if(a<MapBoard&&std::abs(v.y-pos.y)>2.4f)continue;
        const V d=v-eye();
        const float f=dot(d,direction());
        if(f<.01f||len(d)>2.45f+t.radius)continue;
        float error=len(d-direction()*f);
        if(error>t.radius+.055f*f)continue;
        float score=error+.04f*f;
        if(a==TakeKey||a==TakeFuse)score-=.18f;
        if(score<best){result=a;best=score;}
    }
    return result;
}
void Game::tell(const char* txt,Sound sound,float seconds){
    notice=txt;noticeTime=seconds;
    if(sound!=Quiet)sounds.push_back(sound);
}
void Game::act(Action a){
    if(a>=MapBoard){operate(a);return;}
    switch(a){
    case OpenDoor:opened=true;tell("The keeper's lamp is still warm.",Timber);break;
    case OpenDrawer:pulled=!pulled;tell("",Timber);break;
    case TakeKey:key=true;tell("A brass key. The tag reads 'first landing'.",Chime);break;
    case Journal:read=true;tell("Ada's log  /  Fuse in my trunk upstairs. Start the dynamo with starboard first, centre last.",Click,7);break;
    case Radio:tell(saved?"Finn  /  We're clear of the rocks! Ada went below the clocktower. Find her.":powered()?"Finn  /  North-east! Look for our red mast light!":"Finn  /  This is the Marlin. We lost the channel. Keeper, give us a light!",saved?Chime:Knock,7);break;
    case OpenChest:
        if(key){chest=true;tell("The lid swings free.",Timber);}
        else tell("Locked. A desk is scratched into the brass.",Knock);
        break;
    case TakeFuse:fuse=true;tell("A note around the fuse says 'Pull the red tide tables in the chart room.'",Chime,7);break;
    case Book:
        if(!fuse)tell("A loose book. Its hollow spine needs a porcelain cylinder.",Knock);
        else{passage=true;tell("The shelves slide back. A stair leads down.",Timber);}
        break;
    case Insert:inserted=true;tell("The fuse clicks home. Use the starting order from Ada's log.",Chime,6);break;
    case Left:case Middle:case Right:{
        if(!inserted){tell("The fuse holder above the switches is empty.",Knock);break;}
        constexpr Action order[]={Right,Left,Middle};
        if(powered())break;
        if(order[breakers]!=a){breakers=0;tell("The relay trips. Check Ada's log on the desk.",Reset);}
        else if(++breakers==3)tell("The tower is alive. The lantern wheel is two flights up.",Power,6);
        else tell(breakers==1?"One circuit live.":"Two circuits live.",Click,1.35f);
        break;
    }
    case Signal:
        if(!powered())tell("The drive needs power from the cellar.",Knock);
        else{aiming=true;lock=0;tell("Finn  /  We are north-east of you! Look for a red light.",Click,5);}
        break;
    case Bell:tell("Somewhere in the dark, a ship answers.",SignalBell);break;
    case Stove:fire=!fire;tell(fire?"The coals flare.":"The embers fade.",Click);break;
    default:break;
    }
}

// Walkable surfaces overlap vertically. Only take the tread underfoot or one step away.
bool Game::move(float x,float z){
    float y=pos.y;
    bool allowed=false;
    if(z>=24.4f){
        allowed=districtFloor(x,z,y);
    }else if(z>=9.90f){
        allowed=z<=24.5f&&std::abs(x)<(z<=13?5.9f:3.32f);
        if(z<10.42f&&z>9.65f&&(!opened||door<.68f||std::abs(x)>.72f))allowed=false;
        y=0;
    }else if(x<-4.68f&&z>4){
        allowed=shelf>.91f&&x>-12.65f&&std::abs(z-6.8f)<(x<-9.45f?1.65f:.86f);
        y=bound((x+5)*.63f,-2.7f,0);
    }else if(z>=3.54f&&pos.y<.28f){
        allowed=std::abs(x)<=4.68f&&z<9.65f;
        if(z>=9.65f)allowed=std::abs(x)<.72f&&door>.68f;
        if(z<3.9f&&std::abs(x)>1.85f)allowed=false;
        if(opened&&x<-.58f&&z>8.06f)allowed=false;
        y=0;
    }else{
        const float r=std::sqrt(x*x+z*z);
        float t=std::atan2(-x,z);
        if(t<0)t+=2*pi;
        const float arc=pi*1.5f;
        float diff=10.f;
        auto surface=[&](float height){
            const float d=std::abs(height-pos.y);
            if(d<diff&&d<=.275f){y=height;diff=d;allowed=true;}
        };
        if(r<3.93f){
            for(int floor=0;floor<=2;floor++){
                const float h=floor*level;
                if(t>=arc||r<2.04f)surface(h);
                else{
                    if(floor<2&&r>2.43f)surface(h+t/arc*level);
                    if(t>2.35f&&floor==0)surface(h);
                    if(t<2.35f&&floor==2)surface(h);
                }
            }
        }
    }
    if(!allowed||std::abs(y-pos.y)>.28f)return false;
    for(const auto& b:world.obstacles)
        if(std::abs(x-b.p.x)<b.extent.x+.23f&&std::abs(z-b.p.z)<b.extent.z+.23f&&
           y<b.p.y+b.extent.y&&y+1.7f>b.p.y-b.extent.y)return false;
    if(x>1.84f&&x<3.72f&&z<5.66f&&z>3.6f&&y<1)return false;
    if(x< -4.12f&&x> -5&&z>5.43f&&z<8.13f&&shelf<.92f)return false;
    pos={x,y,z};return true;
}
void Game::update(Input i,float dt){
    dt=bound(dt,0,.1f);time+=dt;noticeTime-=dt;sounds.clear();
    if(std::fmod(time+9,26.f)<dt)sounds.push_back(Thunder);
    auto ease=[dt](float& current,bool on){
        current+=bound(float(on)-current,-dt*1.42f,dt*1.42f);
    };
    ease(door,opened);ease(drawer,pulled);ease(lid,chest);ease(shelf,passage);
    voyage.animate(dt);
    flashTime-=dt;
    if(i.book&&!aiming)notes=!notes;
    if(notes)return;
    if(voyage.steering){steer(i);return;}
    if(ending>0)ending-=dt;
    if(aiming){
        if(i.use&&!saved){aiming=false;lock=0;return;}
        if(saved){
            if(ending<=0){
                aiming=false;
                tell("The Marlin has docked. Walk south along the pier to the harbour.",Chime,7);
            }
            return;
        }
        spin+=i.strafe*dt*.57f+i.turn*.55f;
        elevation=bound(elevation+i.walk*dt*.18f+i.look*.4f,-.39f,.14f);
        spin=bound(spin,-1.55f,1.55f);
        lock=bound(lock+(std::abs(spin-shipBearing)<.061f&&std::abs(elevation+.129f)<.037f?dt:-dt*2),0,2);
        if(lock>=2){
            saved=true;ending=8;
            tell("Three flashes. The Marlin is clear. Finn's voice returns on the wireless.",Horn,8);
        }
        return;
    }
    if(i.flash){torch=!torch;sounds.push_back(Click);}
    yaw+=i.turn;
    pitch=bound(pitch+i.look,-1.49f,1.43f);
    V delta=unit(front(yaw)*i.walk+radial(yaw)*i.strafe)*(dt*(i.run?4.2f:2.35f));
    const V prev=pos;
    const int ticks=1+int(len(delta)/.035f);
    delta=delta*(1.f/ticks);
    for(int n=0;n<ticks;n++){
        if(!move(pos.x+delta.x,pos.z+delta.z)){
            move(pos.x+delta.x,pos.z);
            move(pos.x,pos.z+delta.z);
        }
    }
    float distance=len(pos-prev);
    walkPhase+=distance*4.25f;
    if(int(walkPhase/pi)>steps){steps=int(walkPhase/pi);sounds.push_back(Step);}
    bob+=(distance>.0001f?.029f*std::sin(walkPhase*2)-bob:-bob)*bound(dt*14,0,1);
    focus=target();
    if(i.use){act(focus);focus=target();}
    if(pos.z>=24.4f&&prev.z<24.4f)tell("Village ahead. East to the clocktower, west to the Marlin. Tab opens your journal.",Quiet,6);
}
std::string Game::checkpoint()const{
    // Save milestones, never an in-between animation, camera position or a trapped player.
    return std::string("COVE3 ")+char('0'+int(opened))+char('0'+int(read))+char('0'+int(key))+
        char('0'+int(chest))+char('0'+int(fuse))+char('0'+int(passage))+char('0'+int(inserted))+
        char('0'+breakers)+char('0'+int(saved))+voyage.encode();
}
void Game::startHarbour(){
    if(hasProgress())return;
    // Same prerequisites as an imported, completed lighthouse save.
    restore("COVE2 111111131");
    tell("Finn  /  We made the harbour. Wind the gangplank down and come aboard.",Horn,7);
}
bool Game::hasProgress()const{
    return opened||voyage.encode()!=Voyage{}.encode();
}
bool Game::restore(const std::string& data){
    const bool legacy=data.substr(0,6)=="COVE2 ";
    if(legacy ? data.size()!=15 : (data.size()!=saveLength || data.substr(0,6)!="COVE3 "))return false;
    const std::string s=data.substr(6,9);
    for(size_t n=0;n<s.size();n++)if(s[n]<'0'||s[n]>(n==7?'3':'1'))return false;
    if((s[0]=='0'&&(s[1]=='1'||s[2]=='1'))||(s[8]=='1'&&s[7]!='3'))return false;
    for(int n=3;n<=7;n++)if(s[n]>'0'&&s[n-1]=='0')return false;
    Voyage restored;
    if(!legacy&&!restored.decode(data.substr(15),s[8]=='1'))return false;
    voyage=restored;
    opened=s[0]=='1';read=s[1]=='1';key=s[2]=='1';chest=s[3]=='1';fuse=s[4]=='1';
    passage=s[5]=='1';inserted=s[6]=='1';breakers=s[7]-'0';saved=s[8]=='1';
    door=opened;lid=chest;shelf=passage;
    if(opened){pos={0,0,8};pitch=-.07f;yaw=.1f;}
    if(saved){
        spin=shipBearing;elevation=-.129f;
        pos={0,0,35.95f};yaw=voyage.cog?1.56f:-1.56f;pitch=0;
        if(voyage.gate&&!voyage.log){pos={20,0,39};yaw=pi;pitch=-.26f;}
    }
    return true;
}
}
