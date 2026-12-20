#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "HaulMesh.h"
#include "HaulCareer.h"
#include "HaulDriver.generated.h"

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class USoundWaveProcedural;
class UAudioComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class USpotLightComponent;
class UProceduralMeshComponent;

UCLASS()
class AHaulMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHaulMode();
};

UCLASS()
class AHaulHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class AHaulDriver : public APawn
{
    GENERATED_BODY()
public:
    AHaulDriver();
    virtual void BeginPlay() override;
    virtual void Tick(float dt) override;
    virtual void EndPlay(const EEndPlayReason::Type reason) override;
private:
    friend class AHaulHUD;
    void MakeRange();
    void MakeRig();
    void MakeTrailer();
    void MakeTraffic();
    void UpdateTraffic(double dt);
    bool CheckTrafficOverlap(const FVector& Point, double RadiusCm) const;
    void ResetRig();
    void Advance(double dt,double gas,double brake,double turn);
    void UpdateView(double dt);
    void UpdateAtmosphere(double dt);
    void MakeRainVeil();
    void UpdateTrailerVisuals(double dt);
    void UpdateSound(double gas,double brake);
    void ToggleLoad();
    void ToggleHitch();
    void HandleContextAction();
    void HandleRecovery();
    void UpdateRouteGuide();
    void SaveCareerCheckpoint();
    void RestoreToCheckpoint(bool bStraightenTrailer);
    double CurrentMassKg() const;
    FVector GetTrailerCenter() const;
    void TestDrive();
    void TestKeys(APlayerController* pc);
    bool TestLoadComparison();
    bool TestCircuit(bool loaded=false);
    bool TestCareerAndUpkeep();
    bool TestRegionalAndWorldSystems();
    void Message(FString text);
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> SideView;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Mirror;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Diesel;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineAudio;
    UPROPERTY() TObjectPtr<USceneComponent> Steering;
    UPROPERTY() TObjectPtr<USceneComponent> SpeedNeedle;
    UPROPERTY() TObjectPtr<USceneComponent> RevNeedle;
    UPROPERTY() TObjectPtr<USceneComponent> FuelNeedle;
    UPROPERTY() TObjectPtr<USceneComponent> TempNeedle;
    UPROPERTY() TObjectPtr<USceneComponent> AirNeedle;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Wheels;
    UPROPERTY() TObjectPtr<AActor> Range;
    UPROPERTY() TObjectPtr<AActor> Trailer;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerRoot;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerCargo;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerDoorL;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerDoorR;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerLandingGear;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> TrailerWheels;
    UPROPERTY() TArray<TObjectPtr<AActor>> TrafficActors;
    TArray<double> TrafficS;
    TArray<double> TrafficSpeed;
    TArray<FBox2D> Obstacles;
    Haul::FCareerState Career;
    bool ShowBoard = false;
    int32 BoardTab = 0;
    int32 SelectedOffer = 0;
    FString RouteGuideText;
    double RouteRemainingMi = 0;
    FString BayPrompt;
    double AirPressure = 1.0;
    bool FuelEmpty = false;
    FString SavePath;
    bool bSuspendUpkeep = false;
    bool bBridgeCheckpointSaved = false;
    FVector Rear;
    double Heading=0,Speed=0,Steer=0,Rpm=625,WheelAngle=0,Distance=0,BodyPitch=0,BodyRoll=0;
    double Remainder=0,ShiftTime=0,Pan=0,Tilt=0,Shake=0,NoticeTime=0,MirrorTime=0;
    int Gear=1;
    bool Reverse=false,Parked=false,Outside=false,ShowHelp=false,ShowMirror=true,Ignition=true,ShowHUD=true;
    bool TrailerAttached=true;
    bool TrailerLoaded=false;
    FVector TrailerPos=FVector(-323,204,0);
    double TrailerHeading=0,TrailerPitch=0,TrailerWheelAngle=0,DoorTimer=0;
    double CurrentGrossKg=14970.;
    double ArticulationDeg=0;
    bool JackknifeWarning=false;
    Haul::ESurface CurrentSurface=Haul::ESurface::Asphalt;
    FString Notice;
    double Phase=0,Wind=0,Hiss=0,SmoothedLoad=0,SoundRPM=625;
    FRandomStream Noise{72};
    bool LastBrake=false,Testing=false;
    int Frame=0;
    bool CheckKeys=false,KeysOK=true;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> PassengerView;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> PassengerMirror;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> SunLight;
    UPROPERTY() TObjectPtr<USkyLightComponent> SkyLightComp;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> HeightFogComp;
    UPROPERTY() TObjectPtr<USceneComponent> WiperL;
    UPROPERTY() TObjectPtr<USceneComponent> WiperR;
    UPROPERTY() TObjectPtr<USpotLightComponent> HeadlightL;
    UPROPERTY() TObjectPtr<USpotLightComponent> HeadlightR;
    UPROPERTY() TObjectPtr<AActor> RoadsideEventActor;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> HazardLamps;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RainVeil;
    bool HeadlightsOn = false;
    bool HeadlightsManualOverride = false;
    double WiperPhase = 0;
    double HazardBlink = 0;
    double RainScroll = 0;
    double RainNoise = 0;
    bool OverweightBridgeWarning = false;
    double OverweightWearCooldown = 0;

    // ---- Milestone 6: cross-file interface (see Documentation/M6_Spec.md) ----
    void MakeRadio();                 // Radio.cpp
    void UpdateRadio(double dt);      // Radio.cpp
    FString RadioNowPlaying() const;  // Radio.cpp
    void ApplyCabPaint();             // Rig.cpp
    bool TestMilestone6();            // HaulDriver.cpp
    bool OverlookPromptShown = false; // HaulDriver.cpp

    // ---- M6 Radio members (Radio.cpp owner only) ----
    UPROPERTY() TObjectPtr<USoundWaveProcedural> RadioWave;
    UPROPERTY() TObjectPtr<UAudioComponent> RadioAudio;
    TSharedPtr<struct FHaulRadioState> RadioState; // synth state, defined in Radio.cpp
    // ---- end M6 Radio members ----

    // ---- M6 Rig and trailer members (Rig.cpp / Trailer.cpp owner only) ----
    void MakeFlatbed();               // Trailer.cpp, called from MakeTrailer
    UPROPERTY() TObjectPtr<USceneComponent> TrailerVanGroup;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerFlatGroup;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerLumber;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> CabPaintMesh;
    Haul::FBatch CabPaintSource;
    int32 TrailerVisualState = -1;
    // ---- end M6 Rig and trailer members ----

    // ---- M6 Driver members (HaulDriver.cpp owner only) ----
    bool KeysM6Radio=true,KeysM6Tabs=true,KeysM6Options=true;
    int32 KeysM6Cash=0;
    // ---- end M6 Driver members ----
};

