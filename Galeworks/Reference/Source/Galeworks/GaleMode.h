#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Grid.h"
#include "GaleMode.generated.h"

UCLASS()
class GALEWORKS_API AGaleworksMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AGaleworksMode();
};
UCLASS()
class GALEWORKS_API ASkyBuilder : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    void ReviewStep();
    static constexpr bool Workshop=false;
    Kite::Game Site;
    FString Sequence;
    bool Review=false;
    int Cursor=0,Delay=24,Shot=0;
};
UCLASS()
class GALEWORKS_API ASkyBoard : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    float Left=0,Top=0,Unit=1;
};

