#include "Voyage.h"
#include "Cove.h"
#include <algorithm>
#include <sstream>

namespace cove {
namespace {
bool inside(float x,float z,float x0,float x1,float z0,float z1){
    return x>=x0&&x<=x1&&z>=z0&&z<=z1;
}
const char* const bearings[]={"N","NE","E","SE","S","SW","W","NW"};
const char* const cardinal[]={"North","East","South","West"};
}

// The two islands share one coordinate system. Leave 25 cm around walls and rails.
Area areaAt(float x,float z){
    using A=Area;
    if(z<24.4f)return A::Light;
    if(inside(x,z,-3.32f,3.32f,24,31.4f))return A::Quay;
    if(inside(x,z,3.32f,13.65f,24.65f,31.34f))return A::Beach;
    if(inside(x,z,-13.76f,14.72f,31.3f,44.68f))return A::Town;
    if(inside(x,z,-17.5f,-13.75f,35,37))return A::Deck;
    if(inside(x,z,-24.65f,-17.35f,34.32f,44.3f))return A::Deck;
    if(inside(x,z,-21.9f,-20.1f,33.6f,34.34f)||inside(x,z,-24.35f,-17.65f,26.36f,33.7f))return A::Cabin;
    if(inside(x,z,14.7f,15.4f,35,37)||inside(x,z,15.36f,24.64f,31.35f,40.67f))return A::Belfry;
    if(inside(x,z,18.96f,21.04f,40.65f,50.44f))return A::Passage;
    if(inside(x,z,13.36f,26.64f,50.34f,63.65f))return A::Stacks;
    if(inside(x,z,18.91f,21.09f,63.62f,64.37f)||inside(x,z,16.37f,23.63f,64.32f,70.64f))return A::Vault;
    if(inside(x,z,-9,-7,44.66f,45.5f)||inside(x,z,-12.64f,-3.36f,45.38f,54.65f))return A::Glass;
    if(inside(x,z,5,7,44.66f,45.5f)||inside(x,z,1.36f,10.64f,45.38f,54.65f))return A::Stars;
    return A::Void;
}
bool sheltered(float x,float z){
    return inside(x,z,-24.9f,-17.1f,26,34)||inside(x,z,15,25,31,41)||
        inside(x,z,13,27,41,71)||inside(x,z,-13,11,45,55);
}
bool Game::districtFloor(float x,float z,float& y)const{
    const Area area=areaAt(x,z);
    if(area==Area::Void)return false;
    if((area==Area::Deck||area==Area::Cabin)&&(!docked()||voyage.bridgeAngle<.97f))return false;
    if(area==Area::Passage&&((z<41.4f&&voyage.gateLift<.94f)||(z>48.6f&&voyage.sluice<.94f)))return false;
    if(area==Area::Vault&&voyage.vault<.94f)return false;
    y=0;
    if(area==Area::Passage)y=-bound((z-41)*.6f,0,4.2f);
    if(area==Area::Stacks||area==Area::Vault)y=-4.2f;
    return true;
}
Voyage::Voyage():azimuth(heading[2]*pi/4){}
void Voyage::animate(float dt){
    auto chase=[dt](float& angle,float goal,float speed){
        angle+=bound(goal-angle,-speed*dt,speed*dt);
    };
    chase(bridgeAngle,float(bridge),.62f);
    chase(lid,float(locker),1.38f);
    chase(grate,float(helm==4),1.f);
    chase(keyDrop,float(notes==4),1.1f);
    chase(gateLift,float(gate),.81f);
    chase(sluice,float(pipe),.81f);
    chase(flood,float(drained),.43f);
    chase(vault,float(seals==3),.55f);
    for(float& t:swing)t=std::max(0.f,t-dt);
    for(int i=0;i<3;i++)chase(levels[i],float(water[i]),5.f);
    chase(pressureAngle,pressureAngle+std::remainder(float(pressure)*pi/3-pressureAngle,2*pi),4.f);
    chase(helmAngle,helmAngle+std::remainder(float(direction)*pi/2-helmAngle,2*pi),6.f);
    chase(azimuth,azimuth+std::remainder(float(heading[2])*pi/4-azimuth,2*pi),3.f);
}
Pose Game::districtPose(Part part)const{
    const Voyage& v=voyage;
    Pose a;
    if(part>=Vessel&&part<=Cog&&!docked()){a.visible=false;return a;}
    switch(part){
        case Offshore:a.visible=!docked();break;
        case CacheLid:a.tilt=v.shore==3?-1.4f:0;break;
        case Winch:a.roll=-v.bridgeAngle*pi*4;break;
        case Gangway:a.roll=-(1-v.bridgeAngle)*1.42f;break;
        case LineCoil:a.visible=!v.line;break;
        case LockerLid:a.tilt=-v.lid*1.43f;break;
        case Hook:a.visible=!v.hook;break;
        case HelmWheel:a.roll=-v.helmAngle;break;
        case Grating:a.shift={-v.grate*1.32f,0,0};break;
        case Cog:a.visible=!v.cog;break;
        case Drive:a.visible=v.drive;a.roll=-time*.48f;break;
        case PendulumArm:a.roll=v.drive?.36f*std::sin(3*time):0;break;
        case Bass:case Tenor:case Treble:{
            float t=v.swing[part-Bass];a.roll=.4f*t*std::sin(t*13);break;
        }
        case TideKey:a.visible=!v.tideKey;a.shift.y=2.7f*(1-v.keyDrop);break;
        case Grille:a.shift.y=3.14f*v.gateLift;break;
        case PipeWheel:a.roll=pi*2*v.sluice;break;
        case Sluice:a.shift.y=2.81f*v.sluice;break;
        case LockBox:a.tilt=1.36f*v.plate;break;
        case PumpWheel:a.roll=v.pressureAngle;break;
        case PumpLever:a.shift.y=-.6f*std::min(v.flood*6,1.f);break;
        case WavePlate:case StarPlate:case BellPlate:{
            int step=part==WavePlate?1:part==StarPlate?2:3;
            a.shift.z=v.seals>=step?.114f:0;break;
        }
        case Flood:a.shift.y=-.92f*v.flood;a.visible=v.flood<1.f;break;
        case VaultDoor:a.shift.x=3.28f*v.vault;break;
        case Ledger:a.visible=!v.log;break;
        case IvyLevel:case LilyLevel:case FernLevel:a.shift.y=v.levels[part-IvyLevel]*.114f;break;
        case Bird:a.visible=!v.swallow;break;
        case Telescope:a.yaw=v.azimuth;break;
        case WaveHand:case MoonHand:case StarHand:a.roll=part==StarHand?v.azimuth:v.heading[part-WaveHand]*pi/4;break;
        case Message:a.visible=!v.telegram;break;
        case Dawn:a.visible=v.memorial;break;
        default:break;
    }
    return a;
}
bool Game::available(Action a)const{
    const Voyage& v=voyage;
    const Area area=areaAt(pos.x,pos.z);
    if(a>=OpenLocker&&a<=FishCog)return area==Area::Cabin&&docked()&&
        !(a==OpenLocker&&v.locker)&&!(a==GetHook&&(v.lid<.95f||v.hook))&&!(a==FishCog&&v.cog);
    if(a>=MountCog&&a<=LiftGate)return area==Area::Belfry&&
        !(a==CatchKey&&(v.keyDrop<.95f||v.tideKey))&&!(a==LiftGate&&v.gate);
    if(a>=TurnPipe&&a<=ReadWall)return area==Area::Passage;
    if(a>=OpenBox&&a<=SealWave)return area==Area::Stacks&&!(a==OpenBox&&v.plate)&&!(a==Drain&&v.drained);
    if(a==TakeLog)return area==Area::Vault&&!v.log;
    if(a>=Birdcage&&a<=PressJournal)return area==Area::Glass;
    if(a>=TideDial&&a<=Telegraph)return area==Area::Stars;
    if(a>=TidePool&&a<=Tin)return area==Area::Beach;
    if(a==GetLine&&v.line)return false;
    return area==Area::Town;
}
const char* Game::districtPrompt()const{
    switch(focus){
        case MapBoard:return "Read the village chart";
        case HarbourCall:return "Sound the harbour horn";
        case TidePool:return "Touch the wave in the tide pool";
        case CliffStar:return "Trace the bronze star";
        case MoonStone:return "Turn the moonstone";
        case Tin:return "Inspect the keeper's tin";
        case LowerBridge:return voyage.bridge?"Check the mooring":"Wind down the gangplank";
        case GetLine:return "Uncoil the sea line";
        case OpenLocker:return "Lift the sea chest lid";
        case GetHook:return "Take the iron hook";
        case CabinLight:return "Read the lantern glass";
        case Steer:return "Take the helm";
        case FishCog:return "Reach through the grate";
        case MountCog:return voyage.drive?"Inspect the movement":"Fit the missing cog";
        case ReadScore:return "Read the music roll";
        case ReadSwing:return "Follow the pendulum";
        case RingLow:return "Ring the low bell";
        case RingMid:return "Ring the middle bell";
        case RingHigh:return "Ring the high bell";
        case CatchKey:return "Take the tide key";
        case LiftGate:return "Unlock the tunnel grille";
        case TurnPipe:return "Spin the sluice wheel";
        case ReadWall:return "Trace the flood mark";
        case OpenBox:return "Unlock the seal box";
        case Globe:return "Read the globe";
        case SetPump:return "Turn the pressure wheel";
        case Drain:return "Pull the pump handle";
        case SealStar:return "Press the star";
        case SealBell:return "Press the bell";
        case SealWave:return "Press the wave";
        case TakeLog:return "Recover Ada's logbook";
        case Birdcage:return "Examine the ivy cage";
        case Lilies:return "Inspect the lily pool";
        case Window:return "Study the swallow window";
        case Ivy:return "Water the ivy";
        case Lily:return "Water the lily";
        case Fern:return "Water the fern";
        case PressJournal:return "Open the field journal";
        case TideDial:return "Read the tide dial";
        case Crescent:return "Read the crescent";
        case LookStars:return "Sight the guide star";
        case AimWave:return "Turn the wave pointer";
        case AimMoon:return "Turn the moon pointer";
        case AimStar:return "Turn the star pointer";
        case Telegraph:return "Send the bearings";
        case Memorial:return "Read the harbour memorial";
        default:return "";
    }
}
const char* Game::districtGoal()const{
    const auto& v=voyage;
    const auto area=areaAt(pos.x,pos.z);
    if(area==Area::Beach&&v.shore<3)return "The tin holds a keepsake. Trace three marks from sea to sky.";
    if(area==Area::Glass&&!v.swallow)return "Study the cage, lily pool and window. Water the journal's three plants.";
    if(area==Area::Stars&&!v.telegram)return "Each dial turns 45 degrees. Align the wave, moon and star, then use the telegraph.";
    if(!saved)return "The Marlin needs the lighthouse. Follow the long pier north.";
    if(!v.bridge)return "Lower the gangplank with the brass winch on the west quay.";
    if(!v.line)return "Collect the coiled line on the quay beside the gangplank.";
    if(!v.hook)return "Board the Marlin and search the sea chest in the cabin.";
    if(!v.course)return "Read the engraving on the ship's lantern.";
    if(v.helm<4)return "Take the helm. Steer the four bearings from the lantern.";
    if(!v.cog)return "Lower the hooked line through the grate under the wheel.";
    if(!v.drive)return "Cross the harbour. Repair the clock in the eastern tower.";
    if(v.notes<4)return "Use the music roll and pendulum to play the three bells.";
    if(!v.tideKey)return "Pick up the key that fell from the bells.";
    if(!v.gate)return "Use the tide key at the grille behind the bells.";
    if(!v.pipe)return "Descend the tunnel. Open the sluice with the red wheel.";
    if(!v.plate)return "Find the seal box on the west side of the flooded archive.";
    if(!v.drained)return "Use the flood mark to set the pump, then pull its handle.";
    if(v.seals<3)return "Read the globe. Press the three vault seals in rising order.";
    if(!v.log)return "Enter the vault and take the lost logbook.";
    if(v.memorial==2)return "Two keepers. The new log carries the signatures of Ada and Finn.";
    if(v.memorial&&!(v.swallow&&v.telegram))return "Safe at dawn. Find the paper swallow and telegram for another ending.";
    if(!v.swallow||!v.telegram)return "Take the log to the memorial outside Keepers Hall in the square.";
    return "Bring both pieces and the log to the village memorial.";
}
std::string Game::fieldNotes()const{
    const Voyage& v=voyage;
    std::ostringstream out;
    out<<districtGoal()<<"\n\nNORTH    Lighthouse and shore      /      SOUTH    Village square\n"
       <<"WEST    Marlin and glasshouse      /      EAST    Clocktower and observatory\n";
    auto area=areaAt(pos.x,pos.z);
    if(area==Area::Glass){
        out<<"\nEach tap waters a plant and its neighbour. Fern wraps to ivy. Five resets to zero.\n"
           <<"Ivy   "<<v.water[0]<<(v.cage?" / 3":" / ?")<<"          Lily   "<<v.water[1]<<(v.lilies?" / 4":" / ?")
           <<"          Fern   "<<v.water[2]<<(v.window?" / 3":" / ?")<<"\n";
    }else if(area==Area::Stars){
        out<<"\n"<<(v.tide?"Wave    NE     ":"")<<(v.moon?"Moon    Wave + 90 clockwise     ":"")
           <<(v.star?"Star    Opposite moon":"")<<"\nWave    "<<bearings[v.heading[0]]
           <<"          Moon    "<<bearings[v.heading[1]]<<"          Star    "<<bearings[v.heading[2]]<<"\n";
    }else if(area==Area::Belfry){
        out<<"\nMusic roll    /    "<<(v.score?"Low   Mid   Low   High":"Unread")<<"         Notes matched   "<<v.notes<<" / 4\n"
           <<(v.pendulum?"Pendulum    /    Start at the right edge of the roll.\n":"");
    }else if(area==Area::Stacks||area==Area::Passage||area==Area::Vault){
        out<<"\nPump    "<<v.pressure<<" / 5        Seals   "<<v.seals<<" / 3\n"
           <<(v.mark?"Tunnel    /    Wave 2        ":"")<<(v.globe?"Globe    /    Bell 9     Wave 2     Star 7":"")<<"\n";
    }else if(v.course&&!v.cog)out<<"\nLantern    /    West    North    East    South          Bearings    "<<v.helm<<" / 4\n";
    out<<"\nFINDS    "<<(v.line&&v.hook?"Grapnel   ":v.line?"Sea line   ":v.hook?"Hook   ":"")
       <<(v.cog?"Cog   ":"")<<(v.tideKey?"Tide key   ":"")<<(v.plate?"Seal plate   ":"")<<(v.log?"Logbook":"")<<"\n"
       <<(v.shore==3?"Postcard    ":"")<<(v.swallow?"Paper swallow    ":"")<<(v.telegram?"Telegram":"");
    return out.str();
}

void Game::steer(Input i){
    auto& v=voyage;
    if(i.walk<-.5f){v.steering=false;tell("You let go of the helm.",Click);return;}
    if(i.strafe==0)flashTime=0;
    if(i.strafe!=0&&flashTime<=0){
        v.direction=(v.direction+(i.strafe>0?1:3))%4;
        flashTime=.32f;sounds.push_back(Click);
    }
    if(i.use){
        constexpr int expected[]={3,0,1,2};
        if(v.direction!=expected[v.helm]){
            v.helm=0;tell("The catch slips. Begin again at west.",Reset,2);
        }else if(++v.helm==4){
            v.steering=false;tell("The grate slides away. Something gleams in the bilge.",Timber);
        }else tell("The pawl catches.",Chime,.75f);
    }
}
std::string Game::helmHint()const{
    return std::string("A / D   Turn       E   Set ")+cardinal[voyage.direction]+"       S   Leave       "+std::to_string(voyage.helm)+" / 4";
}
void Game::operate(Action a){
    Voyage& v=voyage;
    if(!available(a))return;
    auto advance=[&](int& at,Action expected,int total,const char* done,const char* fail,Sound hit){
        if(at==total){tell(done,Click);return;}
        if(a!=expected){at=0;tell(fail,Reset);return;}
        if(++at==total)tell(done,Chime,5);
        else tell((std::to_string(at)+" of "+std::to_string(total)+" catches engaged.").c_str(),hit,2);
    };
    switch(a){
        case MapBoard:tell("West to the Marlin, east to the clock. The glasshouse and observatory face the square.",Click,7);break;
        case HarbourCall:tell(docked()?"Finn  /  The missing cog is in our bilge. Take a line aboard.":"Finn  /  Keep the light on us! We cannot make the harbour alone.",Horn);break;
        case TidePool:case CliffStar:case MoonStone:{
            constexpr Action order[]={TidePool,CliffStar,MoonStone};
            advance(v.shore,order[v.shore%3],3,"The tin opens. A postcard shows Ada with her mother.","The marks fade. Start at the water and climb to the sky.",Click);break;
        }
        case Tin:tell(v.shore==3?"On the postcard, a dedication. For Ada, who always looks twice.":"Three marks from sea to sky. Wave, star, moon.",Click);break;
        case LowerBridge:
            if(!docked())tell("The berth is empty. Guide the Marlin home from the lighthouse.",Knock);
            else {v.bridge=1;tell("The gangplank settles on the Marlin. Bring the line aboard.",Timber);}
            break;
        case GetLine:v.line=1;tell(v.hook?"The line and hook make a grapnel.":"A stout length of line. It needs a hook.",Chime);break;
        case OpenLocker:v.locker=1;tell("A steel hook rests inside.",Timber);break;
        case GetHook:v.hook=1;tell(v.line?"You tie the line to the hook. The grapnel is ready.":"The eye takes a line. Try the quay.",Chime);break;
        case CabinLight:v.course=1;tell("Four bearings etched in the lantern glass. West, north, east, south.",Click,7);break;
        case Steer:
            if(v.helm==4)tell("The grate is open below the wheel.",Click);
            else if(!v.course)tell("The brass rim reflects four scratches in the cabin lantern.",Knock);
            else{v.steering=true;flashTime=0;tell("West, north, east, south. Turn the wheel and set each bearing.",Click,7);}
            break;
        case FishCog:
            if(v.helm<4)tell("Four catches connect the grate to the helm.",Knock);
            else if(!v.hook||!v.line)tell("A grapnel would reach. Combine the hook and the harbour line.",Knock);
            else{v.cog=1;tell("The grapnel comes up with a cog engraved with the clocktower.",Chime);}
            break;
        case MountCog:
            if(!v.cog)tell("A missing cog. Finn had it aboard the Marlin.",Knock);
            else{v.drive=1;tell("The clock begins to tick. Watch the pendulum.",Power);}
            break;
        case ReadScore:v.score=1;tell("From left to right the roll reads low, middle, low, high.",Click,6);break;
        case ReadSwing:v.pendulum=v.drive;tell(v.drive?"The pendulum points to the right edge. Read the score backwards.":"The pendulum hangs still. The drive has lost a cog.",Click,6);break;
        case RingLow:case RingMid:case RingHigh:{
            const int n=a-RingLow;
            v.swing[n]=1;sounds.push_back(Sound(LowNote+n));
            if(!v.drive){tell("The escapement is still. Repair the drive first.",Quiet);break;}
            constexpr Action order[]={RingHigh,RingLow,RingMid,RingLow};
            advance(v.notes,order[v.notes%4],4,"The tide key falls from the great bell.","The chime breaks. Check the roll and the pendulum.",Quiet);
            break;
        }
        case CatchKey:v.tideKey=1;tell("A key with a ship on its bow. The same mark is on the grille.",Chime);break;
        case LiftGate:
            if(v.tideKey){v.gate=1;tell("The bars rise. The tunnel smells of salt.",Timber);}
            else tell("The tide lock needs the key from the bells.",Knock);
            break;
        case ReadWall:v.mark=1;tell("A mark in blue chalk. Set the pump to the wave, two divisions.",Click,6);break;
        case TurnPipe:v.pipe=1;tell("Water rushes through the bypass. The sluice opens.",PumpSound);break;
        case OpenBox:v.plate=1;tell("The tide key fits. Inside is the missing seal plate.",Chime);break;
        case Globe:v.globe=1;tell("Bell 9, wave 2, star 7. Press the seals from shallowest to deepest.",Click,6);break;
        case SetPump:
            if(v.drained){tell("The pressure holds.",Click);break;}
            v.pressure=(v.pressure+1)%6;
            tell(("Pump pressure    /    "+std::to_string(v.pressure)+" of 5").c_str(),Click,2);break;
        case Drain:
            if(v.pressure!=2)tell("The motor stalls. Check the blue mark in the tunnel.",Reset);
            else{v.drained=1;tell("The water falls below the vault lock.",PumpSound);}
            break;
        case SealStar:case SealBell:case SealWave:{
            if(!v.plate){tell("The plate is missing. Look for the box with a ship on it.",Knock);break;}
            if(v.flood<.95f){tell("The lock is flooded. Run the pump.",Knock);break;}
            constexpr Action order[]={SealWave,SealStar,SealBell};
            advance(v.seals,order[v.seals%3],3,"The bolt releases. A light shines from the vault.","The plates spring back. Read the depths on the globe.",Click);
            break;
        }
        case TakeLog:v.log=1;tell("Kit and Ben, both rescued. Ada wants their names restored to the memorial.",Chime,7);break;
        case Birdcage:v.cage=1;tell("The ivy curls around a copper tag cut with three drops.",Click);break;
        case Lilies:v.lilies=1;tell("Four drops are painted on the lily pot.",Click);break;
        case Window:v.window=1;tell("The swallow carries a fern with three glass raindrops.",Click);break;
        case Ivy:case Lily:case Fern:{
            if(v.swallow){tell("The journal is open.",Click);break;}
            const int n=a-Ivy;
            for(int j:{n,(n+1)%3})v.water[j]=(v.water[j]+1)%5;
            std::ostringstream msg;
            msg<<"Ivy   "<<v.water[0]<<"       Lily   "<<v.water[1]<<"       Fern   "<<v.water[2]<<"     /     Five returns to zero.";
            tell(msg.str().c_str(),Click,4);break;
        }
        case PressJournal:
            if(v.water[0]==3&&v.water[1]==4&&v.water[2]==3){
                v.swallow=1;tell("A paper swallow! Pinholes in its wings fit an old telegram.",Chime);
            }else{
                std::fill_n(v.water,3,0);tell("The water drains. Each plant waters the next one too. Fern waters ivy.",Reset,6);
            }
            break;
        case TideDial:v.tide=1;tell("The tide needle points north-east. Match it with the wave.",Click);break;
        case Crescent:v.moon=1;tell("The moon leads the wave by a quarter turn clockwise.",Click);break;
        case LookStars:v.star=1;tell("The guide star is directly opposite the moon. The telescope follows the star dial.",Click,6);break;
        case AimWave:case AimMoon:case AimStar:{
            if(v.telegram){tell("The signal is locked.",Click);break;}
            int& h=v.heading[a-AimWave];h=(h+1)%8;
            tell((std::string("Wave   ")+bearings[v.heading[0]]+"       Moon   "+bearings[v.heading[1]]+
                  "       Star   "+bearings[v.heading[2]]).c_str(),Click,4);break;
        }
        case Telegraph:
            if(v.heading[0]==1&&v.heading[1]==3&&v.heading[2]==7){
                v.telegram=1;tell("Second line in service. A folded bird is drawn below the signature.",Chime);
            }else tell("Only static. Check the tide dial, crescent and telescope.",Reset);
            break;
        case Memorial:
            if(!v.log){tell("Two names washed away. The keeper's log is in the sunken archive.",Click);break;}
            v.memorial=v.swallow&&v.telegram?2:1;
            if(v.swallow&&v.telegram)tell("Two keepers  /  The pinholes spell FINN. Ada gives him the second key.",Horn,10);
            else tell("Safe at dawn  /  Kit and Ben light two lanterns beside their names.",Horn,10);
            break;
        default:break;
    }
}

std::string Voyage::encode()const{
    std::string s;
    for(int n:{shore,bridge,line,locker,hook,course,helm,cog,drive,notes,tideKey,gate,pipe,plate,
               pressure,drained,seals,log,water[0],water[1],water[2],swallow,heading[0],heading[1],
               heading[2],telegram,memorial,direction,
               score,pendulum,mark,globe,cage,lilies,window,tide,moon,star})s+=char('0'+n);
    return s;
}
bool Voyage::decode(const std::string& s,bool rescued){
    constexpr char limits[]="3111114114111151314441777123" "1111111111";
    if(s.size()!=sizeof(limits)-1)return false;
    size_t i=0;
    for(int* value:{&shore,&bridge,&line,&locker,&hook,&course,&helm,&cog,&drive,&notes,&tideKey,
                   &gate,&pipe,&plate,&pressure,&drained,&seals,&log,&water[0],&water[1],&water[2],
                   &swallow,&heading[0],&heading[1],&heading[2],&telegram,&memorial,&direction,
                   &score,&pendulum,&mark,&globe,&cage,&lilies,&window,&tide,&moon,&star}){
        if(s[i]<'0'||s[i]>limits[i])return false;
        *value=s[i++]-'0';
    }
    if((bridge&&!rescued)||((locker||course)&&!bridge)||(hook&&!locker)||(helm&&!course)||
       (cog&&(!line||!hook||helm!=4))||(drive&&!cog)||(notes&&!drive)||(tideKey&&notes!=4)||
       (gate&&!tideKey)||((pipe||mark)&&!gate)||(pendulum&&!drive)||((plate||pressure||globe)&&!pipe)||(drained&&pressure!=2)||
       (seals&&(!plate||!drained))||(log&&seals!=3)||(memorial&&!log)||(memorial==2&&(!swallow||!telegram))||
       (swallow&&(water[0]!=3||water[1]!=4||water[2]!=3))||
       (telegram&&(heading[0]!=1||heading[1]!=3||heading[2]!=7)))return false;
    animate(10);
    return true;
}
}
