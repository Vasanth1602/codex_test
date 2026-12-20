#include "Watch.h"

#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace {
FVector Axis(cove::V P) { return FVector(-P.z, P.x, P.y); }
FVector Cm(cove::V P) { return Axis(P)*100.; }
FString Slot() { return FPaths::ProjectSavedDir()/TEXT("Watch.sav"); }

template<class T>
T* Attach(AActor* Owner)
{
    T* Part = NewObject<T>(Owner);
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetupAttachment(Owner->GetRootComponent());
    Part->RegisterComponent();
    return Part;
}
}

AWatchMode::AWatchMode()
{
    DefaultPawnClass = AWatchPawn::StaticClass();
    HUDClass = AWatchHUD::StaticClass();
}
void AWatchMode::InitGame(const FString& MapName, const FString& Options, FString& Error)
{
    Super::InitGame(MapName, Options, Error);
    GetWorld()->SpawnActor<APlayerStart>(FVector(0.,0.,120.), FRotator::ZeroRotator);
}

AWatchPawn::AWatchPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Station")));
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Camera->SetupAttachment(RootComponent);
    Camera->SetFieldOfView(99.f);
    Camera->PostProcessSettings.bOverride_AutoExposureBias = true;
    Camera->PostProcessSettings.AutoExposureBias = 0.f;
}

void AWatchPawn::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(FTransform::Identity);
    Island = MakeUnique<cove::World>();
    Session = MakeUnique<cove::Game>(*Island);
    if (FFileHelper::LoadFileToString(LastSave,*Slot()))
        Session->restore(TCHAR_TO_UTF8(*LastSave));
    UMaterialInterface* Surface = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/M_Watch.M_Watch"));
    if (!Surface)
        UE_LOG(LogTemp, Error, TEXT("Open the editor and run Content/Python/init_unreal.py before cooking."));
    Assemble(Surface);
    Illuminate();
    Samples.SetNum(cove::SoundCount);
    for (int32 I=0; I<cove::SoundCount; ++I)
    {
        const FString Name = FString(UTF8_TO_TCHAR(cove::soundFiles[I]))+TEXT(".wav");
        FFileHelper::LoadFileToArray(Samples[I],*(FPaths::ProjectContentDir()/TEXT("Field")/Name));
        UAudioComponent* Channel = Attach<UAudioComponent>(this);
        Channel->bAutoDestroy = false;
        Channels.Add(Channel);
    }
    UpdateWorld();
}

void AWatchPawn::Assemble(UMaterialInterface* Surface)
{
    Sections.SetNumZeroed(cove::PartCount);
    for (int32 I=0; I<cove::PartCount; ++I)
    {
        const auto& Batch = Island->batches[I];
        UProceduralMeshComponent* Mesh = Attach<UProceduralMeshComponent>(this);
        Sections[I] = Mesh;
        TArray<FVector> Points, Normals;
        TArray<FVector2D> UVs;
        TArray<FColor> Colors;
        TArray<int32> Indices;
        for (const auto& V : Batch.vertices)
        {
            Indices.Add(Points.Add(Cm(V.p-Batch.pivot)));
            Normals.Add(Axis(V.n));
            UVs.Emplace(V.u*.42,V.v*.42);
            uint8 Glow = V.surface==cove::Lit ? 240 : V.surface==cove::Clouds ? 22 : 2;
            FColor Tint(uint8(V.rgb>>16),uint8(V.rgb>>8),uint8(V.rgb),255);
            FColor Linear = FLinearColor::FromSRGBColor(Tint).ToFColor(false);
            Linear.A = Glow;
            Colors.Add(Linear);
        }
        Mesh->CreateMeshSection(0,Points,Indices,Normals,UVs,Colors,TArray<FProcMeshTangent>(),false);
        if (Surface) Mesh->SetMaterial(0,Surface);
        Mesh->SetCastShadow(I!=cove::Sky && I!=cove::Sea && I!=cove::Lens);
    }
    // An outdoor sheet of thin, slanted streaks. Keep the interiors dry.
    Rain = Attach<UProceduralMeshComponent>(this);
    FRandomStream Stream(233);
    TArray<FVector> Drops;
    TArray<int32> Indices;
    TArray<FColor> Colors;
    for (int32 I=0; I<6400; ++I)
    {
        const float X=Stream.FRandRange(-26,26), Z=Stream.FRandRange(-8,57);
        if (cove::sheltered(X,Z)) continue;
        if (Z<10.9f && X<5.5f && X>-13.6f && Z>-4.5f) continue;
        FVector A = Cm({X,Stream.FRandRange(-1,17),Z});
        for (auto D : {A,A+FVector(0,.47,0),A+FVector(0,-3.6,21)})
        {
            Indices.Add(Drops.Add(D));
            Colors.Emplace(95,125,147,33);
        }
    }
    Rain->CreateMeshSection(0,Drops,Indices,TArray<FVector>(),TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    Rain->SetCastShadow(false);
    if (Surface) Rain->SetMaterial(0,Surface);
}

void AWatchPawn::Illuminate()
{
    auto* Moon = Attach<UDirectionalLightComponent>(this);
    Moon->SetWorldRotation(FRotator(-27.,142.,0.));
    Moon->SetLightColor(FLinearColor(.43f,.63f,1.f));
    Moon->SetIntensity(1.25f);
    auto* Fog = Attach<UExponentialHeightFogComponent>(this);
    Fog->SetFogDensity(.017f);
    Fog->SetFogHeightFalloff(.18f);
    Fog->SetVolumetricFog(true);
    for (const auto& L : Island->lights)
    {
        auto* Lamp = Attach<UPointLightComponent>(this);
        Lamp->SetWorldLocation(Cm(L.p));
        Lamp->SetLightColor(L.kind==6 ? FLinearColor(.14f,.67f,1.f) : FLinearColor(1.f,.47f,.155f));
        Lamp->SetAttenuationRadius(L.reach*100);
        Lamp->SetSourceRadius(13.f);
        // The bulb and housing share a section with the walls.
        Lamp->SetCastShadows(false);
        Lamp->SetIntensity(L.reach*390.f);
        Lanterns.Add(Lamp);
    }
    Flashlight = Attach<USpotLightComponent>(this);
    Flashlight->SetIntensity(6300);
    Flashlight->SetInnerConeAngle(13);
    Flashlight->SetOuterConeAngle(28);
    Flashlight->SetAttenuationRadius(2700);
    Beam = Attach<USpotLightComponent>(this);
    Beam->SetLightColor(FLinearColor(1.f,.83f,.55f));
    Beam->SetInnerConeAngle(3.8f);
    Beam->SetOuterConeAngle(7.6f);
    Beam->SetIntensity(9400000);
    Beam->SetVolumetricScatteringIntensity(1.3f);
    Beam->SetAttenuationRadius(12900);
    Beam->SetCastShadows(false);
}

void AWatchPawn::PlayEffect(int32 Index)
{
    // Tools/field.py writes canonical 44-byte WAV headers with 24 kHz mono signed PCM.
    const TArray<uint8>& Bytes = Samples[Index];
    if (Bytes.Num()<=44) return;
    UAudioComponent* Channel = Channels[Index];
    Channel->Stop();
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(24000);
    Wave->NumChannels = 1;
    Wave->Duration = float(Bytes.Num()-44)/48000.f;
    Wave->QueueAudio(Bytes.GetData()+44, Bytes.Num()-44);
    Channel->SetSound(Wave);
    Channel->SetVolumeMultiplier(Index==cove::Step ? .32f : .7f);
    Channel->Play();
}

void AWatchPawn::UpdateWorld()
{
    const auto& G = *Session;
    const auto Eye = Cm(G.eye());
    const auto Facing = Axis(G.direction()).Rotation();
    Camera->SetWorldLocationAndRotation(Eye,Facing);
    for (int32 I=0; I<Sections.Num(); ++I)
    {
        const auto Pose = G.pose(cove::Part(I));
        const auto Origin = Cm(Island->batches[I].pivot+Pose.shift);
        const FVector AxisTilt = I>=cove::SwitchA && I<=cove::SwitchC ? FVector::ForwardVector : -FVector::RightVector;
        auto Rot = FQuat(FVector::UpVector,Pose.yaw)*FQuat(AxisTilt,Pose.tilt)*FQuat(FVector::ForwardVector,Pose.roll);
        Sections[I]->SetWorldLocationAndRotation(Origin,Rot);
        Sections[I]->SetVisibility(Pose.visible);
    }
    for (int32 I=0; I<Lanterns.Num(); ++I)
        Lanterns[I]->SetVisibility(G.active(Island->lights[I].kind));
    const float T = FMath::Fmod(G.time*6.f,1.f);
    Rain->SetWorldLocation(FVector(0,27*T,-160*T));
    Flashlight->SetWorldLocationAndRotation(Eye,Facing);
    Flashlight->SetVisibility(G.torch);
    cove::V Ray = G.beamDirection();
    Beam->SetWorldLocationAndRotation(Cm(cove::V{0,10.58f,0}+Ray*.94f),Axis(Ray).Rotation());
    Beam->SetVisibility(G.powered());
    if (G.time>=NextRain)
    {
        PlayEffect(0);
        NextRain = G.time+14;
    }
    Channels[0]->SetVolumeMultiplier((G.pos.z>10 && !cove::sheltered(G.pos.x,G.pos.z)) || G.pos.y>8 ? .45f : .14f);
    for (auto Id : G.sounds) PlayEffect(Id);
}

void AWatchPawn::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !Session) return;
    cove::Input In;
    float DX=0,DY=0;
    PC->GetInputMouseDelta(DX,DY);
    In.turn=DX*.0025f;
    In.look=-DY*.0025f;
    In.walk=float(PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S));
    In.strafe=float(PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A));
    In.run=PC->IsInputKeyDown(EKeys::LeftShift);
    In.use=PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    In.book=PC->WasInputKeyJustPressed(EKeys::Tab);
    In.flash=PC->WasInputKeyJustPressed(EKeys::F);
    if (PC->WasInputKeyJustPressed(EKeys::H)) Session->startHarbour();
    Session->update(In,Seconds);
    UpdateWorld();
    const std::string Snapshot=Session->checkpoint();
    const FString Data(UTF8_TO_TCHAR(Snapshot.c_str()));
    if (LastSave!=Data)
    {
        bSaveError = !FFileHelper::SaveStringToFile(Data,*Slot());
        LastSave = Data;
    }
}

void AWatchHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Player = GetOwningPlayerController();
    const auto* Pawn = Player ? Cast<AWatchPawn>(Player->GetPawn()) : nullptr;
    const auto* Game = Pawn ? Pawn->View() : nullptr;
    if (!Canvas || !Game) return;
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const float K=FMath::Min(W/1280.f,H/720.f);
    const FLinearColor Gold(1.f,.72f,.34f);
    auto Label=[this,W,K](const FString& Line,float Y,float Size,FLinearColor Color){
        float Width=0,Height=0;
        GetTextSize(Line,Width,Height,nullptr,Size*K);
        DrawText(Line,FLinearColor::Black,(W-Width)*.5f+1,Y+2,nullptr,Size*K);
        DrawText(Line,Color,(W-Width)*.5f,Y,nullptr,Size*K);
    };
    if (Game->notes)
    {
        DrawRect(FLinearColor(.01f,.02f,.03f,.91f),0,0,W,H);
        Label(TEXT("WATCH  JOURNAL"),H*.2f,1.8f,Gold);
        TArray<FString> Lines;
        const std::string Journal=Game->journal();
        FString(UTF8_TO_TCHAR(Journal.c_str())).ParseIntoArrayLines(Lines,false);
        int32 Index=0;
        for(const auto& Line:Lines) Label(Line,H*.31f+32*K*Index++,1.28f,FLinearColor::White);
        Label(TEXT("TAB    Close journal"),H*.84f,1.2f,Gold);
        return;
    }
    DrawRect(Gold,W*.5f-2,H*.5f-2,4,4);
    Label(UTF8_TO_TCHAR(Game->place()),H*.045f,1.2f,Gold);
    if (Game->aiming)
    {
        Label(TEXT("A / D    Turn      W / S    Tilt      E    Leave wheel"),H*.79f,1.35f,Gold);
        DrawRect(Gold,W*.5f-75*K,H*.55f,75*K*Game->lock,3*K);
    }
    else if (Game->voyage.steering)
    {
        const std::string Help=Game->helmHint();
        Label(UTF8_TO_TCHAR(Help.c_str()),H*.79f,1.35f,Gold);
    }
    else if (Game->focus!=cove::None)
        Label(FString(TEXT("[ E ]    "))+UTF8_TO_TCHAR(Game->prompt()),H*.8f,1.5f,Gold);
    if (Game->noticeTime>0 && !Game->notice.empty())
        Label(UTF8_TO_TCHAR(Game->notice.c_str()),H*.89f,1.24f,FLinearColor::White);
    else if (Game->time<12 || Game->aiming)
        Label(UTF8_TO_TCHAR(Game->objective()),H*.89f,1.24f,FLinearColor::White);
    Label(Pawn->bSaveError ? TEXT("Save unavailable") : TEXT("WASD   Walk      F   Torch      Tab   Journal"),H*.946f,1.02f,FLinearColor::White);
}
