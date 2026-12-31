#include "GaleMode.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

AGaleworksMode::AGaleworksMode()
{
    DefaultPawnClass=nullptr;
    HUDClass=ASkyBoard::StaticClass();
    PlayerControllerClass=ASkyBuilder::StaticClass();
}

namespace
{
const char Runes[]="WASDEF12345ZXHRQM";
const FKey& RangeKey(int k){
    static const FKey Keys[]={EKeys::W,EKeys::A,EKeys::S,EKeys::D,EKeys::E,EKeys::F,
        EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::SpaceBar,EKeys::Enter,EKeys::H,EKeys::R,EKeys::Q,EKeys::M};
    return Keys[k];
}
}
void ASkyBuilder::BeginPlay()
{
    Super::BeginPlay();
    SetShowMouseCursor(false);
    SetInputMode(FInputModeGameOnly());
    Review=FParse::Value(FCommandLine::Get(),TEXT("ValeRoute="),Sequence)&&!Sequence.IsEmpty();
    UE_LOG(LogTemp,Display,TEXT("VALE_START drill=%d replay=%d"),int(Workshop),int(Review));
}
bool ASkyBuilder::InputKey(const FInputKeyEventArgs& Args)
{
    if(Review&&!Args.IsSimulatedInput())return Super::InputKey(Args);
    if(!Review&&Args.Key==EKeys::Escape&&Args.Event==IE_Pressed){
        UKismetSystemLibrary::QuitGame(this,this,EQuitPreference::Quit,false);return true;
    }
    for(int k=0;Runes[k];++k){
        if(Args.Key!=RangeKey(k))continue;
        if(Args.Event==IE_Pressed)Site.Key(Runes[k]);
        return true;
    }
    return Super::InputKey(Args);
}
void ASkyBuilder::ReviewStep()
{
    if(!Review||--Delay>0)return;
    if(Cursor>=Sequence.Len()){
        UE_LOG(LogTemp,Display,TEXT("VALE_END pictures=%d"),Shot);
        FPlatformMisc::RequestExit(false); Review=false;return;
    }
    const TCHAR op=Sequence[Cursor++];
    if(op=='@'){
        const auto& s=Site;
        ++Shot;
        const auto a=s.Scan();
        UE_LOG(LogTemp,Display,TEXT("VALE_SHOT i=%d page=%d day=%d moves=%d tile=%d wood=%d ore=%d water=%d food=%d hp=%d mode=%d charge=%d night=%d note=%d help=%d mills=%d still=%d field=%d lift=%d flow=%d live=%d seal=%d cut=%d stamp=%d points=%d"),
            Shot,s.page,s.day,s.moves,s.tile,s.wood,s.ore,s.water,s.food,s.hp,s.mode,s.charge,s.night,s.note,int(s.guide),a.mills,int(a.still),int(a.field),int(a.lift),a.power,a.live,s.seal,s.cut,s.Signature(),s.Score());
        const FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Vale_%02d.png"),Shot));
        FScreenshotRequest::RequestScreenshot(file,false,false);
        Delay=6;return;
    }
    for(int k=0;Runes[k];++k)if(op==TCHAR(Runes[k])){
        InputKey(FInputKeyEventArgs::CreateSimulated(RangeKey(k),IE_Pressed,1.f));
        InputKey(FInputKeyEventArgs::CreateSimulated(RangeKey(k),IE_Repeat,1.f));
        InputKey(FInputKeyEventArgs::CreateSimulated(RangeKey(k),IE_Released,0.f));
        return;
    }
}

