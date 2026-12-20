#include "HaulDriver.h"
#include "HaulMesh.h"
#include "HaulCareer.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

using namespace Haul;

AHaulMode::AHaulMode()
{
    DefaultPawnClass=AHaulDriver::StaticClass();
    HUDClass=AHaulHUD::StaticClass();
}

AHaulDriver::AHaulDriver()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bTickEvenWhenPaused=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Frame")));
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Cab"));
    Camera->SetupAttachment(RootComponent);
    Camera->bConstrainAspectRatio=false;
    Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness=true;
    Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness=true;
    Camera->PostProcessSettings.AutoExposureMinBrightness=1.f;
    Camera->PostProcessSettings.AutoExposureMaxBrightness=1.f;
    SideView=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("DriverMirror"));
    PassengerView=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PassengerMirror"));
    for(auto* view : {SideView.Get(), PassengerView.Get()}){
        view->SetupAttachment(RootComponent);
        int sign=view==SideView.Get()?-1:1;
        view->SetRelativeLocationAndRotation(V(51,sign*151.,254),FRotator(-8,sign*176.5,0));
        view->FOVAngle=38;
        view->bCaptureEveryFrame=false;
        view->bCaptureOnMovement=false;
        view->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
        view->MaxViewDistanceOverride=49000;
        view->ShowFlags.SetMotionBlur(false);
    }
    EngineAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("InlineSix"));
    EngineAudio->SetupAttachment(RootComponent);
    EngineAudio->bAutoActivate=false;
}

void AHaulDriver::BeginPlay()
{
    Super::BeginPlay();
    Testing=FParse::Param(FCommandLine::Get(),TEXT("HaulCheck"));
    CheckKeys=FParse::Param(FCommandLine::Get(),TEXT("HaulKeys"));
    SavePath=FPaths::ProjectSavedDir()/TEXT("CareerSave.json");
    MakeRange();
    MakeRig();
    MakeTrailer();
    MakeTraffic();
    MakeRainVeil();

    if(!Testing && !CheckKeys){
        FString status;
        if(Career.LoadWithFallback(SavePath,status)){
            RestoreToCheckpoint(false);
            Message(status.IsEmpty()?TEXT("Career restored from save"):status);
        }else{
            Career.ResetNewCareer();
            TrailerLoaded=false;
            ResetRig();
        }
    }else{
        Career.ResetNewCareer();
        TrailerLoaded=false;
        ResetRig();
    }

    if(!FParse::Param(FCommandLine::Get(),TEXT("nullrhi"))){
        for(int sign:{-1,1}){
            auto* view=sign<0?SideView.Get():PassengerView.Get();
            auto* image=NewObject<UTextureRenderTarget2D>(this);
            image->RenderTargetFormat=RTF_RGBA8;
            image->InitAutoFormat(320,592);
            image->UpdateResourceImmediate(true);
            view->TextureTarget=image;
            if(sign<0)Mirror=image;else PassengerMirror=image;
            FBatch face;
            double y=sign*142.;
            face.Quad({63,y-13,215},{63,y+13,215},{63,y+13,275},{63,y-13,275},0xffffff);
            face.UV={{1,1},{0,1},{0,0},{1,0}};
            auto* pane=face.Finish(this,RootComponent,TEXT("/Game/Haul/M_Mirror.M_Mirror"),false);
            auto* glass=pane->CreateDynamicMaterialInstance(0);
            if(glass) glass->SetTextureParameterValue(TEXT("Feed"),image);
            view->HideComponent(pane);
            if(RainVeil) view->HideComponent(RainVeil);
        }
    }
    Diesel=NewObject<USoundWaveProcedural>(this);
    Diesel->SetSampleRate(24000);
    Diesel->NumChannels=1;
    Diesel->Duration=INDEFINITELY_LOOPING_DURATION;
    Diesel->bLooping=false;
    EngineAudio->SetSound(Diesel);
    UpdateSound(0,0);
    EngineAudio->Play();
    if(auto* pc=Cast<APlayerController>(GetController())){
        pc->SetInputMode(FInputModeGameOnly());
        pc->bShowMouseCursor=false;
    }
    ApplyCabPaint();
    MakeRadio();
    UpdateAtmosphere(0);
    UpdateRouteGuide();
    UE_LOG(LogTemp,Display,TEXT("HAUL_READY - Millhaven-Riverton-Pine Creek Milestone 6"));
}

void AHaulDriver::EndPlay(const EEndPlayReason::Type reason)
{
    if(EngineAudio) EngineAudio->Stop();
    for(auto& actor : TrafficActors){
        if(IsValid(actor)) actor->Destroy();
    }
    TrafficActors.Empty();
    TrafficS.Empty();
    TrafficSpeed.Empty();
    if(IsValid(RoadsideEventActor)) RoadsideEventActor->Destroy();
    RoadsideEventActor=nullptr;
    HazardLamps=nullptr;
    if(IsValid(Trailer)) Trailer->Destroy();
    if(IsValid(Range)) Range->Destroy();
    Super::EndPlay(reason);
}

void AHaulDriver::MakeRainVeil()
{
    FBatch streaks;
    FRandomStream rainRand(404);
    constexpr int32 streaksPerBand=60;
    constexpr double bandHeight=180.;
    for(int32 i=0;i<streaksPerBand;i++){
        const double x=rainRand.FRandRange(380.,960.);
        const double y=rainRand.FRandRange(-470.,470.);
        const double zBase=rainRand.FRandRange(220.,220.+bandHeight);
        const double len=rainRand.FRandRange(28.,46.);
        const double thick=rainRand.FRandRange(0.65,1.05);
        const uint32 col=(i%3==0)?0x839bb2:0x687d92;
        const FRotator tilt(-13.f,0.f,4.f);
        for(int32 band=0;band<2;band++){
            streaks.Box(V(x,y,zBase+band*bandHeight),V(thick,thick,len),col,tilt);
        }
    }
    RainVeil=streaks.Finish(this,RootComponent,TEXT("/Game/Haul/M_Lamp.M_Lamp"),false);
    if(RainVeil){
        RainVeil->SetVisibility(false);
    }
}

void AHaulDriver::UpdateAtmosphere(double dt)
{
    if(dt>0. && !Testing && !CheckKeys && !ShowHelp && !ShowBoard){
        const double deltaHours=dt/50.0;
        Career.TimeOfDayHours=fmod(Career.TimeOfDayHours+deltaHours,24.0);
        if(Career.TimeOfDayHours<0.0) Career.TimeOfDayHours+=24.0;
        Career.TickEconomy(deltaHours);
    }

    double h=fmod(Career.TimeOfDayHours,24.0);
    if(h<0.0) h+=24.0;

    float sunPitch=-32.f;
    float sunYaw=47.f;
    FLinearColor sunColor(1.0f,0.88f,0.72f);
    float sunIntensity=6.3f;
    float skyIntensity=1.65f;
    FLinearColor baseFogColor(0.61f,0.69f,0.76f);
    float nightFogScale=1.0f;

    if(h>=6.0 && h<11.0){
        const float t=(float)((h-6.0)/5.0);
        sunPitch=FMath::Lerp(-28.f,-42.f,t);
        sunYaw=FMath::Lerp(34.f,52.f,t);
        sunColor=FLinearColor(1.0f,0.88f,0.72f);
        sunIntensity=6.3f;
        skyIntensity=1.65f;
        baseFogColor=FLinearColor(0.61f,0.69f,0.76f);
        nightFogScale=1.0f;
    }else if(h>=11.0 && h<16.5){
        const float t=(float)((h-11.0)/5.5);
        sunPitch=FMath::Lerp(-42.f,-22.f,t);
        sunYaw=FMath::Lerp(52.f,42.f,t);
        sunColor=FLinearColor(1.0f,0.84f,0.65f);
        sunIntensity=6.0f;
        skyIntensity=1.55f;
        baseFogColor=FLinearColor(0.63f,0.68f,0.74f);
        nightFogScale=1.0f;
    }else if(h>=16.5 && h<20.0){
        const float t=(float)((h-16.5)/3.5);
        sunPitch=FMath::Lerp(-22.f,-4.f,t);
        sunYaw=FMath::Lerp(42.f,14.f,t);
        sunColor=FMath::Lerp(FLinearColor(1.0f,0.66f,0.40f),FLinearColor(1.0f,0.46f,0.24f),t);
        sunIntensity=FMath::Lerp(3.2f,0.4f,t);
        skyIntensity=FMath::Lerp(1.25f,0.55f,t);
        baseFogColor=FMath::Lerp(FLinearColor(0.58f,0.46f,0.40f),FLinearColor(0.22f,0.20f,0.28f),t);
        nightFogScale=FMath::Lerp(0.90f,0.34f,t);
    }else{
        sunPitch=-25.f;
        sunYaw=115.f;
        sunColor=FLinearColor(0.38f,0.48f,0.68f);
        sunIntensity=0.35f;
        skyIntensity=0.22f;
        baseFogColor=FLinearColor(0.10f,0.13f,0.20f);
        nightFogScale=0.26f;
    }

    float fogDensity=0.012f;
    float fogStart=3800.f;
    FLinearColor fogColor=baseFogColor;
    if(Career.Weather==EWeatherType::Fog){
        sunIntensity*=0.55f;
        skyIntensity*=0.85f;
        fogDensity=0.048f;
        fogStart=900.f;
        fogColor=FLinearColor(0.66f*nightFogScale,0.73f*nightFogScale,0.80f*nightFogScale);
    }else if(Career.Weather==EWeatherType::Rain){
        sunIntensity*=0.32f;
        skyIntensity*=0.66f;
        fogDensity=0.026f;
        fogStart=1500.f;
        fogColor=FLinearColor(0.36f*nightFogScale,0.39f*nightFogScale,0.43f*nightFogScale);
    }

    if(SunLight){
        SunLight->SetRelativeRotation(FRotator(sunPitch,sunYaw,0.f));
        SunLight->SetLightColor(sunColor);
        SunLight->SetIntensity(sunIntensity);
    }
    if(SkyLightComp){
        SkyLightComp->SetIntensity(skyIntensity);
    }
    if(HeightFogComp){
        HeightFogComp->SetFogDensity(fogDensity);
        HeightFogComp->SetStartDistance(fogStart);
        HeightFogComp->SetFogInscatteringColor(fogColor);
    }

    if(Career.Weather==EWeatherType::Rain){
        WiperPhase+=dt*4.2;
        const float sweepDeg=(float)(sin(WiperPhase)*34.0);
        if(WiperL) WiperL->SetRelativeRotation(FRotator(0.f,0.f,sweepDeg));
        if(WiperR) WiperR->SetRelativeRotation(FRotator(0.f,0.f,-sweepDeg));
        RainScroll=fmod(RainScroll+dt*520.0,180.0);
        if(RainVeil){
            RainVeil->SetVisibility(true);
            RainVeil->SetRelativeLocation(V(0.,0.,-RainScroll));
        }
    }else{
        WiperPhase=0.;
        if(WiperL) WiperL->SetRelativeRotation(FRotator(0.f,0.f,-32.f));
        if(WiperR) WiperR->SetRelativeRotation(FRotator(0.f,0.f,32.f));
        if(RainVeil) RainVeil->SetVisibility(false);
    }

    if(!HeadlightsManualOverride){
        HeadlightsOn=(h>=18.0 || h<=6.5 || Career.Weather!=EWeatherType::Clear);
    }
    if(HeadlightL) HeadlightL->SetVisibility(HeadlightsOn);
    if(HeadlightR) HeadlightR->SetVisibility(HeadlightsOn);

    if(dt>0.) HazardBlink+=dt;
    if(HazardLamps){
        const bool blinkOn=Career.RoadsideEventActive && (fmod(HazardBlink,0.8)<0.4);
        HazardLamps->SetVisibility(blinkOn);
    }
}

void AHaulDriver::Message(FString text){Notice=MoveTemp(text); NoticeTime=2.8;}

double AHaulDriver::CurrentMassKg() const
{
    if(!TrailerAttached) return TractorMassKg;
    const double emptyKg=TractorMassKg+TrailerTareKg(Career.CurrentTrailer);
    if(!TrailerLoaded) return emptyKg;
    const double cargoKg=(Career.Stage==EJobStage::Loaded)?Career.ActiveJob.CargoMassKg:17240.;
    return emptyKg+cargoKg;
}

FVector AHaulDriver::GetTrailerCenter() const
{
    const V trailerDir(cos(TrailerHeading),sin(TrailerHeading),0);
    return TrailerPos-trailerDir*621.5;
}

void AHaulDriver::SaveCareerCheckpoint()
{
    if(Testing || CheckKeys) return;
    Career.RecordCheckpoint(Rear,Heading,TrailerPos,TrailerHeading,TrailerAttached,TrailerLoaded);
    Career.SaveAtomic(SavePath);
}

void AHaulDriver::RestoreToCheckpoint(bool bStraightenTrailer)
{
    V safeRear=Career.SafeRear;
    double safeHeading=Career.SafeHeading;
    const bool safeValid=
        FMath::IsFinite(safeRear.X) && FMath::IsFinite(safeRear.Y) &&
        FMath::IsFinite(safeHeading) &&
        (RoadDistance(safeRear.X,safeRear.Y)<1600. || InMillhavenYard(safeRear) ||
         InRivertonYard(safeRear) || InRivertonReverseBay(safeRear) ||
         OnRidgeCutoff(safeRear) || OnCutoffBridge(safeRear) ||
         InPineCreekYard(safeRear) || InRoadsideEventZone(safeRear) ||
         OnOverlookLoop(safeRear));
    if(!safeValid){
        safeRear=V(-323,204,0);
        safeHeading=0.;
    }
    Rear=safeRear;
    Heading=safeHeading;
    Speed=Steer=ShiftTime=BodyPitch=BodyRoll=Remainder=Shake=0;
    Reverse=Parked=false;
    Gear=1; Rpm=625;
    AirPressure=1.0;
    FuelEmpty=(Career.FuelLiters<=0.001);
    Ignition=!FuelEmpty;

    if(Career.Stage==EJobStage::Loaded){
        TrailerAttached=bStraightenTrailer?true:Career.SafeTrailerAttached;
        TrailerLoaded=true;
    }else{
        TrailerAttached=Career.SafeTrailerAttached;
        TrailerLoaded=(Career.Stage==EJobStage::None)?Career.SafeLoaded:false;
    }

    if(TrailerAttached){
        TrailerPos=Rear;
        if(bStraightenTrailer || !FMath::IsFinite(Career.SafeTrailerHeading)){
            TrailerHeading=Heading;
        }else{
            TrailerHeading=Career.SafeTrailerHeading;
        }
    }else{
        TrailerPos=(FMath::IsFinite(Career.SafeTrailerPos.X) && FMath::IsFinite(Career.SafeTrailerPos.Y))
            ? Career.SafeTrailerPos : Rear;
        TrailerHeading=FMath::IsFinite(Career.SafeTrailerHeading)?Career.SafeTrailerHeading:Heading;
    }

    DoorTimer=0;
    OverweightBridgeWarning=false;
    OverweightWearCooldown=0;
    CurrentGrossKg=CurrentMassKg();
    TrailerPitch=atan2(Elevation(TrailerPos.X)-Elevation(TrailerPos.X-1120.*cos(TrailerHeading)),1120.);
    ArticulationDeg=TrailerAttached?FMath::RadiansToDegrees(FMath::UnwindRadians(Heading-TrailerHeading)):0.;
    JackknifeWarning=TrailerAttached && fabs(ArticulationDeg)>58.;
    CurrentSurface=SurfaceAt(Rear+V(cos(Heading),sin(Heading),0)*323.);
    UpdateTrailerVisuals(0);
    UpdateView(0);
    UpdateAtmosphere(0);
    UpdateRouteGuide();
}

void AHaulDriver::ResetRig()
{
    Rear=V(-323,204,0);
    Speed=Heading=Steer=ShiftTime=Pan=Tilt=Distance=BodyPitch=BodyRoll=WheelAngle=Remainder=Shake=0;
    Reverse=Parked=false;
    FuelEmpty=(Career.FuelLiters<=0.001 && !bSuspendUpkeep && !Testing && !CheckKeys);
    Ignition=!FuelEmpty;
    Gear=1; Rpm=625; AirPressure=1.0;
    TrailerAttached=true;
    TrailerPos=Rear;
    TrailerHeading=TrailerPitch=TrailerWheelAngle=DoorTimer=ArticulationDeg=0;
    JackknifeWarning=false;
    OverweightBridgeWarning=false;
    OverweightWearCooldown=0;
    CurrentGrossKg=CurrentMassKg();
    CurrentSurface=SurfaceAt(V(0,204,0));
    SetActorLocationAndRotation(V(0,204,0),FRotator::ZeroRotator);
    UpdateTrailerVisuals(0);
    UpdateView(0);
    UpdateRouteGuide();
}

void AHaulDriver::ToggleLoad()
{
    if(Career.CurrentTrailer==ETrailerType::Flatbed){
        Message(FString::Printf(TEXT("%s is loaded by the Pine Creek yard   /   Deliver it or cancel in J"),*FCareerState::TrailerName(Career.CurrentTrailer)));
        return;
    }
    if(Career.Stage!=EJobStage::None){
        Message(TEXT("Load controlled by active contract   /   Use E at bay or cancel in J"));
        return;
    }
    if(fabs(Speed)>=.25){
        Message(TEXT("Stop first to load or unload"));
        return;
    }
    if(!TrailerAttached){
        Message(TEXT("Couple the trailer first to load or unload"));
        return;
    }
    TrailerLoaded=!TrailerLoaded;
    DoorTimer=2.0;
    CurrentGrossKg=CurrentMassKg();
    Message(TrailerLoaded
        ? TEXT("Loaded   /   38,000 lb crated parts (71,000 lb gross)")
        : TEXT("Empty dry van   /   33,000 lb gross"));
}

void AHaulDriver::ToggleHitch()
{
    if(fabs(Speed)>=.25){
        Message(TEXT("Stop first to hitch or unhitch"));
        return;
    }
    if(TrailerAttached){
        TrailerAttached=false;
        ArticulationDeg=0;
        JackknifeWarning=false;
        CurrentGrossKg=CurrentMassKg();
        Hiss=1.;
        AirPressure=FMath::Max(0.35,AirPressure-0.07);
        Message(TEXT("Trailer unhitched   /   tractor only"));
        UpdateRouteGuide();
        return;
    }
    const double dist=FVector2D::Distance(FVector2D(Rear),FVector2D(TrailerPos));
    const double yawDiff=fabs(FMath::UnwindRadians(Heading-TrailerHeading));
    if(dist<280. && yawDiff<FMath::DegreesToRadians(35.)){
        TrailerPos=Rear;
        TrailerAttached=true;
        TrailerPitch=atan2(Elevation(TrailerPos.X)-Elevation(TrailerPos.X-1120.*cos(TrailerHeading)),1120.);
        ArticulationDeg=FMath::RadiansToDegrees(FMath::UnwindRadians(Heading-TrailerHeading));
        JackknifeWarning=fabs(ArticulationDeg)>58.;
        CurrentGrossKg=CurrentMassKg();
        Hiss=1.;
        AirPressure=FMath::Max(0.35,AirPressure-0.07);
        Message(TEXT("Trailer coupled"));
        UpdateRouteGuide();
    }else{
        Message(TEXT("Back under kingpin and align within 35 deg to couple"));
    }
}

void AHaulDriver::HandleContextAction()
{
    if(fabs(Speed)>=0.35){
        Message(TEXT("Stop first to use bay actions"));
        return;
    }
    const V loc=GetActorLocation();
    const V trailerDir(cos(TrailerHeading),sin(TrailerHeading),0);
    const V trailerCenter=GetTrailerCenter();
    const V trailerRear=TrailerPos-trailerDir*1120.;

    const bool inRoadside=InRoadsideEventZone(loc) || (TrailerAttached && InRoadsideEventZone(trailerCenter));
    if(inRoadside && Career.RoadsideEventActive){
        FString msg;
        if(Career.CompleteRoadsideEvent(true,true,msg)){
            UpdateAtmosphere(0);
            UpdateRouteGuide();
            SaveCareerCheckpoint();
        }
        Message(msg);
        return;
    }

    const bool inMillhavenLoad=InMillhavenLoadBay(loc) || (TrailerAttached && InMillhavenLoadBay(trailerCenter));
    const bool inService=InMillhavenServiceBay(loc);
    const bool inRivPull=TrailerAttached && (InRivertonPullBay(trailerCenter) || InRivertonPullBay(trailerRear));
    const bool inRivRev=TrailerAttached && InRivertonReverseBay(trailerCenter);
    const bool inRivTractor=InRivertonPullBay(loc) || InRivertonReverseBay(loc);
    const bool inPineBay=InPineCreekBay(loc) || (TrailerAttached && (InPineCreekBay(trailerCenter) || InPineCreekBay(trailerRear)));

    bool bAtFacility=false;
    EFacilityId atFac=EFacilityId::Millhaven;
    bool bInRevBay=false;
    if(inMillhavenLoad){
        bAtFacility=true;
        atFac=EFacilityId::Millhaven;
    }else if(inRivRev){
        bAtFacility=true;
        atFac=EFacilityId::Riverton;
        bInRevBay=true;
    }else if(inRivPull || (Career.Stage!=EJobStage::Loaded && inRivTractor)){
        bAtFacility=true;
        atFac=EFacilityId::Riverton;
    }else if(inPineBay){
        bAtFacility=true;
        atFac=EFacilityId::PineCreek;
    }

    if(Career.Stage==EJobStage::Accepted && bAtFacility){
        FString msg;
        if(Career.TryLoadAtFacility(atFac,TrailerAttached,true,msg)){
            TrailerLoaded=true;
            DoorTimer=2.0;
            CurrentGrossKg=CurrentMassKg();
            bBridgeCheckpointSaved=false;
            UpdateTrailerVisuals(0);
            UpdateRouteGuide();
            SaveCareerCheckpoint();
        }
        Message(msg);
        return;
    }

    if(Career.Stage==EJobStage::Loaded && bAtFacility){
        FString msg;
        if(Career.TryUnloadAtFacility(atFac,TrailerAttached,bInRevBay,true,msg)){
            TrailerLoaded=false;
            DoorTimer=2.0;
            CurrentGrossKg=CurrentMassKg();
            bBridgeCheckpointSaved=false;
            UpdateTrailerVisuals(0);
            UpdateRouteGuide();
            SaveCareerCheckpoint();
        }
        Message(msg);
        return;
    }

    if(inService){
        ShowBoard=true;
        BoardTab=1;
        if(EngineAudio) EngineAudio->SetPaused(true);
        return;
    }

    if(Career.Stage==EJobStage::Accepted){
        Message(FString::Printf(TEXT("Drive to %s bay to load cargo"),*FCareerState::FacilityName(Career.ActiveJob.OriginId)));
        return;
    }

    if(Career.Stage==EJobStage::Loaded){
        Message(FString::Printf(TEXT("Drive to %s bay to unload cargo"),*FCareerState::FacilityName(Career.ActiveJob.DestId)));
        return;
    }

    if(bAtFacility){
        Message(FString::Printf(TEXT("%s Bay   /   Press J to accept a freight contract first"),*FCareerState::FacilityName(atFac)));
        return;
    }

    Message(TEXT("No bay action here   /   Press J for Freight Board"));
}

void AHaulDriver::HandleRecovery()
{
    FString msg;
    Career.RoadsideRecovery(msg);
    FuelEmpty=false;
    RestoreToCheckpoint(true);
    Ignition=true;
    SaveCareerCheckpoint();
    Message(msg);
}

void AHaulDriver::UpdateRouteGuide()
{
    const V loc=GetActorLocation();
    const V trailerDir(cos(TrailerHeading),sin(TrailerHeading),0);
    const V trailerCenter=GetTrailerCenter();
    const V trailerRear=TrailerPos-trailerDir*1120.;

    const bool inRoadside=InRoadsideEventZone(loc) || (TrailerAttached && InRoadsideEventZone(trailerCenter));
    const bool inLoad=InMillhavenLoadBay(loc) || (TrailerAttached && InMillhavenLoadBay(trailerCenter));
    const bool inService=InMillhavenServiceBay(loc);
    const bool inPull=TrailerAttached && (InRivertonPullBay(trailerCenter) || InRivertonPullBay(trailerRear));
    const bool inReverse=TrailerAttached && InRivertonReverseBay(trailerCenter);
    const bool inRivTractor=InRivertonPullBay(loc) || InRivertonReverseBay(loc);
    const bool inPineBay=InPineCreekBay(loc) || (TrailerAttached && (InPineCreekBay(trailerCenter) || InPineCreekBay(trailerRear)));
    const bool stopped=fabs(Speed)<0.35;

    BayPrompt.Empty();
    if(fabs(Speed)<4.5){
        if(inRoadside && Career.RoadsideEventActive){
            BayPrompt=stopped
                ? TEXT("ROADSIDE ASSIST - HANK THIBODEAU   /   Press E to help (+$125)")
                : TEXT("ROADSIDE ASSIST - HANK THIBODEAU   /   Stop to help (+$125)");
        }else if(Career.Stage==EJobStage::Loaded && Career.ActiveJob.DestId==EFacilityId::Riverton && inReverse){
            BayPrompt=stopped
                ? FString::Printf(TEXT("RIVERTON REVERSE BAY (+$%d)   /   Press E to unload"),Career.ActiveJob.ReverseBonus)
                : FString::Printf(TEXT("RIVERTON REVERSE BAY (+$%d)   /   Stop to unload"),Career.ActiveJob.ReverseBonus);
        }else if(Career.Stage==EJobStage::Loaded && Career.ActiveJob.DestId==EFacilityId::Riverton && inPull){
            BayPrompt=stopped
                ? TEXT("RIVERTON PULL-THROUGH BAY   /   Press E to unload")
                : TEXT("RIVERTON PULL-THROUGH BAY   /   Stop to unload");
        }else if(Career.Stage==EJobStage::Loaded && Career.ActiveJob.DestId==EFacilityId::Millhaven && inLoad){
            BayPrompt=stopped
                ? TEXT("MILLHAVEN RECEIVING BAY   /   Press E to unload")
                : TEXT("MILLHAVEN RECEIVING BAY   /   Stop to unload");
        }else if(Career.Stage==EJobStage::Loaded && Career.ActiveJob.DestId==EFacilityId::PineCreek && inPineBay){
            BayPrompt=stopped
                ? TEXT("PINE CREEK LUMBER BAY   /   Press E to unload")
                : TEXT("PINE CREEK LUMBER BAY   /   Stop to unload");
        }else if(Career.Stage==EJobStage::Accepted && Career.ActiveJob.OriginId==EFacilityId::Millhaven && inLoad){
            if(!TrailerAttached) BayPrompt=TEXT("MILLHAVEN LOADING BAY   /   Couple trailer (T) first");
            else if(!stopped) BayPrompt=TEXT("MILLHAVEN LOADING BAY   /   Stop to load cargo");
            else BayPrompt=FString::Printf(TEXT("MILLHAVEN LOADING BAY   /   Press E to load %s"),*Career.ActiveJob.CargoName);
        }else if(Career.Stage==EJobStage::Accepted && Career.ActiveJob.OriginId==EFacilityId::Riverton && (inPull || inReverse || inRivTractor)){
            if(!TrailerAttached) BayPrompt=TEXT("RIVERTON LOADING BAY   /   Couple trailer (T) first");
            else if(!stopped) BayPrompt=TEXT("RIVERTON LOADING BAY   /   Stop to load cargo");
            else BayPrompt=FString::Printf(TEXT("RIVERTON LOADING BAY   /   Press E to load %s"),*Career.ActiveJob.CargoName);
        }else if(Career.Stage==EJobStage::Accepted && Career.ActiveJob.OriginId==EFacilityId::PineCreek && inPineBay){
            if(!TrailerAttached) BayPrompt=TEXT("PINE CREEK LUMBER BAY   /   Couple trailer (T) first");
            else if(!stopped) BayPrompt=TEXT("PINE CREEK LUMBER BAY   /   Stop to load cargo");
            else BayPrompt=FString::Printf(TEXT("PINE CREEK LUMBER BAY   /   Press E to load %s"),*Career.ActiveJob.CargoName);
        }else if(inService){
            BayPrompt=stopped
                ? TEXT("MILLHAVEN DIESEL & SERVICE   /   Press E or J for Diesel & Garage")
                : TEXT("MILLHAVEN DIESEL & SERVICE   /   Stop to refuel, repair or upgrade");
        }else if(inLoad && Career.Stage==EJobStage::None){
            BayPrompt=TEXT("MILLHAVEN LOADING BAY   /   Press J to open Freight Board");
        }else if(inPineBay && Career.Stage==EJobStage::None){
            BayPrompt=TEXT("PINE CREEK LUMBER BAY   /   Press J to open Freight Board");
        }
    }

    constexpr double CmPerMile=160934.4;
    if(Career.Stage==EJobStage::None){
        RouteGuideText=TEXT("FREE DRIVE   /   J for Freight Board");
        RouteRemainingMi=0.;
        return;
    }

    const EFacilityId targetFac=(Career.Stage==EJobStage::Accepted)?Career.ActiveJob.OriginId:Career.ActiveJob.DestId;
    const bool isLoading=(Career.Stage==EJobStage::Accepted);
    const bool onCutoff=OnRidgeCutoff(loc) || OnCutoffBridge(loc);
    double distCm=0.;

    if(targetFac==EFacilityId::Millhaven){
        if(InMillhavenYard(loc) || (loc.Y>0. && loc.X>-9600. && loc.X<8700.)){
            distCm=FVector2D::Distance(FVector2D(loc.X,loc.Y),FVector2D(3850.,4150.));
            if(isLoading){
                RouteGuideText=TrailerAttached
                    ? TEXT("Pull into Millhaven Loading Bay (E)")
                    : TEXT("Couple van & pull into Millhaven Loading Bay (E)");
            }else{
                RouteGuideText=TEXT("Pull into Millhaven Receiving Bay & press E");
            }
        }else if(onCutoff){
            distCm=fabs(loc.Y)+fabs(loc.X-3850.)+4150.;
            RouteGuideText=TEXT("North on VT 14 Cutoff -> West on US 2 to Millhaven");
        }else if(loc.Y<=-Radius && loc.X>=First){
            distCm=FMath::Max(0.,loc.X-First)+PI*Radius+(3850.-First)+4150.;
            if(loc.X>15500.) RouteGuideText=TEXT("West on US 2 -> Follow Valley toward Millhaven");
            else if(loc.X>0.) RouteGuideText=TEXT("West on US 2 -> Pass Pine Creek -> West Bend");
            else RouteGuideText=TEXT("Hold 20 mph through West Bend -> Millhaven");
        }else if(loc.X<First){
            const double ang=FMath::Clamp(atan2(First-loc.X,-(loc.Y+Radius)),0.,PI);
            distCm=(PI-ang)*Radius+(3850.-First)+4150.;
            RouteGuideText=TEXT("Hold 20 mph through West Bend -> Millhaven Yard");
        }else{
            distCm=FMath::Abs(3850.-loc.X)+4150.;
            RouteGuideText=(loc.X<3850.)
                ? TEXT("East on US 2 -> Turn into Millhaven Yard (E)")
                : TEXT("Loop US 2 or VT 14 back to Millhaven Yard");
        }
    }else if(targetFac==EFacilityId::Riverton){
        if(InRivertonYard(loc) || InRivertonReverseBay(loc) || (loc.Y<-14400. && loc.X>=55500. && loc.X<=67500.)){
            distCm=FVector2D::Distance(FVector2D(loc.X,loc.Y),FVector2D(63400.,-18600.));
            RouteGuideText=isLoading
                ? TEXT("Pull into Riverton Mill Bay & press E to load")
                : TEXT("Park in Pull-Through or Reverse Bay (+Bonus) & press E");
        }else if(onCutoff){
            distCm=fabs(loc.Y+2.*Radius)+fabs(63400.-55200.)+4600.;
            RouteGuideText=TEXT("South on VT 14 Cutoff -> Left on US 2 to Riverton Mill");
        }else if(loc.Y<=-Radius && loc.X<=Last){
            if(loc.X>=63400.) distCm=(loc.X-63400.)+4600.;
            else distCm=FVector2D::Distance(FVector2D(loc.X,loc.Y),FVector2D(63400.,-18600.));
            if(loc.X>73200.) RouteGuideText=TEXT("West on US 2 -> Cross Riverton Bridge");
            else if(loc.X>67000.) RouteGuideText=TEXT("Cross Riverton Bridge -> Left into Mill Yard");
            else if(loc.X>=56000.) RouteGuideText=TEXT("Left into Riverton Mill Yard (Gravel Apron)");
            else RouteGuideText=TEXT("East on US 2 -> Riverton Paper Mill");
        }else if(loc.X>Last){
            const double ang=FMath::Clamp(atan2(loc.X-Last,loc.Y+Radius),0.,PI);
            distCm=(PI-ang)*Radius+(Last-63400.)+4600.;
            RouteGuideText=TEXT("Hold 20 mph through East Bend -> Riverton Bridge");
        }else{
            distCm=FMath::Max(0.,Last-loc.X)+PI*Radius+(Last-63400.)+4600.;
            if(loc.Y>600.) RouteGuideText=TEXT("Exit Millhaven Yard -> East on US 2");
            else if(loc.X<35000.) RouteGuideText=TEXT("East on US 2 -> Climb 6% Grade");
            else if(loc.X>=46000. && loc.X<=56000.){
                if(!isLoading && Career.ActiveJob.HeavyRouteOnly){
                    RouteGuideText=TEXT("Heavy load (>72k lb): Stay on US 2 East (skip VT 14 Cutoff)");
                }else{
                    distCm=FMath::Max(0.,55200.-loc.X)+2.*Radius+fabs(63400.-55200.)+4600.;
                    RouteGuideText=TEXT("VT 14 Cutoff ahead (saves 0.55 mi) or stay on US 2 East");
                }
            }else if(loc.X<62000.) RouteGuideText=TEXT("East on US 2 -> Descend toward East Bend");
            else RouteGuideText=TEXT("Brake for East Bend (20 mph)");
        }
    }else{
        // Pine Creek Sawmill (-1100, -18450)
        if(InPineCreekYard(loc) || (loc.Y<-14400. && loc.X>=-5500. && loc.X<=6500.)){
            distCm=FVector2D::Distance(FVector2D(loc.X,loc.Y),FVector2D(-1100.,-18450.));
            RouteGuideText=isLoading
                ? TEXT("Pull into Pine Creek Lumber Bay & press E to load")
                : TEXT("Pull into Pine Creek Lumber Bay & press E to unload");
        }else if(onCutoff){
            distCm=fabs(loc.Y+2.*Radius)+fabs(55200.-(-1100.))+4450.;
            RouteGuideText=TEXT("South on VT 14 Cutoff -> West on US 2 to Pine Creek");
        }else if(loc.Y<=-Radius && loc.X<=Last){
            distCm=FMath::Abs(loc.X-(-1100.))+4450.;
            if(loc.X>6200.) RouteGuideText=TEXT("West on US 2 -> Left into Pine Creek Sawmill");
            else RouteGuideText=TEXT("Loop back for Pine Creek Sawmill");
        }else if(loc.X>Last){
            const double ang=FMath::Clamp(atan2(loc.X-Last,loc.Y+Radius),0.,PI);
            distCm=(PI-ang)*Radius+(Last-(-1100.))+4450.;
            RouteGuideText=TEXT("Hold 20 mph through East Bend -> West to Pine Creek");
        }else{
            if(loc.X<=55600. && (isLoading || !Career.ActiveJob.HeavyRouteOnly)){
                distCm=FMath::Max(0.,55200.-loc.X)+2.*Radius+fabs(55200.-(-1100.))+4450.;
                RouteGuideText=TEXT("East on US 2 -> VT 14 Cutoff South -> West to Pine Creek");
            }else{
                distCm=FMath::Max(0.,Last-loc.X)+PI*Radius+(Last-(-1100.))+4450.;
                RouteGuideText=TEXT("East on US 2 -> East Bend -> West to Pine Creek Sawmill");
            }
        }
    }

    if(Career.Stage==EJobStage::Loaded && Career.ActiveJob.HeavyRouteOnly &&
       loc.X>=46000. && loc.X<=56000. && loc.Y>-2000.){
        RouteGuideText=TEXT("Heavy load (>72k lb): Stay on US 2 East (skip VT 14 Cutoff)");
    }

    RouteRemainingMi=FMath::Max(0.,distCm/CmPerMile);
}

// Rear bogie bicycle model + articulated 48-ft dry van (L_t = 11.20 m) in SI units.
// Drive force is capped by traction at launch and available power once moving.
static bool NearOverlookLoop(V p)
{
    // Same forgiving 4 m margin the other yards and pull-offs get around their drivable area.
    return OnOverlookLoop(p) || OnOverlookLoop(p+V(400,0,0)) || OnOverlookLoop(p-V(400,0,0)) ||
        OnOverlookLoop(p+V(0,400,0)) || OnOverlookLoop(p-V(0,400,0));
}

void AHaulDriver::Advance(double dt,double gas,double brake,double turn)
{
    if(!bSuspendUpkeep && Career.FuelLiters<=0.001){
        if(!FuelEmpty){
            FuelEmpty=true;
            Ignition=false;
            Message(TEXT("Out of diesel   /   Press B for roadside recovery"));
        }
        Ignition=false;
        gas=0.;
    }else if(!bSuspendUpkeep){
        FuelEmpty=false;
    }

    const double v=fabs(Speed);
    const V dir(cos(Heading),sin(Heading),0);
    CurrentSurface=SurfaceAt(Rear+dir*323.);
    const bool asphalt=CurrentSurface==ESurface::Asphalt || CurrentSurface==ESurface::BridgeSeam;
    const bool gravel=CurrentSurface==ESurface::Gravel;
    const bool isRain=Career.Weather==EWeatherType::Rain;
    const double wetGrip=(isRain && asphalt)?0.84:1.0;
    const double mass=CurrentMassKg();
    CurrentGrossKg=mass;
    const double latGrip=asphalt?(3.45*(isRain?0.92:1.0)):(gravel?2.65:2.1);
    const double lock=FMath::Min(.655,atan(5.55*latGrip/FMath::Max(1.,v*v)));
    const double steerFeel=(Testing || CheckKeys)?1.:Career.SteeringFactor();
    Steer=FMath::FInterpConstantTo(Steer,lock*turn,dt,(fabs(turn)>.01?.79:1.12)*(.28+lock)*steerFeel);
    const double slope=(Elevation(Rear.X+555*dir.X)-Elevation(Rear.X))/555.;
    constexpr double ratios[]={0,13.0,8.1,5.25,3.43,2.29,1.55,1.08,.81};
    const double shaft=v*3.75*60/(2.*PI*.52);
    ShiftTime=FMath::Max(0.,ShiftTime-dt);
    const double downRpm=(gas>.5 && slope>.025)?1100.:975.;
    if(!Reverse && Ignition && ShiftTime<=0){
        if(Gear<8 && shaft*ratios[Gear]>1780){++Gear;ShiftTime=.36;}
        else if(Gear>1 && shaft*ratios[Gear]<downRpm){--Gear;ShiftTime=.23;}
    }
    const double ratio=Reverse?10.:ratios[Gear];
    if(!Ignition || Parked || brake>.08) gas=0;
    const double target=Ignition?FMath::Clamp(FMath::Max(625.+gas*505.,shaft*ratio),625.,2150.):0.;
    Rpm=FMath::FInterpTo(Rpm,target,dt,7.);
    const double limit=Reverse?4.2:30.5;
    const double powerFactor=bSuspendUpkeep?1.:Career.PowerFactor();
    const double brakeFactor=bSuspendUpkeep?1.:Career.BrakeFactor();
    const double torque=1680.*powerFactor*FMath::Clamp(1.-fabs(Rpm-1350)*.00038,.62,1.);
    const double baseTraction=TrailerAttached?(TrailerLoaded?35000.:26500.):17500.;
    const double surfaceTraction=asphalt?wetGrip:(gravel?.72:.62);
    const double drive=gas*FMath::Min(baseTraction*surfaceTraction,torque*ratio*3.75*.86/.52)
        *FMath::Clamp((limit-v)*1.2,0.,1.)*(ShiftTime>.04?.08:1.);
    const double aeroArea=TrailerAttached?5.2:3.9;
    const double rollRes=asphalt?.098:(gravel?.36:.54);
    const double engBrake=(Ignition && gas<.01)?(.19*8620./mass):0.;
    const double drag=aeroArea*v*v/mass+rollRes+engBrake;
    const double baseBrake=TrailerAttached?(TrailerLoaded?3.40:4.55):5.15;
    const double brakeDecel=baseBrake*brakeFactor*(asphalt?wetGrip:(gravel?.72:.63));
    double pending=Speed+dt*(drive*(Reverse?-1:1)/mass-9.81*slope);
    const double loss=dt*(drag+FMath::Max(brake*brakeDecel,Parked?6.:0.));
    pending=FMath::Sign(pending)*FMath::Max(0.,fabs(pending)-loss);
    if(fabs(pending)<.024 && gas==0 && fabs(slope)<.014) pending=0;
    double accel=(pending-Speed)/dt;
    Speed=pending;
    if(CurrentSurface==ESurface::BridgeSeam && v>2.){
        Shake=FMath::Max(Shake,.22*FMath::Min(v/10.,1.));
    }
    if(Ignition){
        AirPressure=FMath::Min(1.0,AirPressure+dt*(0.045+0.04*FMath::Clamp((Rpm-625.)/1200.,0.,1.)));
    }
    const double yawRate=Speed*tan(Steer)/5.55;
    const double nextHeading=Heading+yawRate*dt;
    const V ahead(cos(nextHeading),sin(nextHeading),0);
    const V next=Rear+(dir+ahead)*50.*Speed*dt;
    double nextTrailerHeading=TrailerHeading;
    double phi=0.,nextPhi=0.;
    bool jackknifeStop=false;
    if(TrailerAttached){
        phi=FMath::UnwindRadians(Heading-TrailerHeading);
        const double trailerYawRate=Speed*sin(phi)/11.20;
        nextTrailerHeading=TrailerHeading+trailerYawRate*dt;
        nextPhi=FMath::UnwindRadians(nextHeading-nextTrailerHeading);
        JackknifeWarning=fabs(nextPhi)>FMath::DegreesToRadians(58.);
        if(fabs(nextPhi)>FMath::DegreesToRadians(78.) && Speed<0 && fabs(nextPhi)>=fabs(phi)){
            jackknifeStop=true;
        }
    }else{
        JackknifeWarning=false;
    }
    auto checkDisc=[&](V p,double rad){
        const double endX=p.X-FMath::Clamp(p.X,First,Last);
        if(endX!=0 && hypot(endX,p.Y+Radius)>7440) return true;
        const bool inMillhaven=p.X>-9900 && p.X<9000 && p.Y>0 && p.Y<5500;
        const bool inRiverton=p.X>55600 && p.X<67400 && p.Y<-2*Radius && p.Y>-2*Radius-5800;
        const bool inPineCreek=InPineCreekYard(p) || (p.X>-5500 && p.X<6500 && p.Y<=-2*Radius && p.Y>-2*Radius-5700);
        const bool inRoadside=InRoadsideEventZone(p) || (p.X>=9800 && p.X<=15200 && p.Y>=-16000 && p.Y<=-14000);
        const bool onCutoff=OnRidgeCutoff(p) || OnCutoffBridge(p) || (p.Y<=500 && p.Y>=-2*Radius-500 && fabs(p.X-55200)<620);
        if(RoadDistance(p.X,p.Y)>1850 && !inMillhaven && !inRiverton && !inPineCreek && !inRoadside && !onCutoff && !NearOverlookLoop(p)) return true;
        const double radSq=rad*rad;
        for(const auto& bounds:Obstacles){
            if(bounds.ComputeSquaredDistanceToPoint(FVector2D(p.X,p.Y))<radSq) return true;
        }
        return false;
    };
    bool hitStatic=false;
    bool hitTraffic=false;
    if(!jackknifeStop){
        // Overlapping discs cover tractor bumper to rear frame, plus 6 discs along the 48-ft trailer.
        auto testDisc=[&](V p,double rad){
            if(checkDisc(p,rad)){ hitStatic=true; return true; }
            if(CheckTrafficOverlap(p,rad)){ hitTraffic=true; return true; }
            return false;
        };
        for(int i=0;i<5 && !hitStatic && !hitTraffic;i++){
            testDisc(next+ahead*(i*169.-107.),121.);
        }
        if(!hitStatic && !hitTraffic && TrailerAttached){
            const V trailerAhead(cos(nextTrailerHeading),sin(nextTrailerHeading),0);
            for(int i=0;i<6 && !hitStatic && !hitTraffic;i++){
                testDisc(next-trailerAhead*(i*250.-30.),126.);
            }
        }
    }
    const bool hit=hitStatic || hitTraffic;
    double stepDist=0.;
    if(jackknifeStop){
        Speed=0;
        Message(TEXT("Jackknife limit   /   pull forward to straighten"));
    }else if(hit){
        if(v>.5) Shake=.6;
        if(!bSuspendUpkeep && v>1.5) Career.ApplyImpactWear(v);
        Speed=0;
        Message(hitTraffic
            ? TEXT("Traffic collision   /   back away or press B to recover")
            : TEXT("Obstruction   /   back away or press R to reset"));
    }else{
        stepDist=fabs(Speed)*dt;
        Rear=next; Heading=nextHeading;
        Distance+=stepDist;
        WheelAngle+=Speed/.52*dt;
        if(TrailerAttached){
            TrailerPos=next;
            TrailerHeading=nextTrailerHeading;
            TrailerWheelAngle+=Speed*cos(phi)/.52*dt;
            TrailerPitch=atan2(Elevation(TrailerPos.X)-Elevation(TrailerPos.X-1120.*cos(TrailerHeading)),1120.);
            ArticulationDeg=FMath::RadiansToDegrees(FMath::UnwindRadians(Heading-TrailerHeading));
        }else{
            ArticulationDeg=0;
        }
    }
    if(!bSuspendUpkeep && (Ignition || stepDist>0.)){
        Career.ConsumeFuelAndWear(stepDist,Ignition?gas:0.,mass,dt);
        if(Career.FuelLiters<=0.001 && !FuelEmpty){
            FuelEmpty=true;
            Ignition=false;
            Message(TEXT("Out of diesel   /   Press B for roadside recovery"));
        }
    }
    OverweightWearCooldown=FMath::Max(0.,OverweightWearCooldown-dt);
    const V cabPos=Rear+V(cos(Heading),sin(Heading),0)*323.;
    if((OnCutoffBridge(cabPos) || OnCutoffBridge(Rear)) && CurrentGrossKg>32700.){
        OverweightBridgeWarning=true;
        if(OverweightWearCooldown<=0.){
            Message(TEXT("OVERWEIGHT ON VT 14 BRIDGE (72,000 LB LIMIT)   /   USE US 2 VALLEY"));
            if(!bSuspendUpkeep){
                Career.Wear=FMath::Clamp(Career.Wear+0.025,0.,1.);
            }
            OverweightWearCooldown=3.0;
        }
    }else{
        OverweightBridgeWarning=false;
    }
    BodyPitch=FMath::FInterpTo(BodyPitch,accel*.17,dt,5.);
    BodyRoll=FMath::FInterpTo(BodyRoll,-yawRate*Speed*.62,dt,5.);
    Shake=FMath::Max(0.,Shake-dt*2.);
}

void AHaulDriver::UpdateView(double dt)
{
    V dir(cos(Heading),sin(Heading),0);
    double rearZ=Elevation(Rear.X);
    double pitch=atan2(Elevation(Rear.X+555*dir.X)-rearZ,555.);
    V loc=Rear+dir*323.;
    loc.Z=rearZ+323.*tan(pitch);
    SetActorLocationAndRotation(loc,FRotator(FMath::RadiansToDegrees(pitch),FMath::RadiansToDegrees(Heading),0));
    UpdateTrailerVisuals(dt);
    for(int j=0;j<Wheels.Num();j++)
        if(Wheels[j]) Wheels[j]->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(WheelAngle),j<2?FMath::RadiansToDegrees(Steer):0.,0));
    if(Steering) Steering->SetRelativeRotation(FRotator(-27,0,Steer*920));
    if(SpeedNeedle) SpeedNeedle->SetRelativeRotation(FRotator(0,0,-124+fabs(Speed)*2.23694*3.05));
    if(RevNeedle) RevNeedle->SetRelativeRotation(FRotator(0,0,-124+Rpm*.1));
    if(FuelNeedle){
        const double fuelFrac=FMath::Clamp(Career.FuelLiters/FMath::Max(1.,Career.FuelCapacityLiters),0.,1.);
        FuelNeedle->SetRelativeRotation(FRotator(0,0,-124.+fuelFrac*248.));
    }
    if(TempNeedle){
        const double condFrac=FMath::Clamp(1.0-Career.Wear,0.,1.);
        TempNeedle->SetRelativeRotation(FRotator(0,0,-124.+condFrac*248.));
    }
    if(AirNeedle){
        AirNeedle->SetRelativeRotation(FRotator(0,0,-124.+FMath::Clamp(AirPressure,0.,1.)*248.));
    }
    const double surfaceRumble=CurrentSurface==ESurface::Gravel?.55:(CurrentSurface==ESurface::Dirt?.95:.15);
    double rumble=surfaceRumble*FMath::Min(fabs(Speed)/7.,1.)*sin(Distance*2.1);
    if(Outside){
        FRotator orbit(-15+Tilt,Pan,0);
        const V pivot=TrailerAttached?V(-540,0,180):V(-35,0,147);
        const double arm=TrailerAttached?1950.:1340.;
        Camera->SetRelativeLocationAndRotation(pivot-orbit.Vector()*arm,orbit);
        Camera->SetFieldOfView(72);
    }else{
        Camera->SetRelativeLocationAndRotation(V(-55,-54,254+rumble+Shake*3.),FRotator(-7+Tilt+BodyPitch,Pan,BodyRoll));
        Camera->SetFieldOfView(90);
    }
    MirrorTime-=dt;
    if(!Outside && MirrorTime<=0 && Mirror){
        SideView->CaptureScene(); PassengerView->CaptureScene(); MirrorTime=1./30.;
    }
}

void AHaulDriver::UpdateSound(double gas,double brake)
{
    if(LastBrake && brake<.1){
        Hiss=1.;
        AirPressure=FMath::Max(0.35,AirPressure-0.055);
    }
    LastBrake=brake>.1;
    // Six cylinders, four-stroke. Synthesize harmonics continuously across audio blocks.
    int count=(4800-Diesel->GetAvailableAudioByteCount())/2;
    if(count<128)return;
    const double massLoad=FMath::Clamp((CurrentGrossKg-8620.)/23590.,0.,1.);
    const double targetLoad=gas*(1.+.38*massLoad);
    const double lowHarm=.20+.14*massLoad;
    const double gritGain=CurrentSurface==ESurface::Gravel?.018:(CurrentSurface==ESurface::Dirt?.012:.006);
    const double gravelNoise=CurrentSurface==ESurface::Gravel?.0045:0.;
    const double rainGain=(Career.Weather==EWeatherType::Rain)?(Outside?0.022:0.036):0.;
    TArray<int16> pcm;pcm.SetNumUninitialized(count);
    for(int i=0;i<count;i++){
        SoundRPM+=(Rpm-SoundRPM)*.0012;
        SmoothedLoad+=(targetLoad-SmoothedLoad)*.0006;
        Phase=fmod(Phase+2*PI*SoundRPM/60./24000.,4*PI);
        double noise=Noise.FRand()*2.-1.;
        Wind+=(noise-Wind)*.12;
        RainNoise+=(noise-RainNoise)*.24;
        double motor=(sin(Phase*3)+.39*sin(Phase*6)+.26*sin(Phase*9)+.13*sin(Phase*12)+lowHarm*sin(Phase*1.5))
            *(.75+.15*cos(Phase*.5)+.1*Wind);
        double output=motor*(.13+.13*SmoothedLoad)*FMath::Min(1.,SoundRPM/600.)+
            Wind*fabs(Speed)*gritGain+noise*fabs(Speed)*gravelNoise+noise*.072*Hiss+RainNoise*rainGain;
        Hiss*=.99966;
        pcm[i]=(int16)(FMath::Clamp(output,-.97,.97)*32767);
    }
    Diesel->QueueAudio(reinterpret_cast<uint8*>(pcm.GetData()),count*2);
}

void AHaulDriver::Tick(float dt)
{
    Super::Tick(dt);
    APlayerController* pc=Cast<APlayerController>(GetController());
    if(!pc)return;
    if(CheckKeys){ TestKeys(pc); dt=1.f/60; }
    auto key=[pc](FKey k){return pc->IsInputKeyDown(k);};
    auto press=[pc](FKey k){return pc->WasInputKeyJustPressed(k);};
    auto axis=[pc](FKey k)->double{return pc->GetInputAnalogKeyState(k);};

    if(Testing){TestDrive();return;}

    UpdateRadio(dt);

    NoticeTime=FMath::Max(0.,NoticeTime-dt);
    Career.LastReceipt.ShowTimer=FMath::Max(0.,Career.LastReceipt.ShowTimer-dt);

    // Close Freight Board / Garage before Escape toggles the pause/controls screen.
    if(ShowBoard){
        if(press(EKeys::Escape) || press(EKeys::J) || press(EKeys::Gamepad_Special_Left)){
            ShowBoard=false;
            if(EngineAudio) EngineAudio->SetPaused(false);
            return;
        }
        if(press(EKeys::Tab) || press(EKeys::Right) || press(EKeys::Gamepad_RightShoulder)){
            BoardTab=(BoardTab+1)%3;
        }else if(press(EKeys::Left) || press(EKeys::Gamepad_LeftShoulder)){
            BoardTab=(BoardTab+2)%3;
        }
        if(press(EKeys::B)){
            ShowBoard=false;
            if(EngineAudio) EngineAudio->SetPaused(false);
            HandleRecovery();
            return;
        }
        if(BoardTab==0){
            int32 offerPick=-1;
            if(press(EKeys::One) || press(EKeys::NumPadOne)) offerPick=0;
            else if(press(EKeys::Two) || press(EKeys::NumPadTwo)) offerPick=1;
            else if(press(EKeys::Three) || press(EKeys::NumPadThree)) offerPick=2;
            else if(press(EKeys::Four) || press(EKeys::NumPadFour)) offerPick=3;
            if(offerPick>=0){
                SelectedOffer=offerPick;
                FString msg;
                if(Career.AcceptOffer(offerPick,msg)){
                    bBridgeCheckpointSaved=false;
                    SaveCareerCheckpoint();
                    UpdateRouteGuide();
                    ShowBoard=false;
                    if(EngineAudio) EngineAudio->SetPaused(false);
                }
                Message(msg);
            }else if(press(EKeys::X)){
                FString msg;
                if(Career.CancelActiveJob(msg)){
                    TrailerLoaded=false;
                    CurrentGrossKg=CurrentMassKg();
                    bBridgeCheckpointSaved=false;
                    UpdateTrailerVisuals(0);
                    UpdateRouteGuide();
                    SaveCareerCheckpoint();
                }
                Message(msg);
            }
        }else if(BoardTab==1){
            const V loc=GetActorLocation();
            const bool inService=InMillhavenServiceBay(loc);
            const bool p1=press(EKeys::One) || press(EKeys::NumPadOne);
            const bool p2=press(EKeys::Two) || press(EKeys::NumPadTwo);
            const bool p3=press(EKeys::Three) || press(EKeys::NumPadThree);
            const bool p4=press(EKeys::Four) || press(EKeys::NumPadFour);
            const bool p5=press(EKeys::Five) || press(EKeys::NumPadFive);
            const bool p6=press(EKeys::Six) || press(EKeys::NumPadSix);
            if(p1 || p2 || p3 || p4 || p5 || p6){
                if(!inService){
                    Message(TEXT("Drive to Millhaven Diesel & Service bay to service truck"));
                }else{
                    FString msg;
                    bool changed=false;
                    if(p1){
                        changed=Career.Refuel(msg);
                        if(changed) FuelEmpty=false;
                    }else if(p2){
                        changed=Career.Repair(msg);
                    }else if(p3){
                        changed=Career.BuyUpgrade(EUpgradeId::Turbo,msg);
                    }else if(p4){
                        changed=Career.BuyUpgrade(EUpgradeId::HeavyBrakes,msg);
                    }else if(p5){
                        changed=Career.BuyUpgrade(EUpgradeId::AuxTanks,msg);
                    }else if(p6){
                        changed=Career.Repaint(msg);
                        if(changed) ApplyCabPaint();
                    }
                    if(changed){
                        SaveCareerCheckpoint();
                        UpdateView(0);
                    }
                    Message(msg);
                }
            }
        }else{
            // Options work anywhere. The settings are written to the save without moving the safe checkpoint.
            bool changed=true;
            if(press(EKeys::One) || press(EKeys::NumPadOne)){
                Message(FString::Printf(TEXT("Steering feel: %s"),*FCareerState::SteeringFeelName(Career.CycleSteeringFeel())));
            }else if(press(EKeys::Two) || press(EKeys::NumPadTwo)){
                Career.UseKmh=!Career.UseKmh;
                Message(Career.UseKmh?TEXT("Speed units: km/h"):TEXT("Speed units: mph"));
            }else if(press(EKeys::Three) || press(EKeys::NumPadThree)){
                const int32 volume=Career.CycleRadioVolume();
                Message(volume>0
                    ? FString::Printf(TEXT("Radio volume: %d of %d"),volume,MaxRadioVolume)
                    : FString(TEXT("Radio volume: muted")));
            }else{
                changed=false;
            }
            if(changed && !Testing && !CheckKeys) Career.SaveAtomic(SavePath);
        }
        return;
    }

    if(press(EKeys::Escape)||press(EKeys::Gamepad_Special_Right)||press(EKeys::F1)){
        ShowHelp=!ShowHelp;
        if(EngineAudio) EngineAudio->SetPaused(ShowHelp);
    }
    if(ShowHelp){
        if(press(EKeys::Q)) UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);
        return;
    }

    if(press(EKeys::J)||press(EKeys::Gamepad_Special_Left)){
        if(fabs(Speed)>=0.35){
            Message(TEXT("Stop first to open Freight Board"));
        }else{
            const V loc=GetActorLocation();
            BoardTab=InMillhavenServiceBay(loc)?1:0;
            ShowBoard=true;
            if(EngineAudio) EngineAudio->SetPaused(true);
            return;
        }
    }

    if(press(EKeys::E)){ HandleContextAction(); if(ShowBoard) return; }
    if(press(EKeys::B)) HandleRecovery();

    if(press(EKeys::R)||press(EKeys::Gamepad_FaceButton_Top)){
        if(Career.Stage!=EJobStage::None){
            RestoreToCheckpoint(true);
            Message(TEXT("Recovered to last safe checkpoint   /   contract intact"));
        }else{
            ResetRig();
            Message(TEXT("Back at the line"));
        }
    }
    if(press(EKeys::V)||press(EKeys::Gamepad_FaceButton_Right)){
        if(fabs(Speed)>.35) Message(TEXT("Stop first to change direction"));
        else {Reverse=!Reverse; Gear=1; Speed=0; Message(Reverse?TEXT("Reverse selected"):TEXT("Drive selected"));}
    }
    if(press(EKeys::SpaceBar)||press(EKeys::Gamepad_FaceButton_Bottom)){
        Parked=!Parked; Hiss=1.;
        AirPressure=FMath::Max(0.35,AirPressure-0.08);
        Message(Parked?TEXT("Parking brake set"):TEXT("Parking brake released"));
    }
    if(press(EKeys::L)||press(EKeys::Gamepad_DPad_Up)) ToggleLoad();
    if(press(EKeys::T)||press(EKeys::Gamepad_DPad_Down)) ToggleHitch();
    if(press(EKeys::I)){
        if(fabs(Speed)<.25){
            if(!Ignition && Career.FuelLiters<=0.001){
                FuelEmpty=true;
                Message(TEXT("Out of diesel   /   Press B for roadside recovery"));
            }else{
                Ignition=!Ignition;
                Message(Ignition?TEXT("Engine started"):TEXT("Engine off   /   I to start"));
            }
        }else{
            Message(TEXT("Stop first to turn off the engine"));
        }
    }
    if(press(EKeys::C)||press(EKeys::Gamepad_FaceButton_Left)){Outside=!Outside;Pan=Tilt=0;}
    if(press(EKeys::M)){
        ShowMirror=!ShowMirror;
        SideView->FOVAngle=PassengerView->FOVAngle=ShowMirror?38.f:56.f;
        Message(ShowMirror?TEXT("Mirrors   /   Normal"):TEXT("Mirrors   /   Wide"));
    }
    if(press(EKeys::H))ShowHUD=!ShowHUD;
    if(press(EKeys::O)){
        Message(FString::Printf(TEXT("Radio: %s"),*FCareerState::RadioName(Career.CycleRadio())));
    }
    if(press(EKeys::K)){
        HeadlightsManualOverride=true;
        HeadlightsOn=!HeadlightsOn;
        UpdateAtmosphere(0);
        Message(HeadlightsOn?TEXT("Headlights ON"):TEXT("Headlights OFF"));
    }
    if(press(EKeys::G)){
        const uint8 nextW=(static_cast<uint8>(Career.Weather)+1)%3;
        Career.Weather=static_cast<EWeatherType>(nextW);
        UpdateAtmosphere(0);
        Message(FString::Printf(TEXT("Weather: %s"),*FCareerState::WeatherName(Career.Weather)));
    }
    if(press(EKeys::N)){
        double curH=fmod(Career.TimeOfDayHours,24.0);
        if(curH<0.0) curH+=24.0;
        const TCHAR* timeLabel=TEXT("10:30  Morning");
        if(curH<14.0){ Career.TimeOfDayHours=16.5; timeLabel=TEXT("16:30  Late Afternoon"); }
        else if(curH<18.0){ Career.TimeOfDayHours=19.1; timeLabel=TEXT("19:06  Dusk"); }
        else if(curH<21.0){ Career.TimeOfDayHours=21.8; timeLabel=TEXT("21:48  Night"); }
        else{ Career.TimeOfDayHours=10.5; timeLabel=TEXT("10:30  Morning"); }
        UpdateAtmosphere(0);
        Message(FString::Printf(TEXT("Time: %s"),timeLabel));
    }
    double turn=(key(EKeys::D)||key(EKeys::Right))-(key(EKeys::A)||key(EKeys::Left));
    const double stick=axis(EKeys::Gamepad_LeftX);
    if(fabs(stick)>.1)turn=FMath::Sign(stick)*pow((fabs(stick)-.1)/.9,1.6);
    double gas=key(EKeys::W)||key(EKeys::Up)?1.:axis(EKeys::Gamepad_RightTriggerAxis);
    double brake=key(EKeys::S)||key(EKeys::Down)?1.:axis(EKeys::Gamepad_LeftTriggerAxis);
    float mx=0,my=0;pc->GetInputMouseDelta(mx,my);
    double sx=axis(EKeys::Gamepad_RightX),sy=axis(EKeys::Gamepad_RightY);
    if(fabs(sx)>.12)Pan+=sx*dt*98;
    if(fabs(sy)>.12)Tilt+=sy*dt*73;
    if(key(EKeys::RightMouseButton)){Pan+=mx*1.75;Tilt+=my*1.75;}
    if(!Outside)Pan=FMath::Clamp(Pan,-126.,126.);
    Tilt=FMath::Clamp(Tilt,Outside?-51.:-48.,Outside?11.:44.);
    if(press(EKeys::F)||press(EKeys::MiddleMouseButton)||press(EKeys::Gamepad_RightThumbstick)){Pan=Tilt=0;}
    Remainder+=FMath::Min(dt,.125f);
    constexpr double step=1./120.;
    while(Remainder>=step){Advance(step,gas,brake,turn);Remainder-=step;}
    UpdateTraffic(FMath::Min(dt,.1f));
    UpdateView(dt);
    UpdateAtmosphere(dt);
    UpdateRouteGuide();
    UpdateSound(gas,brake);

    // En-route atomic checkpoint when crossing Riverton Bridge while hauling cargo.
    if(!Testing && !CheckKeys && Career.Stage==EJobStage::Loaded && !bBridgeCheckpointSaved){
        const V loc=GetActorLocation();
        if(loc.X>=68500. && loc.X<=73000. && loc.Y<-13000.){
            bBridgeCheckpointSaved=true;
            SaveCareerCheckpoint();
            Message(TEXT("Checkpoint saved   /   Riverton Bridge"));
        }
    }

    // Kettle Brook Overlook: slowing below 5 mph on the pad records the place once. It is never an objective.
    if(!Testing && !CheckKeys){
        const bool onPad=InOverlookZone(GetActorLocation()) || (TrailerAttached && InOverlookZone(GetTrailerCenter()));
        if(!onPad){
            OverlookPromptShown=false;
        }else if(!Career.OverlookDiscovered){
            if(fabs(Speed)*2.23694<5.){
                FString msg;
                if(Career.DiscoverOverlook(msg)){
                    Message(msg);
                    SaveCareerCheckpoint();
                }
            }else if(!OverlookPromptShown){
                OverlookPromptShown=true;
                Message(TEXT("Kettle Brook Overlook   /   Slow below 5 mph to take in the view"));
            }
        }
    }
}

void AHaulDriver::TestDrive()
{
    // In-engine smoke run. Fixed inputs only when started with -HaulCheck.
    ++Frame;
    auto snap=[&](const TCHAR* id){
        if(!FParse::Param(FCommandLine::Get(),TEXT("nullrhi"))) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString(id)+TEXT(".png"),true,false);
    };
    if(!ShowBoard) UpdateTraffic(1./60.);
    if(Frame==55)snap(TEXT("Cab"));
    if(Frame==64){Outside=true;Pan=137;Tilt=-1;}
    if(Frame==96)snap(TEXT("Tractor"));
    if(Frame==100){Outside=false;Pan=Tilt=0;bSuspendUpkeep=true;}
    if(Frame>=101 && Frame<821){
        for(int k=0;k<2;k++)Advance(1./120.,1,0,0);
        UpdateSound(1,0);
    }
    if(Frame==810)snap(TEXT("Climb"));
    if(Frame==821){
        const double peak=Speed;
        bool ok=Speed>11 && Gear>2 && fabs(Rear.Y-204)<1;
        for(int k=0;k<720;k++)Advance(1./120.,0,1,0);
        ok &= fabs(Speed)<.01;
        Reverse=true;
        for(int k=0;k<240;k++)Advance(1./120.,1,0,.5);
        ok &= Speed<-.8 && Heading<-.01;
        ResetRig();
        Parked=true;
        for(int k=0;k<120;k++)Advance(1./120.,1,0,0);
        ok &= Speed==0 && Distance==0;
        ok &= TestLoadComparison();
        const bool emptyCircuitOK=TestCircuit(false);
        const bool loadedCircuitOK=TestCircuit(true);
        const bool circuitOK=emptyCircuitOK && loadedCircuitOK;
        UE_LOG(LogTemp,Display,TEXT("HAUL_CIRCUIT %s empty=%d loaded=%d"),circuitOK?TEXT("PASS"):TEXT("FAIL"),emptyCircuitOK?1:0,loadedCircuitOK?1:0);
        ok &= circuitOK;
        bSuspendUpkeep=false;
        const bool careerTrafficOK=TestCareerAndUpkeep();
        ok &= careerTrafficOK;
        const bool worldSysOK=TestRegionalAndWorldSystems();
        ok &= worldSysOK;
        const bool milestone6OK=TestMilestone6();
        ok &= milestone6OK;
        UE_LOG(LogTemp,Display,TEXT("HAUL_TEST %s peak %.1f mph brake reverse steer reset hold"),ok?TEXT("PASS"):TEXT("FAIL"),peak*2.23694);
        Career.ResetNewCareer();
        Career.Weather=EWeatherType::Clear;
        Career.TimeOfDayHours=10.5;
        HeadlightsManualOverride=false;
        TrailerLoaded=false;
        ResetRig();
        UpdateAtmosphere(0);
        NoticeTime=0;
        Outside=true;Pan=-29;
    }
    if(Frame==870)snap(TEXT("Chase"));
    if(Frame==874){ResetRig();Outside=false;Pan=61;}
    if(Frame==912)snap(TEXT("Passenger"));
    if(Frame==915){
        Pan=0;Rear=V(72500,204,0);TrailerPos=Rear;Heading=TrailerHeading=TrailerPitch=0;
        Speed=9;Gear=5;Rpm=1420;
    }
    if(Frame==957)snap(TEXT("Bend"));
    if(Frame==960){
        Career.ResetNewCareer();
        TrailerLoaded=true;
        ResetRig();
        DoorTimer=1.0;
        Outside=true;Pan=-20;Tilt=10;
    }
    if(Frame>960 && Frame<=985) DoorTimer=1.0;
    if(Frame==985)snap(TEXT("TrailerLoaded"));

    // Milestone 2 & 3 visual verification captures: ServiceStation, FreightBoard, ServiceGarage, RivertonMill
    if(Frame==990){
        Career.ResetNewCareer();
        TrailerLoaded=false;
        ResetRig();
        Rear=V(-1500,4350,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=TrailerPitch=0;
        DoorTimer=0;
        NoticeTime=0;
        Outside=true;Pan=138;Tilt=10;
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1015)snap(TEXT("ServiceStation"));
    if(Frame==1020){
        Outside=false;Pan=0;Tilt=0;
        ShowBoard=true;BoardTab=0;NoticeTime=0;
    }
    if(Frame==1040)snap(TEXT("FreightBoard"));
    if(Frame==1044){
        ShowBoard=true;BoardTab=1;NoticeTime=0;
    }
    if(Frame==1058)snap(TEXT("ServiceGarage"));
    if(Frame==1062){
        ShowBoard=false;
        Career.ResetNewCareer();
        FString msg;
        Career.AcceptOffer(0,msg);
        Career.TryLoadAtOrigin(true,true,true,msg);
        TrailerAttached=true;
        TrailerLoaded=true;
        ResetRig();
        Rear=V(62800,-18600,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=PI;
        TrailerPitch=0;
        DoorTimer=0;
        NoticeTime=0;
        Outside=true;Pan=142;Tilt=-4;
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1092)snap(TEXT("RivertonMill"));

    // Milestone 4 & 5 visual verification captures: PineCreekMill, RidgeCutoff, RainDrive, DuskHeadlights
    if(Frame==1096){
        ShowBoard=false;
        Career.ResetNewCareer();
        Career.Weather=EWeatherType::Clear;
        Career.TimeOfDayHours=10.5;
        HeadlightsManualOverride=false;
        FString msg;
        Career.AcceptOffer(3,msg);
        Career.TryLoadAtFacility(EFacilityId::PineCreek,true,true,msg);
        TrailerAttached=true;
        TrailerLoaded=true;
        ResetRig();
        Rear=V(-600,-18450,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=PI;
        TrailerPitch=0;
        DoorTimer=0;
        NoticeTime=0;
        Outside=true;Pan=142;Tilt=-5;
        UpdateAtmosphere(0);
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1122)snap(TEXT("PineCreekMill"));

    if(Frame==1126){
        Career.ResetNewCareer();
        Career.Weather=EWeatherType::Clear;
        Career.TimeOfDayHours=10.5;
        HeadlightsManualOverride=false;
        FString msg;
        Career.AcceptOffer(1,msg);
        Career.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
        TrailerAttached=true;
        TrailerLoaded=true;
        ResetRig();
        Rear=V(52600,204,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=0;
        TrailerPitch=0;
        Speed=8.5;Gear=5;Rpm=1400;
        DoorTimer=0;
        NoticeTime=0;
        Outside=true;Pan=-12;Tilt=-7;
        UpdateAtmosphere(0);
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1152)snap(TEXT("RidgeCutoff"));

    if(Frame==1156){
        Career.ResetNewCareer();
        Career.Weather=EWeatherType::Rain;
        Career.TimeOfDayHours=14.0;
        HeadlightsManualOverride=false;
        WiperPhase=0.0;
        TrailerAttached=true;
        TrailerLoaded=false;
        ResetRig();
        Rear=V(24000,204,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=0;
        TrailerPitch=0;
        Speed=11.5;Gear=5;Rpm=1480;
        DoorTimer=0;
        NoticeTime=0;
        Outside=false;Pan=0;Tilt=0;
        UpdateAtmosphere(0);
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1188)snap(TEXT("RainDrive"));

    if(Frame==1192){
        Career.ResetNewCareer();
        Career.Weather=EWeatherType::Clear;
        Career.TimeOfDayHours=19.35;
        HeadlightsManualOverride=false;
        TrailerAttached=true;
        TrailerLoaded=false;
        ResetRig();
        Rear=V(74400,-14204,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=PI;
        TrailerPitch=0;
        Speed=9.0;Gear=5;Rpm=1380;
        DoorTimer=0;
        NoticeTime=0;
        Outside=false;Pan=0;Tilt=0;
        UpdateAtmosphere(0);
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1222)snap(TEXT("DuskHeadlights"));

    if(Frame==1226){
        Career.Weather=EWeatherType::Clear;
        Career.TimeOfDayHours=10.5;
        HeadlightsManualOverride=false;
        UpdateAtmosphere(0);
    }

    // Milestone 6 visual verification captures: OverlookApproach, Overlook, OverlookView, Options
    if(Frame==1230){
        Career.ResetNewCareer();
        Career.Radio=ERadioStation::NorthCountryAM;
        TrailerAttached=true;
        TrailerLoaded=false;
        ResetRig();
        Rear=V(26200,204,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=0;
        TrailerPitch=0;
        Speed=9.0;Gear=5;Rpm=1380;
        NoticeTime=0;
        Outside=false;Pan=0;Tilt=0;
        UpdateView(0);
        UpdateRouteGuide();
    }
    if(Frame==1260)snap(TEXT("OverlookApproach"));
    if(Frame==1264){
        Career.CabPaint=1;
        ApplyCabPaint();
        Rear=V(34750,1200,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=0;
        TrailerPitch=0;
        Speed=0;Gear=1;Rpm=625;Parked=true;
        NoticeTime=0;
        Outside=true;Pan=-40;Tilt=-6;
        UpdateView(0);
    }
    if(Frame==1294)snap(TEXT("Overlook"));
    if(Frame==1298){Outside=false;Pan=78;Tilt=0;UpdateView(0);}
    if(Frame==1328)snap(TEXT("OverlookView"));
    if(Frame==1332){Pan=0;ShowBoard=true;BoardTab=2;NoticeTime=0;}
    if(Frame==1350)snap(TEXT("Options"));
    if(Frame==1354){
        ShowBoard=false;
        Career.ResetNewCareer();
        ApplyCabPaint();
    }
    if(Frame==1360)FPlatformMisc::RequestExit(false);
    UpdateAtmosphere(1./60.);
    UpdateView(1./60.);
    UpdateRouteGuide();
}

bool AHaulDriver::TestCareerAndUpkeep()
{
    const FString testPath=FPaths::ProjectSavedDir()/TEXT("TestCareerSave.json");
    const FString testBak=testPath+TEXT(".bak");
    const FString testTmp=testPath+TEXT(".tmp");
    auto cleanupFiles=[&](){
        IFileManager::Get().Delete(*testPath,false,true,true);
        IFileManager::Get().Delete(*testBak,false,true,true);
        IFileManager::Get().Delete(*testTmp,false,true,true);
    };
    cleanupFiles();

    FString msg,status;

    // Test 1: Accept job #1 -> load at Millhaven Load Bay -> atomic save -> reload into fresh state
    FCareerState c;
    c.ResetNewCareer();
    bool t1=(c.Offers.Num()>=3 && c.Cash==850 && c.Stage==EJobStage::None);
    t1 &= c.AcceptOffer(0,msg);
    t1 &= (c.Stage==EJobStage::Accepted && c.ActiveJob.Id>0 && c.ActiveJob.CargoMassKg>10000.);
    const bool inLoadBay=InMillhavenLoadBay(V(3850,4150,0));
    t1 &= inLoadBay;
    t1 &= c.TryLoadAtOrigin(true,inLoadBay,true,msg);
    t1 &= (c.Stage==EJobStage::Loaded);
    c.RecordCheckpoint(V(3850,4150,0),0.15,V(3850,4150,0),0.15,true,true);
    t1 &= c.SaveAtomic(testPath);

    FCareerState loaded;
    t1 &= loaded.LoadWithFallback(testPath,status);
    t1 &= (loaded.Cash==c.Cash && loaded.Stage==EJobStage::Loaded &&
           loaded.ActiveJob.Id==c.ActiveJob.Id &&
           loaded.ActiveJob.CargoName==c.ActiveJob.CargoName &&
           fabs(loaded.ActiveJob.CargoMassKg-c.ActiveJob.CargoMassKg)<0.1 &&
           FVector2D::Distance(FVector2D(loaded.SafeRear),FVector2D(3850,4150))<0.5 &&
           loaded.SafeLoaded && loaded.SafeTrailerAttached);

    // Test 2: Unload at Riverton Reverse Bay -> BasePay + ReverseBonus -> reject second unload (double-pay guard)
    const bool inRevBay=InRivertonReverseBay(V(58500,-18250,0));
    const int32 cashBefore1=loaded.Cash;
    const int32 expectedPay1=loaded.ActiveJob.BasePay+loaded.ActiveJob.ReverseBonus;
    const int32 settledId1=loaded.ActiveJob.Id;
    bool t2=inRevBay && !InRivertonPullBay(V(58500,-18250,0));
    t2 &= loaded.TryUnloadAtDestination(true,false,inRevBay,true,msg);
    t2 &= (loaded.Cash==cashBefore1+expectedPay1 && loaded.Stage==EJobStage::None &&
           loaded.CompletedJobs==1 && loaded.SettledJobIds.Contains(settledId1) &&
           loaded.LastReceipt.UsedReverseBay && loaded.LastReceipt.TotalPaid==expectedPay1);
    const bool secondRejected=!loaded.TryUnloadAtDestination(true,false,true,true,msg);
    t2 &= secondRejected && (loaded.Cash==cashBefore1+expectedPay1);
    // Explicit double-pay guard check on already-settled JobId
    FCareerState dupCheck=loaded;
    dupCheck.Stage=EJobStage::Loaded;
    dupCheck.ActiveJob.Id=settledId1;
    t2 &= !dupCheck.TryUnloadAtDestination(true,true,false,true,msg) && (dupCheck.Cash==loaded.Cash);
    t2 &= loaded.SaveAtomic(testPath);

    // Test 3: Complete a SECOND job in the same session without restarting (pull-through bay -> base pay)
    bool t3=(loaded.Offers.Num()>=3);
    const int32 cashBefore2=loaded.Cash;
    t3 &= loaded.AcceptOffer(1,msg);
    t3 &= (loaded.ActiveJob.Id!=settledId1);
    t3 &= loaded.TryLoadAtOrigin(true,InMillhavenLoadBay(V(3850,4150,0)),true,msg);
    const bool inPullBay=InRivertonPullBay(V(63400,-18600,0));
    const int32 expectedPay2=loaded.ActiveJob.BasePay;
    t3 &= inPullBay;
    t3 &= loaded.TryUnloadAtDestination(true,inPullBay,false,true,msg);
    t3 &= (loaded.Cash==cashBefore2+expectedPay2 && loaded.CompletedJobs==2 &&
           loaded.Stage==EJobStage::None && !loaded.LastReceipt.UsedReverseBay);
    // Save twice so .bak holds the valid 2-job career state before corruption test
    t3 &= loaded.SaveAtomic(testPath);
    t3 &= loaded.SaveAtomic(testPath);

    // Test 4: Corrupt main save with garbage -> verify LoadWithFallback recovers from .bak
    bool t4=FFileHelper::SaveStringToFile(TEXT("{ CORRUPT_SAVE_DATA !!! not valid json"),*testPath);
    FCareerState recovered;
    FString recStatus;
    t4 &= recovered.LoadWithFallback(testPath,recStatus);
    t4 &= (recovered.CompletedJobs==2 && recovered.Cash==loaded.Cash &&
           recovered.SettledJobIds.Contains(settledId1));

    // Test 5: Fuel burn, Refuel, Impact wear, Repair, Turbocharger, Heavy Air Brakes, Aux Fuel Tanks
    FCareerState u;
    u.ResetNewCareer();
    u.Cash=5000;
    const double fuelBefore=u.FuelLiters;
    const double wearBefore=u.Wear;
    for(int i=0;i<250;i++){
        u.ConsumeFuelAndWear(100.,0.85,32210.,4.0);
    }
    bool t5=(u.FuelLiters<fuelBefore-5.0 && u.Wear>wearBefore+0.05 && InMillhavenServiceBay(V(-1200,4350,0)));
    const int32 cashPreFuel=u.Cash;
    t5 &= u.Refuel(msg) && (u.FuelLiters>=u.FuelCapacityLiters-0.5) && (u.Cash<cashPreFuel);
    const double wearPreHit=u.Wear;
    u.ApplyImpactWear(8.0);
    t5 &= (u.Wear>wearPreHit+0.04);
    const int32 cashPreRep=u.Cash;
    t5 &= u.Repair(msg) && (u.Wear<0.01) && (u.Cash<cashPreRep);
    t5 &= u.BuyUpgrade(EUpgradeId::Turbo,msg) && u.HasTurbo && (u.PowerFactor()>1.15) && (u.FuelBurnFactor()>1.10);
    t5 &= u.BuyUpgrade(EUpgradeId::HeavyBrakes,msg) && u.HasHeavyBrakes && (u.BrakeFactor()>1.15);
    t5 &= u.BuyUpgrade(EUpgradeId::AuxTanks,msg) && u.HasAuxTanks && (fabs(u.FuelCapacityLiters-675.)<0.5);

    // Test 6: Zero-cash + empty tank + 90% wear Roadside Recovery -> no soft-lock, active job preserved
    FCareerState broke;
    broke.ResetNewCareer();
    bool t6=broke.AcceptOffer(0,msg);
    t6 &= broke.TryLoadAtOrigin(true,true,true,msg);
    const int32 activeId=broke.ActiveJob.Id;
    broke.Cash=0;
    broke.FuelLiters=0.;
    broke.Wear=0.90;
    t6 &= broke.RoadsideRecovery(msg);
    t6 &= (broke.FuelLiters>=90.0 && broke.Wear<=0.56 &&
           broke.Stage==EJobStage::Loaded && broke.ActiveJob.Id==activeId && broke.Cash>=0);

    // Test 7: Ambient traffic advances cleanly around inner lane without hitting right lane
    const V savedRear=Rear;
    const double savedHeading=Heading;
    const V savedTrailerPos=TrailerPos;
    const double savedTrailerHeading=TrailerHeading;
    const bool savedAttached=TrailerAttached;
    Rear=V(0,204,0);
    Heading=0.;
    TrailerPos=Rear;
    TrailerHeading=0.;
    TrailerAttached=true;
    bool trafficMoved=(TrafficActors.Num()>=3 && TrafficS.Num()==TrafficActors.Num());
    TArray<double> startS=TrafficS;
    for(int i=0;i<180;i++){
        UpdateTraffic(1./60.);
    }
    for(int i=0;i<TrafficS.Num();i++){
        if(!IsValid(TrafficActors[i]) || fabs(TrafficS[i]-startS[i])<50.) trafficMoved=false;
    }
    const bool laneClear=
        !CheckTrafficOverlap(V(0,204,0),126.) &&
        !CheckTrafficOverlap(V(35000,204,0),126.) &&
        !CheckTrafficOverlap(V(70000,-14204,0),126.);
    const bool overlapHit=(TrafficActors.Num()>0 && IsValid(TrafficActors[0]))
        ? CheckTrafficOverlap(TrafficActors[0]->GetActorLocation(),121.)
        : false;
    Rear=savedRear;
    Heading=savedHeading;
    TrailerPos=savedTrailerPos;
    TrailerHeading=savedTrailerHeading;
    TrailerAttached=savedAttached;

    cleanupFiles();

    const bool careerOK=t1 && t2 && t3 && t4 && t5 && t6;
    const bool trafficOK=trafficMoved && laneClear && overlapHit;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_CAREER %s t1_save=%d t2_rev_dup=%d t3_job2=%d t4_bak=%d t5_upkeep=%d t6_recovery=%d"),
        careerOK?TEXT("PASS"):TEXT("FAIL"),t1?1:0,t2?1:0,t3?1:0,t4?1:0,t5?1:0,t6?1:0);
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_TRAFFIC %s count=%d moved=%d laneClear=%d overlapHit=%d"),
        trafficOK?TEXT("PASS"):TEXT("FAIL"),TrafficActors.Num(),trafficMoved?1:0,laneClear?1:0,overlapHit?1:0);
    return careerOK && trafficOK;
}

bool AHaulDriver::TestLoadComparison()
{
    double time0to30[3]={99,99,99};
    double climbMinMph[3]={0,0,0};
    int climbMinGear[3]={8,8,8};
    bool crested[3]={false,false,false};
    double stopDistM[3]={0,0,0};
    const double target30=30./2.23694;
    const double speed35=35./2.23694;
    constexpr double dt=1./120.;
    const bool prevSuspend=bSuspendUpkeep;
    const EWeatherType prevWeather=Career.Weather;
    bSuspendUpkeep=true;
    Career.Weather=EWeatherType::Clear;

    auto setup=[&](int cfg,V pos,double initSpeed,int initGear,double initRpm){
        TrailerLoaded=(cfg==2);
        ResetRig();
        TrailerAttached=(cfg>0);
        CurrentGrossKg=CurrentMassKg();
        Rear=pos;
        TrailerPos=pos;
        Heading=TrailerHeading=TrailerPitch=ArticulationDeg=0;
        Speed=initSpeed;
        Gear=initGear;
        Rpm=initRpm;
        Distance=0;
        UpdateTrailerVisuals(0);
        UpdateView(0);
    };

    for(int c=0;c<3;c++){
        // 1. Flat 0-30 mph acceleration
        setup(c,V(-11000,204,0),0.,1,625.);
        for(int i=1;i<=5400;i++){
            Advance(dt,1.,0.,0.);
            if(Speed>=target30){time0to30[c]=i*dt;break;}
        }
        // 2. 6% grade climb from 30 mph approach to hill crest (X = 34750)
        setup(c,V(12000,204,0),target30,6,1430.);
        double minV=Speed;
        int minG=Gear;
        for(int i=0;i<5400 && Rear.X<34750.;i++){
            Advance(dt,1.,0.,0.);
            if(Rear.X>=15000.){
                minV=FMath::Min(minV,Speed);
                minG=FMath::Min(minG,Gear);
            }
        }
        crested[c]=Rear.X>=34750.;
        climbMinMph[c]=minV*2.23694;
        climbMinGear[c]=minG;
        // 3. Flat 35 mph emergency stop
        setup(c,V(-10000,204,0),speed35,6,1670.);
        for(int i=0;i<2400 && Speed>.01;i++){
            Advance(dt,0.,1.,0.);
        }
        stopDistM[c]=Distance;
    }

    // 4. Parking brake hold on steepest 6% grade while fully loaded
    setup(2,V(24875,204,0),0.,1,625.);
    Parked=true;
    for(int i=0;i<240;i++) Advance(dt,0.,0.,0.);
    for(int i=0;i<120;i++) Advance(dt,1.,0.,0.);
    const bool gradeHoldOK=(Speed==0 && Distance==0 && FVector2D::Distance(FVector2D(Rear),FVector2D(24875,204))<.01);

    const bool weightOK=
        time0to30[2]>time0to30[1] && time0to30[1]>time0to30[0] &&
        time0to30[2]<40. && time0to30[0]>3. &&
        stopDistM[2]>stopDistM[1] && stopDistM[1]>stopDistM[0] &&
        crested[0] && crested[1] && crested[2] &&
        climbMinGear[2]<=climbMinGear[1] && climbMinMph[2]<climbMinMph[1] &&
        gradeHoldOK;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_WEIGHT %s 0-30s[bob=%.2f empty=%.2f load=%.2f] climbMph[bob=%.1f/G%d empty=%.1f/G%d load=%.1f/G%d] stop35m[bob=%.1f empty=%.1f load=%.1f] gradeHold=%d"),
        weightOK?TEXT("PASS"):TEXT("FAIL"),
        time0to30[0],time0to30[1],time0to30[2],
        climbMinMph[0],climbMinGear[0],climbMinMph[1],climbMinGear[1],climbMinMph[2],climbMinGear[2],
        stopDistM[0],stopDistM[1],stopDistM[2],gradeHoldOK?1:0);

    // 5. Trailer articulation, off-tracking, reverse backing, jackknife guard, reset, and surfaces
    setup(1,V(2000,2200,0),0.,1,625.);
    for(int i=0;i<420;i++) Advance(dt,.7,0.,.6);
    const double turnArtDeg=fabs(ArticulationDeg);
    const bool turnOK=turnArtDeg>4. && TrailerHeading>.05 && Heading>TrailerHeading;

    setup(1,V(2000,2200,0),0.,1,625.);
    Reverse=true;
    for(int i=0;i<300;i++) Advance(dt,.6,0.,.35);
    const double revArtDeg=fabs(ArticulationDeg);
    const bool revOK=Speed<-.5 && revArtDeg>2. && revArtDeg<80. && FMath::IsFinite(TrailerPos.X) && FMath::IsFinite(TrailerHeading);

    double maxArtDeg=revArtDeg;
    bool sawWarn=JackknifeWarning;
    for(int i=0;i<1440;i++){
        Advance(dt,1.,0.,1.);
        maxArtDeg=FMath::Max(maxArtDeg,fabs(ArticulationDeg));
        sawWarn|=JackknifeWarning;
    }
    const bool jackknifeOK=maxArtDeg<=79.5 && sawWarn && FMath::IsFinite(TrailerHeading);

    ResetRig();
    const bool resetOK=
        FVector2D::Distance(FVector2D(Rear),FVector2D(-323,204))<.1 &&
        FVector2D::Distance(FVector2D(TrailerPos),FVector2D(Rear))<.1 &&
        TrailerAttached && fabs(TrailerHeading)<1e-4 && fabs(ArticulationDeg)<1e-4 && !JackknifeWarning;

    const bool surfaceOK=SurfaceAt(V(60000,-15000,0))==ESurface::Gravel && SurfaceAt(V(68200,-14000,0))==ESurface::BridgeSeam;
    setup(1,V(67700,-14204,0),10.,5,1550.);
    double seamShake=0.;
    for(int i=0;i<60;i++){
        Advance(dt,.5,0.,0.);
        seamShake=FMath::Max(seamShake,Shake);
    }
    const bool seamOK=surfaceOK && seamShake>.10;

    const bool trailerOK=turnOK && revOK && jackknifeOK && resetOK && seamOK;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_TRAILER %s turnDeg=%.1f revDeg=%.1f maxArtDeg=%.1f reset=%d seamShake=%.2f"),
        trailerOK?TEXT("PASS"):TEXT("FAIL"),turnArtDeg,revArtDeg,maxArtDeg,resetOK?1:0,seamShake);

    TrailerLoaded=false;
    ResetRig();
    Career.Weather=prevWeather;
    bSuspendUpkeep=prevSuspend;
    return weightOK && trailerOK;
}

bool AHaulDriver::TestRegionalAndWorldSystems()
{
    const FString worldSavePath=FPaths::ProjectSavedDir()/TEXT("TestWorldSave.json");
    const FString worldSaveBak=worldSavePath+TEXT(".bak");
    const FString worldSaveTmp=worldSavePath+TEXT(".tmp");
    auto cleanupFiles=[&](){
        IFileManager::Get().Delete(*worldSavePath,false,true,true);
        IFileManager::Get().Delete(*worldSaveBak,false,true,true);
        IFileManager::Get().Delete(*worldSaveTmp,false,true,true);
    };
    cleanupFiles();

    const FCareerState savedCareer=Career;
    const V savedRear=Rear;
    const double savedHeading=Heading;
    const V savedTrailerPos=TrailerPos;
    const double savedTrailerHeading=TrailerHeading;
    const bool savedAttached=TrailerAttached;
    const bool savedLoaded=TrailerLoaded;
    const bool savedSuspend=bSuspendUpkeep;
    const bool savedManualLights=HeadlightsManualOverride;
    const bool savedLights=HeadlightsOn;
    const bool savedOverweight=OverweightBridgeWarning;
    const double savedOverweightCD=OverweightWearCooldown;

    FString msg,status;

    // 1. HAUL_ROUTES: VT 14 cutoff geometry, Pine Creek Sawmill, Hank's pull-off, and 72,000 lb bridge check
    const bool cutoffOK=OnRidgeCutoff(V(55200,-3500,0)) && OnRidgeCutoff(V(55200,-12500,0));
    const bool bridgeOK=OnCutoffBridge(V(55200,-7000,0)) && SurfaceAt(V(55200,-5600,0))==ESurface::BridgeSeam;
    const bool gravelOK=OnCutoffGravel(V(55200,-3500,0)) && !OnCutoffGravel(V(55200,-7000,0)) && SurfaceAt(V(55200,-3500,0))==ESurface::Gravel;
    const bool pineOK=InPineCreekYard(V(0,-17000,0)) && InPineCreekBay(V(-1100,-18450,0)) && OnPineCreekGravel(V(0,-15000,0));
    const bool roadsideOK=InRoadsideEventZone(V(12500,-14880,0)) && SurfaceAt(V(12500,-14880,0))==ESurface::Gravel;

    // Heavy load (>72,000 lb = 32,700 kg) triggers bridge warning & wear; legal load (71,000 lb = 32,210 kg) does not.
    Career.ResetNewCareer();
    Career.Weather=EWeatherType::Clear;
    Career.AcceptOffer(1,msg); // Heavy Mill Valve & Bearing Kits (21,500 kg -> 36,470 kg gross)
    Career.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    TrailerAttached=true;
    TrailerLoaded=true;
    bSuspendUpkeep=false;
    Rear=V(55200,-6800,0);
    Heading=-PI*0.5;
    TrailerPos=Rear;
    TrailerHeading=Heading;
    Speed=0; Steer=0; Parked=true;
    OverweightWearCooldown=0.;
    const double wearBeforeBridge=Career.Wear;
    Advance(1./120.,0.,0.,0.);
    const bool heavyWarnOK=OverweightBridgeWarning && (Career.Wear>wearBeforeBridge+0.02);

    Career.ResetNewCareer();
    Career.AcceptOffer(0,msg); // Crated Replacement Parts (17,240 kg -> 32,210 kg gross <= 32,700 kg)
    Career.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    TrailerAttached=true;
    TrailerLoaded=true;
    Rear=V(55200,-6800,0);
    Heading=-PI*0.5;
    TrailerPos=Rear;
    TrailerHeading=Heading;
    OverweightWearCooldown=0.;
    Advance(1./120.,0.,0.,0.);
    const bool legalBridgeOK=!OverweightBridgeWarning;

    const bool routesOK=cutoffOK && bridgeOK && gravelOK && pineOK && roadsideOK && heavyWarnOK && legalBridgeOK;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_ROUTES %s cutoff=%d bridge=%d gravel=%d pine=%d roadside=%d heavyWarn=%d legalOk=%d"),
        routesOK?TEXT("PASS"):TEXT("FAIL"),
        cutoffOK?1:0,bridgeOK?1:0,gravelOK?1:0,pineOK?1:0,roadsideOK?1:0,heavyWarnOK?1:0,legalBridgeOK?1:0);

    // 2. HAUL_ECONOMY: 3-facility supply chain, stock bands, boosted Return Paper haul, Pine Creek lumber, persistence
    FCareerState e;
    e.ResetNewCareer();
    bool econOK=(e.Offers.Num()==4 && e.RivertonPartsStock==EStockBand::Low && e.RivertonPaperStock==EStockBand::Low);
    econOK &= e.AcceptOffer(0,msg);
    econOK &= e.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    econOK &= e.TryUnloadAtFacility(EFacilityId::Riverton,true,false,true,msg);
    const bool partsToNorm=(e.RivertonPartsStock==EStockBand::Normal && e.RivertonPaperStock==EStockBand::Normal);
    econOK &= partsToNorm;

    const int32 paperOfferPay=(e.Offers.Num()>=3)?e.Offers[2].BasePay:0;
    const bool paperBoosted=(e.Offers.Num()>=3 && e.Offers[2].IsReturnHaul &&
                             e.Offers[2].OriginId==EFacilityId::Riverton &&
                             e.Offers[2].DestId==EFacilityId::Millhaven &&
                             paperOfferPay==550);
    econOK &= paperBoosted;
    const int32 cashBeforePaper=e.Cash;
    econOK &= e.AcceptOffer(2,msg);
    econOK &= !e.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg); // wrong yard rejected
    econOK &= e.TryLoadAtFacility(EFacilityId::Riverton,true,true,msg);
    econOK &= e.TryUnloadAtFacility(EFacilityId::Millhaven,true,false,true,msg);
    econOK &= (e.Cash==cashBeforePaper+550 && e.CompletedJobs==2);

    const int32 cashBeforePine=e.Cash;
    econOK &= e.AcceptOffer(3,msg);
    econOK &= (e.ActiveJob.OriginId==EFacilityId::PineCreek && e.ActiveJob.DestId==EFacilityId::Millhaven);
    econOK &= e.TryLoadAtFacility(EFacilityId::PineCreek,true,true,msg);
    econOK &= e.TryUnloadAtFacility(EFacilityId::Millhaven,true,false,true,msg);
    const bool pineDone=(e.CompletedJobs==3 && e.Cash>cashBeforePine && e.Reliability>=115);
    econOK &= pineDone;

    e.Weather=EWeatherType::Rain;
    e.TimeOfDayHours=19.25;
    bool persistOK=e.SaveAtomic(worldSavePath);
    FCareerState eReload;
    persistOK &= eReload.LoadWithFallback(worldSavePath,status);
    persistOK &= (eReload.MillhavenStock==e.MillhavenStock &&
                  eReload.RivertonPartsStock==e.RivertonPartsStock &&
                  eReload.RivertonPaperStock==e.RivertonPaperStock &&
                  eReload.PineCreekTimberStock==e.PineCreekTimberStock &&
                  eReload.Reliability==e.Reliability &&
                  eReload.CompletedJobs==e.CompletedJobs &&
                  eReload.Weather==EWeatherType::Rain &&
                  fabs(eReload.TimeOfDayHours-19.25)<0.01);
    econOK &= persistOK;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_ECONOMY %s offers=%d partsToNorm=%d paperPay=%d pineDone=%d rel=%d persist=%d"),
        econOK?TEXT("PASS"):TEXT("FAIL"),e.Offers.Num(),partsToNorm?1:0,paperOfferPay,pineDone?1:0,e.Reliability,persistOK?1:0);

    // 3. HAUL_WEATHER: Clear vs Rain 35 mph empty-van braking, Fog density, Dusk/Night auto headlights
    auto measureStop35=[&](EWeatherType w)->double{
        Career.ResetNewCareer();
        Career.Weather=w;
        bSuspendUpkeep=true;
        TrailerAttached=true;
        TrailerLoaded=false;
        ResetRig();
        Rear=V(-10000,204,0);
        TrailerPos=Rear;
        Heading=TrailerHeading=TrailerPitch=ArticulationDeg=0;
        Speed=35./2.23694;
        Gear=6; Rpm=1670.; Distance=0.;
        for(int i=0;i<2400 && Speed>.01;i++){
            Advance(1./120.,0.,1.,0.);
        }
        return Distance;
    };
    const double clearStopM=measureStop35(EWeatherType::Clear);
    const double rainStopM=measureStop35(EWeatherType::Rain);
    const bool wetStopOK=(clearStopM>10. && rainStopM>clearStopM*1.12);

    Career.Weather=EWeatherType::Clear;
    Career.TimeOfDayHours=10.5;
    HeadlightsManualOverride=false;
    UpdateAtmosphere(0);
    const float clearFog=HeightFogComp?HeightFogComp->FogDensity:0.f;
    const bool dayLightsOff=!HeadlightsOn;

    Career.Weather=EWeatherType::Fog;
    UpdateAtmosphere(0);
    const float fogDensity=HeightFogComp?HeightFogComp->FogDensity:0.f;
    const bool fogDenseOK=(fogDensity>0.04f && clearFog<0.02f);

    Career.Weather=EWeatherType::Clear;
    Career.TimeOfDayHours=19.2;
    HeadlightsManualOverride=false;
    UpdateAtmosphere(0);
    const bool duskLightsOn=HeadlightsOn;

    Career.TimeOfDayHours=21.8;
    UpdateAtmosphere(0);
    const bool nightLightsOn=HeadlightsOn;

    const bool weatherOK=wetStopOK && fogDenseOK && dayLightsOff && duskLightsOn && nightLightsOn;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_WEATHER %s clearStopM=%.1f rainStopM=%.1f ratio=%.2f fogDensity=%.3f duskLights=%d nightLights=%d"),
        weatherOK?TEXT("PASS"):TEXT("FAIL"),clearStopM,rainStopM,rainStopM/FMath::Max(0.1,clearStopM),fogDensity,duskLightsOn?1:0,nightLightsOn?1:0);

    // 4. HAUL_EVENTS: Hank's roadside assist (+$125, +10 Rel), 10% loyalty discount at >=115, optional non-blocking
    FCareerState ev;
    ev.ResetNewCareer();
    const int32 evStartCash=ev.Cash;
    bool eventsOK=(ev.RoadsideEventActive && ev.Reliability==100 && fabs(ev.ServiceDiscountFactor()-1.0)<0.001);
    eventsOK &= ev.CompleteRoadsideEvent(true,true,msg);
    const int32 hankPay=ev.Cash-evStartCash;
    eventsOK &= (hankPay==125 && ev.Reliability==110 && ev.EventsHelped==1 && !ev.RoadsideEventActive);
    eventsOK &= ev.AcceptOffer(0,msg);
    eventsOK &= ev.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    eventsOK &= ev.TryUnloadAtFacility(EFacilityId::Riverton,true,false,true,msg);
    const double disc=ev.ServiceDiscountFactor();
    eventsOK &= (ev.Reliability>=115 && fabs(disc-0.90)<0.001);

    // Ignoring Hank's event never blocks regular freight
    FCareerState ign;
    ign.ResetNewCareer();
    bool ignoreOK=ign.RoadsideEventActive;
    ignoreOK &= ign.AcceptOffer(0,msg);
    ignoreOK &= ign.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    ignoreOK &= ign.TryUnloadAtFacility(EFacilityId::Riverton,true,false,true,msg);
    ignoreOK &= (ign.CompletedJobs==1 && ign.RoadsideEventActive);
    eventsOK &= ignoreOK;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_EVENTS %s hankPay=%d rel=%d discount=%.2f ignoreOk=%d"),
        eventsOK?TEXT("PASS"):TEXT("FAIL"),hankPay,ev.Reliability,disc,ignoreOK?1:0);

    // Restore prior driver state cleanly
    Career=savedCareer;
    Rear=savedRear;
    Heading=savedHeading;
    TrailerPos=savedTrailerPos;
    TrailerHeading=savedTrailerHeading;
    TrailerAttached=savedAttached;
    TrailerLoaded=savedLoaded;
    bSuspendUpkeep=savedSuspend;
    HeadlightsManualOverride=savedManualLights;
    HeadlightsOn=savedLights;
    OverweightBridgeWarning=savedOverweight;
    OverweightWearCooldown=savedOverweightCD;
    UpdateAtmosphere(0);
    UpdateView(0);
    UpdateRouteGuide();
    cleanupFiles();

    return routesOK && econOK && weatherOK && eventsOK;
}

bool AHaulDriver::TestMilestone6()
{
    const FString savePath=FPaths::ProjectSavedDir()/TEXT("TestCareerSaveM6.json");
    const FString legacyPath=FPaths::ProjectSavedDir()/TEXT("TestCareerSaveM6Legacy.json");
    auto cleanupFiles=[&](){
        for(const FString& path:{savePath,legacyPath}){
            IFileManager::Get().Delete(*path,false,true,true);
            IFileManager::Get().Delete(*(path+TEXT(".bak")),false,true,true);
            IFileManager::Get().Delete(*(path+TEXT(".tmp")),false,true,true);
        }
    };
    cleanupFiles();

    const FCareerState savedCareer=Career;
    const V savedRear=Rear;
    const double savedHeading=Heading;
    const V savedTrailerPos=TrailerPos;
    const double savedTrailerHeading=TrailerHeading;
    const bool savedAttached=TrailerAttached;
    const bool savedLoaded=TrailerLoaded;
    const bool savedSuspend=bSuspendUpkeep;
    const bool savedFuelEmpty=FuelEmpty;
    const bool savedIgnition=Ignition;

    FString msg,status;
    auto flatbedOffer=[](const FCareerState& s)->int32{
        for(int32 i=0;i<s.Offers.Num();i++){
            if(s.Offers[i].TrailerType==ETrailerType::Flatbed) return i;
        }
        return INDEX_NONE;
    };

    // 1. flatbed: the Pine Creek lumber contract swaps the van for the yard's flatbed at 28,780 kg gross
    Career.ResetNewCareer();
    Speed=0;
    TrailerAttached=false;
    TrailerLoaded=false;
    const double bobKg=CurrentMassKg();
    TrailerAttached=true;
    const double emptyVanKg=CurrentMassKg();
    TrailerLoaded=true;
    const double loadedVanKg=CurrentMassKg();
    bool flatbedOK=(bobKg==8620. && emptyVanKg==14970. && fabs(loadedVanKg-32210.)<0.01);

    FCareerState f;
    f.ResetNewCareer();
    const int32 lumberIndex=flatbedOffer(f);
    flatbedOK &= (lumberIndex!=INDEX_NONE && f.CurrentTrailer==ETrailerType::DryVan);
    for(int32 i=0;i<f.Offers.Num();i++){
        flatbedOK &= (i==lumberIndex)
            ? (f.Offers[i].OriginId==EFacilityId::PineCreek && f.Offers[i].DestId==EFacilityId::Millhaven)
            : (f.Offers[i].TrailerType==ETrailerType::DryVan);
    }
    flatbedOK &= f.AcceptOffer(lumberIndex,msg);
    flatbedOK &= (f.CurrentTrailer==ETrailerType::DryVan);
    flatbedOK &= f.TryLoadAtFacility(EFacilityId::PineCreek,true,true,msg);
    flatbedOK &= (f.Stage==EJobStage::Loaded && f.CurrentTrailer==ETrailerType::Flatbed);
    Career=f;
    TrailerAttached=true;
    TrailerLoaded=true;
    const double flatbedGrossKg=CurrentMassKg();
    flatbedOK &= fabs(flatbedGrossKg-28780.)<1.;
    ToggleLoad();
    flatbedOK &= TrailerLoaded;
    Career.Stage=EJobStage::None; // even without the contract guard, L never touches the flatbed
    ToggleLoad();
    flatbedOK &= TrailerLoaded;

    // 2. vanBack: delivering the lumber puts the dry van back on the fifth wheel
    FCareerState delivered=f;
    const int32 cashBeforeLumber=delivered.Cash;
    bool vanBackOK=delivered.TryUnloadAtFacility(EFacilityId::Millhaven,true,false,true,msg);
    vanBackOK &= (delivered.CurrentTrailer==ETrailerType::DryVan && delivered.Stage==EJobStage::None &&
                  delivered.CompletedJobs==1 && delivered.Cash>cashBeforeLumber);
    Career=delivered;
    TrailerLoaded=false;
    vanBackOK &= (CurrentMassKg()==14970.);

    // 3. cancelBack: cancelling before or after loading always leaves the dry van
    FCareerState cancelled;
    cancelled.ResetNewCareer();
    bool cancelBackOK=cancelled.AcceptOffer(flatbedOffer(cancelled),msg);
    cancelBackOK &= cancelled.CancelActiveJob(msg) && cancelled.CurrentTrailer==ETrailerType::DryVan;
    cancelBackOK &= cancelled.AcceptOffer(flatbedOffer(cancelled),msg);
    cancelBackOK &= cancelled.TryLoadAtFacility(EFacilityId::PineCreek,true,true,msg);
    cancelBackOK &= (cancelled.CurrentTrailer==ETrailerType::Flatbed);
    cancelBackOK &= cancelled.CancelActiveJob(msg);
    cancelBackOK &= (cancelled.CurrentTrailer==ETrailerType::DryVan && cancelled.Stage==EJobStage::None);

    // 4. persist3: a mid-haul flatbed and every M6 setting round-trip through a schema v3 save,
    //    and reload, R recovery and roadside recovery all keep the flatbed and its lumber
    const V bayRear(-1100,-18450,0);
    FCareerState p=f;
    p.Radio=ERadioStation::ValleyClassics;
    p.RadioVolume=1;
    p.CabPaint=3;
    p.SteeringFeel=ESteeringFeel::Quick;
    p.UseKmh=true;
    p.OverlookDiscovered=true;
    p.RecordCheckpoint(bayRear,PI,bayRear,PI,true,true);
    bool persistOK=p.SaveAtomic(savePath);
    FCareerState reloaded;
    persistOK &= reloaded.LoadWithFallback(savePath,status);
    persistOK &= (reloaded.Stage==EJobStage::Loaded &&
                  reloaded.CurrentTrailer==ETrailerType::Flatbed &&
                  reloaded.ActiveJob.TrailerType==ETrailerType::Flatbed &&
                  reloaded.ActiveJob.Id==p.ActiveJob.Id &&
                  reloaded.Radio==ERadioStation::ValleyClassics &&
                  reloaded.RadioVolume==1 &&
                  reloaded.CabPaint==3 &&
                  reloaded.SteeringFeel==ESteeringFeel::Quick &&
                  reloaded.UseKmh && reloaded.OverlookDiscovered);
    auto flatbedHitched=[&](){
        return TrailerAttached && TrailerLoaded && Career.Stage==EJobStage::Loaded &&
            Career.CurrentTrailer==ETrailerType::Flatbed && fabs(CurrentGrossKg-28780.)<1. &&
            FVector2D::Distance(FVector2D(Rear),FVector2D(bayRear))<0.5;
    };
    Career=reloaded;
    TrailerLoaded=false;
    RestoreToCheckpoint(false);
    persistOK &= flatbedHitched();
    RestoreToCheckpoint(true);
    persistOK &= flatbedHitched();
    HandleRecovery();
    persistOK &= flatbedHitched();

    // 5. legacy: a schema v2 save without any M6 field still loads, with the defaults
    FCareerState old=delivered;
    old.Radio=ERadioStation::WeatherBand;
    old.RadioVolume=0;
    old.CabPaint=2;
    old.SteeringFeel=ESteeringFeel::Gentle;
    old.UseKmh=true;
    old.OverlookDiscovered=true;
    bool legacyOK=old.SaveAtomic(savePath);
    FString jsonText;
    TSharedPtr<FJsonObject> root;
    legacyOK &= FFileHelper::LoadFileToString(jsonText,*savePath);
    legacyOK &= FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(jsonText),root) && root.IsValid();
    if(legacyOK){
        int32 writtenVersion=0;
        persistOK &= root->TryGetNumberField(TEXT("SchemaVersion"),writtenVersion) && writtenVersion==3;
        // Only what the Milestone 5 writer produced survives.
        const TCHAR* v2Fields[]={
            TEXT("Cash"),TEXT("CompletedJobs"),TEXT("NextJobId"),TEXT("Stage"),
            TEXT("FuelLiters"),TEXT("FuelCapacityLiters"),TEXT("Wear"),TEXT("JobStartWear"),
            TEXT("HasTurbo"),TEXT("HasHeavyBrakes"),TEXT("HasAuxTanks"),
            TEXT("SafeRear"),TEXT("SafeHeading"),TEXT("SafeTrailerPos"),TEXT("SafeTrailerHeading"),
            TEXT("SafeTrailerAttached"),TEXT("SafeLoaded"),
            TEXT("MillhavenStock"),TEXT("RivertonPartsStock"),TEXT("RivertonPaperStock"),TEXT("PineCreekTimberStock"),
            TEXT("Reliability"),TEXT("RoadsideEventActive"),TEXT("EventsHelped"),TEXT("Weather"),
            TEXT("TimeOfDayHours"),TEXT("JobsSinceLastEvent"),TEXT("EconomyRecoveryHours"),
            TEXT("SettledJobIds"),TEXT("ActiveJob"),TEXT("Offers"),TEXT("LastReceipt")};
        const TSharedRef<FJsonObject> v2=MakeShared<FJsonObject>();
        v2->SetNumberField(TEXT("SchemaVersion"),2);
        for(const TCHAR* name:v2Fields){
            const FString field(name);
            const TSharedPtr<FJsonValue> value=root->TryGetField(field);
            if(value.IsValid()) v2->SetField(field,value);
        }
        const TSharedPtr<FJsonObject>* activeJob=nullptr;
        if(v2->TryGetObjectField(TEXT("ActiveJob"),activeJob) && activeJob && activeJob->IsValid()){
            (*activeJob)->RemoveField(TEXT("TrailerType"));
        }
        const TArray<TSharedPtr<FJsonValue>>* offers=nullptr;
        if(v2->TryGetArrayField(TEXT("Offers"),offers) && offers){
            for(const TSharedPtr<FJsonValue>& entry:*offers){
                if(entry.IsValid() && entry->Type==EJson::Object) entry->AsObject()->RemoveField(TEXT("TrailerType"));
            }
        }
        FString v2Text;
        const TSharedRef<TJsonWriter<>> writer=TJsonWriterFactory<>::Create(&v2Text);
        legacyOK &= FJsonSerializer::Serialize(v2,writer);
        legacyOK &= FFileHelper::SaveStringToFile(v2Text,*legacyPath);
        FCareerState fromV2;
        legacyOK &= fromV2.LoadWithFallback(legacyPath,status);
        legacyOK &= (fromV2.Cash==old.Cash && fromV2.CompletedJobs==old.CompletedJobs &&
                     fromV2.Reliability==old.Reliability && fromV2.Stage==EJobStage::None &&
                     fromV2.Offers.Num()>=4 &&
                     fromV2.CurrentTrailer==ETrailerType::DryVan &&
                     fromV2.Radio==ERadioStation::Off && fromV2.RadioVolume==3 &&
                     fromV2.CabPaint==0 && fromV2.SteeringFeel==ESteeringFeel::Standard &&
                     !fromV2.UseKmh && !fromV2.OverlookDiscovered);
        // Freight still works from the old save.
        legacyOK &= fromV2.AcceptOffer(0,msg);
    }

    // 6. paint: each repaint charges once, five repaints wrap to the first scheme, short cash changes nothing
    FCareerState paint;
    paint.ResetNewCareer();
    bool paintOK=(paint.CabPaint==0 && FCareerState::CabPaintDef(0).Name==TEXT("Worn Fleet Red") &&
                  FCareerState::CabPaintDef(-3).Name==FCareerState::CabPaintDef(0).Name &&
                  FCareerState::CabPaintDef(99).Name==FCareerState::CabPaintDef(CabPaintCount-1).Name);
    for(int32 i=0;i<CabPaintCount;i++){
        for(int32 j=i+1;j<CabPaintCount;j++){
            paintOK &= FCareerState::CabPaintDef(i).Name!=FCareerState::CabPaintDef(j).Name;
        }
    }
    for(int32 i=1;i<=CabPaintCount;i++){
        paintOK &= paint.Repaint(msg);
        paintOK &= (paint.CabPaint==i%CabPaintCount && paint.Cash==StartingCash-RepaintCost*i);
    }
    paint.Cash=10;
    paintOK &= !paint.Repaint(msg) && !msg.IsEmpty() && paint.CabPaint==0 && paint.Cash==10;
    paint.Cash=500;
    paint.Reliability=LoyaltyDiscountReliability;
    const int32 loyalCost=FMath::RoundToInt32(RepaintCost*paint.ServiceDiscountFactor());
    paintOK &= paint.Repaint(msg) && loyalCost<RepaintCost && paint.Cash==500-loyalCost && paint.CabPaint==1;

    // 7. radio: O visits all four stations and wraps to Off; volume wraps 0..4; the HUD line stays short
    FCareerState radio;
    radio.ResetNewCareer();
    bool radioOK=(radio.Radio==ERadioStation::Off && radio.RadioVolume==3 &&
                  FCareerState::RadioName(ERadioStation::Off)==TEXT("OFF"));
    radioOK &= radio.CycleRadio()==ERadioStation::NorthCountryAM;
    radioOK &= radio.CycleRadio()==ERadioStation::ValleyClassics;
    radioOK &= radio.CycleRadio()==ERadioStation::WeatherBand;
    radioOK &= radio.CycleRadio()==ERadioStation::Off && radio.Radio==ERadioStation::Off;
    for(int32 i=0;i<RadioStationCount;i++){
        const FString name=FCareerState::RadioName(static_cast<ERadioStation>(i));
        radioOK &= !name.IsEmpty();
        for(int32 j=i+1;j<RadioStationCount;j++){
            radioOK &= name!=FCareerState::RadioName(static_cast<ERadioStation>(j));
        }
    }
    radioOK &= radio.CycleRadioVolume()==4;
    radioOK &= radio.CycleRadioVolume()==0;
    radioOK &= radio.CycleRadioVolume()==1 && radio.CycleRadioVolume()==2 && radio.CycleRadioVolume()==3;
    Career.ResetNewCareer();
    radioOK &= RadioNowPlaying().IsEmpty();
    for(int32 i=1;i<RadioStationCount;i++){
        Career.Radio=static_cast<ERadioStation>(i);
        radioOK &= RadioNowPlaying().Len()<=40;
    }
    Career.Radio=ERadioStation::Off;

    // 8. overlook: discovered once only, free, never blocks freight; the pad is drivable gravel clear of every bay
    FCareerState look;
    look.ResetNewCareer();
    const int32 lookCash=look.Cash;
    bool overlookOK=!look.OverlookDiscovered;
    overlookOK &= look.DiscoverOverlook(msg) && look.OverlookDiscovered && msg==TEXT("Discovered   /   Kettle Brook Overlook");
    overlookOK &= !look.DiscoverOverlook(msg) && msg.IsEmpty() && look.OverlookDiscovered;
    overlookOK &= (look.Cash==lookCash && look.Reliability==StartingReliability && look.Stage==EJobStage::None);
    overlookOK &= look.AcceptOffer(0,msg);
    overlookOK &= look.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    overlookOK &= look.TryUnloadAtFacility(EFacilityId::Riverton,true,false,true,msg);
    overlookOK &= (look.CompletedJobs==1);
    FCareerState ignored;
    ignored.ResetNewCareer();
    overlookOK &= ignored.AcceptOffer(0,msg);
    overlookOK &= ignored.TryLoadAtFacility(EFacilityId::Millhaven,true,true,msg);
    overlookOK &= ignored.TryUnloadAtFacility(EFacilityId::Riverton,true,false,true,msg);
    overlookOK &= (ignored.CompletedJobs==1 && !ignored.OverlookDiscovered);

    TArray<V> padCells;
    bool padRulesOK=true;
    V padSum(0,0,0);
    for(double x=-21000.;x<=88000.;x+=100.){
        for(double y=-21500.;y<=7500.;y+=100.){
            const V cell(x,y,0);
            if(!InOverlookZone(cell)) continue;
            padCells.Add(cell);
            padSum+=cell;
            padRulesOK &= OnOverlookLoop(cell) && SurfaceAt(cell)==ESurface::Gravel &&
                !InMillhavenLoadBay(cell) && !InMillhavenServiceBay(cell) &&
                !InRivertonPullBay(cell) && !InRivertonReverseBay(cell) &&
                !InPineCreekBay(cell) && !InRoadsideEventZone(cell);
        }
    }
    // Room for the tractor and 48 ft trailer is at least 17 m x 3 m, about 50 cells of 1 m.
    const bool padSizeOK=padCells.Num()>=30;
    bool padDriveOK=false;
    bool padCheckpointOK=false;
    if(padCells.Num()>0){
        const V centroid=padSum/static_cast<double>(padCells.Num());
        V padPoint=padCells[0];
        for(const V& cell:padCells){
            if(FVector::DistSquared2D(cell,centroid)<FVector::DistSquared2D(padPoint,centroid)) padPoint=cell;
        }
        // A bobtail tractor rolling across the middle of the pad must not meet an invisible wall.
        Career.ResetNewCareer();
        bSuspendUpkeep=true;
        for(int32 k=0;k<8 && !padDriveOK;k++){
            Heading=k*PI/4.;
            Rear=padPoint-V(cos(Heading),sin(Heading),0)*323.;
            TrailerAttached=false;
            TrailerLoaded=false;
            Reverse=Parked=false;
            Ignition=true;
            Gear=1; ShiftTime=0; Steer=0;
            Speed=1.;
            Advance(1./120.,0.,0.,0.);
            padDriveOK=Speed>0.5;
        }
        // The discovery checkpoint on the pad is accepted as a safe place to restore to.
        Career.ResetNewCareer();
        Career.RecordCheckpoint(padPoint,0.,padPoint,0.,true,false);
        RestoreToCheckpoint(false);
        padCheckpointOK=FVector2D::Distance(FVector2D(Rear),FVector2D(padPoint))<0.5;
    }
    overlookOK &= padRulesOK && padSizeOK && padDriveOK && padCheckpointOK;

    // 9. steer: Gentle < Standard < Quick, Standard is exactly 1.0, the cycle wraps
    FCareerState steer;
    steer.ResetNewCareer();
    bool steerOK=(steer.SteeringFeel==ESteeringFeel::Standard && steer.SteeringFactor()==1.0);
    steer.SteeringFeel=ESteeringFeel::Gentle;
    const double gentleFactor=steer.SteeringFactor();
    steer.SteeringFeel=ESteeringFeel::Quick;
    const double quickFactor=steer.SteeringFactor();
    steerOK &= fabs(gentleFactor-0.80)<1e-6 && fabs(quickFactor-1.25)<1e-6;
    steerOK &= steer.CycleSteeringFeel()==ESteeringFeel::Gentle;
    steerOK &= steer.CycleSteeringFeel()==ESteeringFeel::Standard;
    steerOK &= steer.CycleSteeringFeel()==ESteeringFeel::Quick;
    steerOK &= (FCareerState::SteeringFeelName(ESteeringFeel::Gentle)==TEXT("Gentle") &&
                FCareerState::SteeringFeelName(ESteeringFeel::Standard)==TEXT("Standard") &&
                FCareerState::SteeringFeelName(ESteeringFeel::Quick)==TEXT("Quick"));

    // Restore prior driver state cleanly
    Career=savedCareer;
    Rear=savedRear;
    Heading=savedHeading;
    TrailerPos=savedTrailerPos;
    TrailerHeading=savedTrailerHeading;
    TrailerAttached=savedAttached;
    TrailerLoaded=savedLoaded;
    bSuspendUpkeep=savedSuspend;
    FuelEmpty=savedFuelEmpty;
    Ignition=savedIgnition;
    Speed=Steer=0;
    Reverse=Parked=false;
    Gear=1; Rpm=625;
    CurrentGrossKg=CurrentMassKg();
    UpdateAtmosphere(0);
    UpdateView(0);
    UpdateRouteGuide();
    cleanupFiles();

    const bool m6OK=flatbedOK && vanBackOK && cancelBackOK && persistOK && legacyOK && paintOK && radioOK && overlookOK && steerOK;
    UE_LOG(LogTemp,Display,
        TEXT("HAUL_M6 %s flatbed=%d vanBack=%d cancelBack=%d persist3=%d legacy=%d paint=%d radio=%d overlook=%d steer=%d grossKg=%.0f padCells=%d padRules=%d padDrive=%d padSafe=%d"),
        m6OK?TEXT("PASS"):TEXT("FAIL"),
        flatbedOK?1:0,vanBackOK?1:0,cancelBackOK?1:0,persistOK?1:0,legacyOK?1:0,paintOK?1:0,radioOK?1:0,overlookOK?1:0,steerOK?1:0,
        flatbedGrossKg,padCells.Num(),padRulesOK?1:0,padDriveOK?1:0,padCheckpointOK?1:0);
    return m6OK;
}

// Follow the right lane by aiming 10 m ahead at 20 mph. This uses the same
// steering rate, traction, obstructions and brakes as the real driver.
bool AHaulDriver::TestCircuit(bool loaded)
{
    const bool prevSuspend=bSuspendUpkeep;
    const EWeatherType prevWeather=Career.Weather;
    bSuspendUpkeep=true;
    Career.Weather=EWeatherType::Clear;
    TrailerLoaded=loaded;
    ResetRig();
    constexpr double r=Radius+204, length=Last-First;
    const double circuit=2*length+2*PI*r;
    double worst=0,maxArtic=0;
    bool hitAny=false;
    for(int i=0;i<46000 && Distance*100<circuit;i++){
        double s=fmod(Distance*100-First-323+1000,circuit);
        V aim;
        if(s<length)aim=V(First+s,204,0);
        else if(s<length+PI*r){double a=(s-length)/r;aim=V(Last+sin(a)*r,-Radius+cos(a)*r,0);}
        else if(s<2*length+PI*r)aim=V(Last-(s-length-PI*r),-Radius-r,0);
        else {double a=(s-2*length-PI*r)/r;aim=V(First-sin(a)*r,-Radius-cos(a)*r,0);}
        const V diff=aim-Rear;
        double requested=atan(1110.*(-sin(Heading)*diff.X+cos(Heading)*diff.Y)/FMath::Max(1.,diff.SizeSquared()));
        double available=FMath::Min(.655,atan(5.55*3.45/FMath::Max(1.,Speed*Speed)));
        const double prevSpeed=Speed;
        Advance(1./120.,FMath::Clamp(9.-Speed,0.,1.),FMath::Clamp(Speed-9.1,0.,1.),FMath::Clamp(requested/available,-1.,1.));
        if(prevSpeed>1. && Speed==0.) hitAny=true;
        maxArtic=FMath::Max(maxArtic,fabs(ArticulationDeg));
        double offset=hypot(Rear.X-FMath::Clamp(Rear.X,First,Last),Rear.Y+Radius)-r;
        worst=FMath::Max(worst,fabs(offset));
    }
    bool ok=Distance*100>=circuit && worst<110 && !hitAny;
    UE_LOG(LogTemp,Display,TEXT("HAUL_CIRCUIT_RUN %s %s %.1f m, max error %.1f cm, max artic %.1f deg, hit=%d"),
        loaded?TEXT("LOADED"):TEXT("EMPTY"),ok?TEXT("PASS"):TEXT("FAIL"),Distance,worst,maxArtic,hitAny?1:0);
    Career.Weather=prevWeather;
    bSuspendUpkeep=prevSuspend;
    return ok;
}

void AHaulDriver::TestKeys(APlayerController* pc)
{
    ++Frame;
    auto send=[&](FKey key,bool held){
        pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),key,
            held?IE_Pressed:IE_Released,held?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto tap=[&](int at,FKey key){if(Frame==at || Frame==at+2)send(key,Frame==at);};
    if(Frame==30)send(EKeys::W,true);
    if(Frame==75)send(EKeys::A,true);
    if(Frame==100)send(EKeys::A,false);
    if(Frame==120){
        KeysOK &= Speed>1 && Heading<-.001;
        UE_LOG(LogTemp,Display,TEXT("HAUL_KEYS speed %.2f heading %.3f"),Speed,Heading);
        send(EKeys::W,false);send(EKeys::S,true);
    }
    if(Frame==180){KeysOK &= Speed==0;send(EKeys::S,false);}
    tap(190,EKeys::V);tap(200,EKeys::C);tap(210,EKeys::SpaceBar);
    if(Frame==220){KeysOK &= Parked && Outside && Reverse;}
    tap(226,EKeys::L);
    if(Frame==234){KeysOK &= TrailerLoaded && CurrentGrossKg>30000.;}
    tap(240,EKeys::T);
    if(Frame==248){KeysOK &= !TrailerAttached && CurrentGrossKg<9000.;}
    tap(254,EKeys::T);
    if(Frame==262){KeysOK &= TrailerAttached && CurrentGrossKg>30000.;}
    tap(268,EKeys::L);
    if(Frame==276){KeysOK &= !TrailerLoaded && CurrentGrossKg<16000.;}
    tap(282,EKeys::R);
    if(Frame==292)KeysOK &= !Parked && !Reverse && Distance==0 && TrailerAttached;

    // Milestone 2 & 3 input checks: Freight Board (J), tab switch (Tab), accept (1), contract L-guard, cancel (X), Escape close, Recovery (B)
    tap(296,EKeys::J);
    if(Frame==302){KeysOK &= ShowBoard && BoardTab==0;}
    tap(306,EKeys::Tab);
    if(Frame==312){KeysOK &= ShowBoard && BoardTab==1;}
    tap(316,EKeys::Left);
    if(Frame==322){KeysOK &= ShowBoard && BoardTab==0;}
    tap(326,EKeys::One);
    if(Frame==332){KeysOK &= !ShowBoard && Career.Stage==EJobStage::Accepted;}
    tap(336,EKeys::L);
    if(Frame==342){KeysOK &= !TrailerLoaded;}
    tap(346,EKeys::J);
    tap(354,EKeys::X);
    if(Frame==360){KeysOK &= Career.Stage==EJobStage::None;}
    tap(364,EKeys::Escape);
    if(Frame==370){KeysOK &= !ShowBoard && !ShowHelp;}
    if(Frame==374){Career.FuelLiters=0.; FuelEmpty=true; Ignition=false;}
    tap(376,EKeys::B);
    if(Frame==384){
        const bool recOK=!FuelEmpty && Career.FuelLiters>=89.5 && Ignition;
        KeysOK &= recOK;
        UE_LOG(LogTemp,Display,TEXT("HAUL_KEYS_RECOVERY %s fuel=%.2f ignition=%d"),recOK?TEXT("PASS"):TEXT("FAIL"),Career.FuelLiters,Ignition?1:0);
    }

    // Milestone 4 & 5 input checks: Headlights (K), Weather cycle (G), Time of Day step (N)
    tap(390,EKeys::K);
    if(Frame==396){KeysOK &= HeadlightsOn && HeadlightsManualOverride;}
    tap(398,EKeys::K);
    if(Frame==404){
        KeysOK &= !HeadlightsOn;
        HeadlightsManualOverride=false;
    }
    tap(406,EKeys::G);
    if(Frame==410){KeysOK &= Career.Weather==EWeatherType::Fog;}
    tap(412,EKeys::G);
    if(Frame==416){KeysOK &= Career.Weather==EWeatherType::Rain;}
    tap(418,EKeys::G);
    if(Frame==422){KeysOK &= Career.Weather==EWeatherType::Clear;}
    tap(424,EKeys::N);
    if(Frame==428){KeysOK &= Career.TimeOfDayHours>15.0;}
    tap(430,EKeys::N);
    if(Frame==434){KeysOK &= Career.TimeOfDayHours>18.5;}
    tap(436,EKeys::N);
    if(Frame==440){KeysOK &= Career.TimeOfDayHours>21.0 && HeadlightsOn;}
    tap(442,EKeys::N);
    if(Frame==446){KeysOK &= Career.TimeOfDayHours<12.0 && !HeadlightsOn;}

    // Milestone 6 input checks: Radio (O), third board tab (Tab x2), Options keys 1 / 2 / 3, tab wrap
    tap(450,EKeys::O);
    if(Frame==454){KeysM6Radio &= Career.Radio==ERadioStation::NorthCountryAM;}
    tap(456,EKeys::O);
    if(Frame==460){KeysM6Radio &= Career.Radio==ERadioStation::ValleyClassics;}
    tap(462,EKeys::O);
    if(Frame==466){KeysM6Radio &= Career.Radio==ERadioStation::WeatherBand;}
    tap(468,EKeys::O);
    if(Frame==472){KeysM6Radio &= Career.Radio==ERadioStation::Off;}
    tap(476,EKeys::J);
    if(Frame==482){KeysM6Tabs &= ShowBoard && BoardTab==0;}
    tap(486,EKeys::Tab);
    if(Frame==492){KeysM6Tabs &= ShowBoard && BoardTab==1;}
    tap(496,EKeys::Tab);
    if(Frame==502){
        KeysM6Tabs &= ShowBoard && BoardTab==2;
        KeysM6Options &= Career.SteeringFeel==ESteeringFeel::Standard && !Career.UseKmh && Career.RadioVolume==3;
        KeysM6Cash=Career.Cash;
    }
    tap(506,EKeys::One);
    if(Frame==512){KeysM6Options &= Career.SteeringFeel!=ESteeringFeel::Standard;}
    tap(516,EKeys::Two);
    if(Frame==522){KeysM6Options &= Career.UseKmh;}
    tap(526,EKeys::Three);
    if(Frame==532){
        KeysM6Options &= Career.RadioVolume==4;
        // The Freight and Garage handlers must stay quiet on the Options tab.
        KeysM6Options &= ShowBoard && BoardTab==2 && Career.Stage==EJobStage::None && Career.Cash==KeysM6Cash;
    }
    tap(536,EKeys::Tab);
    if(Frame==542){
        KeysM6Tabs &= ShowBoard && BoardTab==0;
        Career.SteeringFeel=ESteeringFeel::Standard;
        Career.UseKmh=false;
        Career.RadioVolume=3;
        Career.Radio=ERadioStation::Off;
    }
    tap(546,EKeys::Escape);
    if(Frame==552){
        KeysM6Tabs &= !ShowBoard && !ShowHelp;
        const bool keysM6OK=KeysM6Radio && KeysM6Tabs && KeysM6Options;
        KeysOK &= keysM6OK;
        UE_LOG(LogTemp,Display,TEXT("HAUL_KEYS_M6 %s radio=%d tabs=%d options=%d"),keysM6OK?TEXT("PASS"):TEXT("FAIL"),KeysM6Radio?1:0,KeysM6Tabs?1:0,KeysM6Options?1:0);
    }

    tap(558,EKeys::Escape);
    if(Frame==572){
        KeysOK &= ShowHelp;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Controls.png"),true,false);
    }
    tap(578,EKeys::Escape);
    if(Frame==602){
        UE_LOG(LogTemp,Display,TEXT("HAUL_INPUT %s"),(KeysOK && !ShowHelp)?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExit(false);
    }
}
