#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "HaulMesh.h"
#include "HaulDriver.generated.h"

class UCameraComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class USoundWaveProcedural;
class UAudioComponent;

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
    void ResetRig();
    void Advance(double dt,double gas,double brake,double turn);
    void UpdateView(double dt);
    void UpdateTrailerVisuals(double dt);
    void UpdateSound(double gas,double brake);
    void ToggleLoad();
    void ToggleHitch();
    void TestDrive();
    void TestKeys(APlayerController* pc);
    bool TestLoadComparison();
    bool TestCircuit(bool loaded=false);
    void Message(FString text);
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> SideView;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Mirror;
    UPROPERTY() TObjectPtr<USoundWaveProcedural> Diesel;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineAudio;
    UPROPERTY() TObjectPtr<USceneComponent> Steering;
    UPROPERTY() TObjectPtr<USceneComponent> SpeedNeedle;
    UPROPERTY() TObjectPtr<USceneComponent> RevNeedle;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Wheels;
    UPROPERTY() TObjectPtr<AActor> Range;
    UPROPERTY() TObjectPtr<AActor> Trailer;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerRoot;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerCargo;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerDoorL;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerDoorR;
    UPROPERTY() TObjectPtr<USceneComponent> TrailerLandingGear;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> TrailerWheels;
    TArray<FBox2D> Obstacles;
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
};

