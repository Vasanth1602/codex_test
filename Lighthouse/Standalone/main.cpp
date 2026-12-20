#include "Cove.h"
#include "Checkpoint.h"
#include "Packed.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <memory>
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <filesystem>
using namespace cove;
namespace {
Vector3 vec(V v){return {v.x,v.y,v.z};}
struct Renderer {
    const World& world;
    Shader shader;
    Material material;
    Texture pattern,halo;
    Mesh meshes[PartCount]{};
    Renderer(const World& w):world(w){
        shader=LoadShaderFromMemory(reinterpret_cast<const char*>(packed::coast_vs.data),
                                    reinterpret_cast<const char*>(packed::coast_fs.data));
        if(!IsShaderValid(shader)||shader.id==rlGetShaderIdDefault())std::exit(2);
        shader.locs[SHADER_LOC_MATRIX_MODEL]=GetShaderLocation(shader,"matModel");
        material=LoadMaterialDefault();
        material.shader=shader;
        Image grain=LoadImageFromMemory(".png",packed::grain_png.data,packed::grain_png.size);
        if(!IsImageValid(grain))std::exit(2);
        pattern=LoadTextureFromImage(grain);
        UnloadImage(grain);
        if(!IsTextureValid(pattern))std::exit(2);
        GenTextureMipmaps(&pattern);
        SetTextureFilter(pattern,TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(pattern,TEXTURE_WRAP_REPEAT);
        material.maps[MATERIAL_MAP_DIFFUSE].texture=pattern;
        Image img=GenImageColor(128,128,BLANK);
        for(int y=0;y<128;y++)for(int x=0;x<128;x++){
            float d=std::sqrt(float((x-64)*(x-64)+(y-64)*(y-64)))/64;
            float k=bound(1.f-d,0,1);
            ImageDrawPixel(&img,x,y,{255,255,255,(unsigned char)(255*k*k*k*k)});
        }
        halo=LoadTextureFromImage(img);UnloadImage(img);
        for(int i=0;i<PartCount;i++){
            const auto& batch=world.batches[i];auto& m=meshes[i];
            if(batch.vertices.size()>std::numeric_limits<unsigned int>::max()/12)std::exit(2);
            m.vertexCount=int(batch.vertices.size());m.triangleCount=m.vertexCount/3;
            if(!m.vertexCount)continue;
            m.vertices=(float*)MemAlloc(unsigned(m.vertexCount)*12);
            m.normals=(float*)MemAlloc(unsigned(m.vertexCount)*12);
            m.texcoords=(float*)MemAlloc(unsigned(m.vertexCount)*8);
            m.colors=(unsigned char*)MemAlloc(unsigned(m.vertexCount)*4);
            if(!m.vertices||!m.normals||!m.texcoords||!m.colors)std::exit(2);
            for(int j=0;j<m.vertexCount;j++){
                auto a=batch.vertices[j];auto p=a.p-batch.pivot;
                m.vertices[3*j]=p.x;m.vertices[3*j+1]=p.y;m.vertices[3*j+2]=p.z;
                m.normals[3*j]=a.n.x;m.normals[3*j+1]=a.n.y;m.normals[3*j+2]=a.n.z;
                m.texcoords[2*j]=a.u;m.texcoords[2*j+1]=a.v;
                m.colors[4*j]=a.rgb>>16;m.colors[4*j+1]=(a.rgb>>8)&255;
                m.colors[4*j+2]=a.rgb&255;m.colors[4*j+3]=(unsigned char)a.surface;
            }
            UploadMesh(&m,false);
        }
    }
    ~Renderer(){
        for(auto& m:meshes)if(m.vertexCount)UnloadMesh(m);
        UnloadTexture(halo);UnloadTexture(pattern);UnloadShader(shader);
        MemFree(material.maps);
    }
    void uniform(const char* name,const void* p,int type,int n=1){
        SetShaderValueV(shader,GetShaderLocation(shader,name),p,type,n);
    }
    void render(const Game& g,Camera3D camera){
        const V eye{camera.position.x,camera.position.y,camera.position.z};
        Vector3 dir=Vector3Normalize(Vector3Subtract(camera.target,camera.position));
        Vector4 lamps[24];int count=0;
        // Cull by influence at the camera. Keep the 24 nearest local lights.
        std::vector<const Light*> nearby;
        for(const auto& l:world.lights)if(g.active(l.kind))nearby.push_back(&l);
        std::sort(nearby.begin(),nearby.end(),[&](const Light* a,const Light* b){
            return len(a->p-eye)-a->reach<len(b->p-eye)-b->reach;
        });
        for(auto* light:nearby){
            if(count>=24)break;
            const auto& l=*light;
            float flame=1.f+.023f*std::sin(9*g.time+l.p.z)+.014f*std::sin(21*g.time+l.p.x);
            lamps[count++]={l.p.x,l.p.y,l.p.z,(l.kind==6?-1.f:1.f)*l.reach*flame};
        }
        Vector2 screen{(float)GetRenderWidth(),(float)GetRenderHeight()};
        Vector4 s{g.time,g.lightning(),float(g.torch),float(g.powered())};
        V beam=g.beamDirection();
        uniform("screen",&screen,SHADER_UNIFORM_VEC2);
        uniform("eye",&eye,SHADER_UNIFORM_VEC3);uniform("gaze",&dir,SHADER_UNIFORM_VEC3);
        uniform("state",&s,SHADER_UNIFORM_VEC4);uniform("clockTime",&s.x,SHADER_UNIFORM_FLOAT);
        uniform("lamps[0]",lamps,SHADER_UNIFORM_VEC4,count);uniform("count",&count,SHADER_UNIFORM_INT);
        uniform("beam",&beam,SHADER_UNIFORM_VEC3);
        BeginMode3D(camera);
        rlDisableBackfaceCulling();
        for(int i=0;i<PartCount;i++){
            Pose a=g.pose(Part(i));if(!a.visible||!meshes[i].vertexCount)continue;
            V p=world.batches[i].pivot+a.shift;
            Matrix rot=i>=SwitchA&&i<=SwitchC?MatrixRotateZ(a.tilt):MatrixMultiply(MatrixRotateX(a.tilt),MatrixRotateY(-a.yaw));
            if(a.roll!=0)rot=MatrixMultiply(rot,MatrixRotateZ(a.roll));
            DrawMesh(meshes[i],material,MatrixMultiply(rot,MatrixTranslate(p.x,p.y,p.z)));
        }
        rlEnableBackfaceCulling();
        rlDisableDepthMask();
        BeginBlendMode(BLEND_ADDITIVE);
        auto glow=[&](V p,float r,Color c){
            DrawBillboard(camera,halo,vec(p+unit(eye-p)*.19f),r,c);
        };
        for(auto& l:world.lights)if(g.active(l.kind)&&l.kind!=1&&l.kind!=6){
            glow(l.p,l.kind==3?13:3,{255,143,43,135});
            glow(l.p,l.kind==3?5:1.18f,{255,192,87,130});
        }
        if(g.powered()&&!g.aiming)glow({0,10.53f,0},10,{255,193,102,233});
        if(g.active(3)||(!g.saved&&std::fmod(g.time,1.6f)<.9f)){
            glow(ship+V{2.8f,8.24f,0},11,{255,49,24,235});
            glow(ship+V{2.8f,8.24f,0},3,{255,199,124,255});
        }
        EndBlendMode();
        // Rain is in world space. Windows, roofs and walls occlude each streak.
        uint32_t rng=24651;
        auto random=[&](){rng=rng*1664525+1013904223;return float(rng>>8)/16777216.f;};
        for(int j=1;j<4900;j++){
            float x=std::fmod(random()*36+g.time*1.56f,36.f)-18+std::floor(eye.x/12)*12;
            float z=random()*36-18+std::round(eye.z/12)*12;
            if(sheltered(x,z)||eye.y<0)continue;
            float y=15-std::fmod(random()*16+g.time*(10+j%5),16.f);
            if((z<10.8f&&z>3&&std::abs(x)<5.3f&&y<5.1f)||(z<4&&x*x+z*z<20&&y<13))continue;
            DrawLine3D({x,y,z},{x-.037f,y+.21f,z+.02f},{180,210,238,(unsigned char)(25+(j%40))});
        }
        rlDrawRenderBatchActive();rlEnableDepthMask();
        EndMode3D();
    }
};
const Color gold{242,195,118,255},bone{250,243,222,255},mist{173,202,206,255},ink{5,14,21,223};
// Fixed ASCII sheets are produced offline. The game never parses a font file.
struct GlyphSheet {
    std::array<GlyphInfo,95> glyphs{};
    std::array<Rectangle,95> recs{};
    Font font{};
    GlyphSheet(packed::Asset sheet,packed::Asset widths,int base,int cell){
        Image image=LoadImageFromMemory(".png",sheet.data,sheet.size);
        if(!IsImageValid(image)||image.width!=16*cell||image.height!=6*cell||
           widths.size!=int(glyphs.size()))std::exit(2);
        for(int i=0;i<widths.size;++i){
            glyphs[i].value=i+32;
            glyphs[i].advanceX=widths.data[i];
            glyphs[i].offsetX=glyphs[i].offsetY=-(cell-base)/2;
            recs[i]={float((i%16)*cell),float((i/16)*cell),float(cell),float(cell)};
        }
        font={base,widths.size,0,LoadTextureFromImage(image),recs.data(),glyphs.data()};
        UnloadImage(image);
        if(!IsTextureValid(font.texture))std::exit(2);
        SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
    }
    GlyphSheet(const GlyphSheet&)=delete;
    GlyphSheet& operator=(const GlyphSheet&)=delete;
    ~GlyphSheet(){UnloadTexture(font.texture);}
};
struct Overlay {
    GlyphSheet title{packed::title_png,packed::title_widths,126,168};
    GlyphSheet ui{packed::ui_png,packed::ui_widths,56,80};
    float w=0,h=0,k=1;
    void label(const std::string& s,float x,float y,float size,Color c=bone,bool serif=false,float space=.6f,float align=.5f){
        Font font=serif?title.font:ui.font;
        Vector2 dim=MeasureTextEx(font,s.c_str(),size*k,space*k);
        Vector2 p{x-dim.x*align,y-size*k*.5f};
        DrawTextEx(font,s.c_str(),{p.x+1,p.y+1},size*k,space*k,{0,0,0,185});
        DrawTextEx(font,s.c_str(),p,size*k,space*k,c);
    }
    void draw(const Game& g,bool titleScreen,bool pause,bool progress,bool muted,bool failed){
        w=float(GetScreenWidth());h=float(GetScreenHeight());k=std::min(w/1280,h/720);
        const float mid=w*.5f;
        if(titleScreen||pause){
            const float x=w*.238f;
            DrawRectangleGradientH(0,0,int(w*.69f),int(h),{1,9,15,244},{4,12,17,0});
            DrawRectangleGradientV(0,int(h*.68f),int(w),int(h*.32f)+1,BLANK,{2,8,13,219});
            float y=h*.336f;
            DrawRing({x,y-72*k},26*k,27*k,0,360,60,gold);
            for(int j=0;j<8;j++){
                float a=j*pi/4;
                V r=radial(a),v=radial(a+pi/2);
                auto pt=[&](float u,float b){return Vector2{x+(r.x*u+v.x*b)*k,y-72*k+(r.z*u+v.z*b)*k};};
                DrawTriangle(pt(0,-4),pt(0,4),pt(j%2?18:36,0),gold);
            }
            label("CIPHER COVE",x,y+16*k,72,bone,true,1.3f);
            label("T H E   L A S T   W A T C H",x,y+78*k,17,gold);
            float by=y+172*k;
            DrawRectangle(int(x-142*k),int(by-28*k),int(284*k),int(56*k),{5,18,24,193});
            DrawRectangleLinesEx({x-142*k,by-28*k,284*k,56*k},1.3f*k,gold);
            label(pause?"Resume watch":progress?"Continue watch":"Begin watch",x,by,29,bone,true);
            label("ENTER   /   LEFT CLICK",x,by+52*k,14,mist,false,1.8f);
            if(pause||progress||failed)label("Hold R to start over",x,by+99*k,17);
            else label("H    Start at the harbour",x,by+99*k,18,gold);
            label("WASD    Walk       Mouse    Look       E    Use       F    Torch       Tab    Journal",mid,h-56*k,18);
            label(std::string("F11   Fullscreen       M   ")+(muted?"Sound on":"Mute")+"       Q   Quit",mid,h-25*k,15,mist);
            return;
        }
        if(g.notes){
            DrawRectangle(0,0,(int)w,(int)h,ink);
            label("Watch journal",mid,h*.22f,54,gold,true);
            SetTextLineSpacing(int(12*k));
            label(g.journal(),mid,h*.325f,21);
            label("TAB    Close journal",mid,h*.842f,17,mist);
            SetTextLineSpacing(2);
            return;
        }
        DrawRectangleGradientV(0,0,(int)w,int(110*k),{4,12,18,154},BLANK);
        label(g.place(),38*k,38*k,16,gold,false,2.4f,0);
        if(failed)label("Save unavailable",w-40*k,38*k,18,gold,false,.4f,1);
        else label(g.torch?"F    Torch on       TAB    Journal":"F    Torch       TAB    Journal",w-40*k,38*k,16,bone,false,.4f,1);
        const bool hot=g.focus!=None&&!g.aiming;
        DrawCircleV({mid,h/2},3*k,hot?gold:bone);
        if(hot||g.aiming)DrawRing({mid,h/2},10*k,11.5f*k,0,360,42,gold);
        DrawRectangleGradientV(0,int(h-153*k),int(w),int(154*k),BLANK,{0,6,11,203});
        if(g.aiming){
            int bearing=(int(std::round(g.spin*180/pi))+360)%360;
            label(TextFormat("%03i   /   %s",bearing,bearing>=337||bearing<23?"N":bearing<68?"NE":bearing<180?"E":bearing<293?"W":"NW"),mid,65*k,24);
            if(g.saved){
                label("Safe passage",mid,h-152*k,48,bone,true);
                label("THE MARLIN    /    RESCUED",mid,h-99*k,16,gold,false,2.1f);
            }else{
                DrawRing({mid,h/2},17*k,20*k,-90,-90+180*g.lock,62,gold);
                label("A / D    Turn      W / S    Tilt      E    Leave wheel",mid,h-93*k,20,gold);
            }
        }else if(g.voyage.steering){
            label(g.helmHint(),mid,h-113*k,22,gold);
        }else if(hot){
            auto str=std::string("[ E ]    ")+g.prompt();
            float rw=MeasureTextEx(ui.font,str.c_str(),21*k,k).x+48*k;
            DrawRectangle(int(mid-rw/2),int(h-136*k),int(rw),int(46*k),ink);
            label(str,mid,h-114*k,21,gold,false,1);
        }
        if(g.noticeTime>0&&!g.notice.empty())label(g.notice,mid,h-48*k,25,bone,true,.3f);
        else if(g.time<8||g.aiming)label(g.objective(),mid,h-48*k,25,bone,true);
    }
};
struct Audio {
    ::Sound bank[SoundCount]{};
    bool ok=false;
    explicit Audio(bool enable){
        if(!enable)return;
        InitAudioDevice();ok=IsAudioDeviceReady();
        static_assert(std::size(packed::sounds)==SoundCount);
        if(ok)for(int i=0;i<SoundCount;i++){
            auto file=packed::sounds[i];
            if(!validSound(file.data,file.size))std::exit(2);
            Wave wave=LoadWaveFromMemory(".wav",file.data,file.size);
            if(!IsWaveValid(wave))std::exit(2);
            bank[i]=LoadSoundFromWave(wave);
            UnloadWave(wave);
            if(!IsSoundValid(bank[i]))std::exit(2);
        }
    }
    void play(const Game& g,bool mute){
        if(!ok)return;
        SetMasterVolume(mute?0.f:.84f);
        SetSoundVolume(bank[0],(g.pos.z>10&&!sheltered(g.pos.x,g.pos.z))||g.pos.y>8?.51f:.154f);
        if(!IsSoundPlaying(bank[0]))PlaySound(bank[0]);
        for(auto id:g.sounds){
            SetSoundPitch(bank[id],id==Step?GetRandomValue(86,109)*.01f:1.f);
            SetSoundVolume(bank[id],id==Step?.33f:.78f);
            PlaySound(bank[id]);
        }
    }
    ~Audio(){if(ok){for(auto s:bank)UnloadSound(s);CloseAudioDevice();}}
};
std::filesystem::path saveFile(){
#ifdef _WIN32
    auto home=_wgetenv(L"LOCALAPPDATA");
#else
    auto home=std::getenv("HOME");
#endif
    if(!home)return {};
    return std::filesystem::path(home)/"CipherCove-Watch.sav";
}
void run(bool survey){
    World w;
    Renderer scene(w);
    Overlay overlay;
    Audio audio(!survey);
    auto game=std::make_unique<Game>(w);
    bool title=true,pause=false,mute=false,failed=false;
    float reset=0,t=0;
    const auto slot=saveFile();
    // Do not replace a damaged save. The player can explicitly restart or move it aside.
    bool locked=!survey && loadCheckpoint(slot,*game)==LoadResult::Unavailable;
    failed=locked;
    std::string last=game->checkpoint();
    bool progress=game->hasProgress();
    float retry=0;
#ifdef COVE_SURVEY
    int idx=0;
#endif
    while(!WindowShouldClose()){
        Game& g=*game;
        float dt=bound(GetFrameTime(),0,.1f);t+=dt;
        if(IsKeyPressed(KEY_F11))ToggleBorderlessWindowed();
        if(IsKeyPressed(KEY_M))mute=!mute;
        if(!title&&!pause&&(IsKeyPressed(KEY_ESCAPE)||!IsWindowFocused())&&!survey){
            if(g.notes)g.notes=false;
            else{pause=true;EnableCursor();}
        }else if(title||pause){
            if(title&&!progress&&IsKeyPressed(KEY_H)){
                g.startHarbour();title=false;DisableCursor();
            }else if(IsKeyPressed(KEY_ENTER)||IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||(pause&&IsKeyPressed(KEY_ESCAPE))){
                title=false;pause=false;DisableCursor();
            }
            if(IsKeyPressed(KEY_Q))break;
            if(IsKeyDown(KEY_R))reset+=dt;else reset=0;
            if(reset>1.3f&&(pause||progress||failed)){
                last.clear();locked=false;retry=0;
                game=std::make_unique<Game>(w);progress=pause=title=false;DisableCursor();continue;
            }
        }else if(!survey){
            Vector2 m=GetMouseDelta();
            Input i;
            i.walk=float(IsKeyDown(KEY_W)-IsKeyDown(KEY_S));
            i.strafe=float(IsKeyDown(KEY_D)-IsKeyDown(KEY_A));
            i.turn=m.x*.002f+dt*1.7f*(IsKeyDown(KEY_RIGHT)-IsKeyDown(KEY_LEFT));
            i.look=-m.y*.002f+dt*1.3f*(IsKeyDown(KEY_UP)-IsKeyDown(KEY_DOWN));
            i.flash=IsKeyPressed(KEY_F);i.book=IsKeyPressed(KEY_TAB);
            i.use=IsKeyPressed(KEY_E)||IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            i.run=IsKeyDown(KEY_LEFT_SHIFT);
            g.update(i,dt);
            const std::string data=g.checkpoint();
            retry-=dt;
            if(!locked && data!=last && retry<=0){
                failed=!storeCheckpoint(slot,g);
                if(failed)retry=2;
                else last=data;
            }
        }
        audio.play(g,mute);g.sounds.clear();
        if(title)g.time=t;
        Camera3D camera{vec(g.eye()),vec(g.eye()+g.direction()),{0,1,0},67,CAMERA_PERSPECTIVE};
        if(title)camera={{6,2.1f,22},{-4.2f,4.75f,5},{0,1,0},56,CAMERA_PERSPECTIVE};
#ifdef COVE_SURVEY
        if(survey){
            if(idx>=23)break;
            if(idx>0){
                title=false;g.time=1;g.door=idx>=2;g.opened=g.door;
                V positions[]={{},{2.7f,0,22},{0,0,8.73f},{2.7f,0,6.55f},{0,0,3.1f},{2.8f,4.5f,.85f},{-10.43f,-2.7f,6.8f},{.63f,9,3.02f},{0,9,2.99f}};
                V points[]={{},{-.5f,4,5},{1.2f,1.59f,3},{2.8f,.92f,4.6f},{-2.85f,2,1.32f},{.11f,5.48f,.2f},{-12.6f,-1.3f,6.8f},{0,10.5f,0},ship};

                g.drawer=idx==3;g.pulled=g.drawer;g.aiming=idx==8;g.spin=.62f;g.elevation=-.129f;g.breakers=idx>=7?3:0;
                V look;
                if(idx<9){
                    g.pos=positions[idx];look=points[idx];
                }else{
                    // Reference views of the linked harbour route. Survey mode never touches a save.
                    const V scenes[][2]={
                        {{0,0,26},{0,2,41}},{{7,0,30},{8.4f,1.3f,25}},
                        {{-9,0,36},{-21,2.9f,36}},{{-21,0,38},{-21,1.6f,31}},
                        {{-21,0,33.4f},{-21,1.48f,27.8f}},{{19.72f,0,38.7f},{20,1.62f,32}},
                        {{20,-.54f,41.9f},{20,-2.65f,48.1f}},{{20,-4.2f,51.22f},{20,-2.38f,64}},
                        {{20,-4.2f,64.5f},{20,-2.48f,69}},{{-8,0,45.6f},{-8,2.13f,54}},
                        {{6,0,45.65f},{6,2.62f,53}},{{-4,0,37.6f},{-3,3,47}},
                        {{4,0,36},{20,6,36}},{{0,0,35.95f},{-16,1.7f,35.95f}}
                    };
                    g.saved=true;g.voyage.bridge=1;g.voyage.gate=1;g.voyage.pipe=1;
                    g.voyage.drive=1;g.voyage.drained=idx==17;g.voyage.seals=idx==17?3:0;
                    g.voyage.animate(10);
                    g.pos=scenes[idx-9][0];look=scenes[idx-9][1];
                }
                V f=unit(look-g.eye());g.yaw=std::atan2(f.x,-f.z);g.pitch=std::asin(f.y);
                if(idx==22)g.notes=true;
                g.time=12;
                g.focus=g.target();
                camera={vec(g.eye()),vec(g.eye()+g.direction()),{0,1,0},67,CAMERA_PERSPECTIVE};
            }
        }
#endif
        BeginDrawing();ClearBackground({20,41,58,255});scene.render(g,camera);
        overlay.draw(g,title,pause,progress,mute,failed);
        EndDrawing();
#ifdef COVE_SURVEY
        if(survey){TakeScreenshot(TextFormat("view%d.png",idx));idx++;}
#endif
    }
}
}
int main(int argc,char** argv){
    bool survey=false;
#ifdef COVE_SURVEY
    survey=argc>1&&std::string(argv[1])=="--survey";
#else
    (void)argc;(void)argv;
#endif
    if(!restrictLibrarySearch())return 3;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_MSAA_4X_HINT);
    InitWindow(1280,720,"Cipher Cove  |  The Last Watch");
    if(!IsWindowReady())return 2;
    SetWindowMinSize(800,450);SetExitKey(KEY_NULL);SetTargetFPS(90);
    run(survey);CloseWindow();
}
