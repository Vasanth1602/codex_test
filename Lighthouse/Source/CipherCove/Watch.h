#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Cove.h"
#include "Watch.generated.h"

class UCameraComponent;
class UProceduralMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UAudioComponent;
class UMaterialInterface;

UCLASS()
class AWatchMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWatchMode();
    void InitGame(const FString& MapName, const FString& Options, FString& Error) override;
};

UCLASS()
class AWatchPawn : public APawn
{
    GENERATED_BODY()
public:
    AWatchPawn();
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;
    const cove::Game* View() const { return Session.Get(); }
    bool bSaveError = false;
private:
    TUniquePtr<cove::World> Island;
    TUniquePtr<cove::Game> Session;
    UCameraComponent* Camera = nullptr;
    TArray<UProceduralMeshComponent*> Sections;
    TArray<UPointLightComponent*> Lanterns;
    USpotLightComponent* Flashlight = nullptr;
    USpotLightComponent* Beam = nullptr;
    UProceduralMeshComponent* Rain = nullptr;
    TArray<UAudioComponent*> Channels;
    TArray<TArray<uint8>> Samples;
    float NextRain = 0.f;
    std::string LastSave;
    bool bSaveLocked = false;
    float NextSave = 0.f;
    void Assemble(UMaterialInterface* Surface);
    void Illuminate();
    void UpdateWorld();
    void PlayEffect(int32 Index);
};

UCLASS()
class AWatchHUD : public AHUD
{
    GENERATED_BODY()
public:
    void DrawHUD() override;
};
