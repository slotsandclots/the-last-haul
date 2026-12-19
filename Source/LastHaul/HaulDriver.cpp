#include "HaulDriver.h"
#include "HaulMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"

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
        view->SetRelativeLocationAndRotation(V(51,sign*151.,254),FRotator(-11,sign*175.,0));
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
    MakeRange();
    MakeRig();
    ResetRig();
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
    UE_LOG(LogTemp,Display,TEXT("HAUL_READY - Millhaven tractor trial"));
}

void AHaulDriver::EndPlay(const EEndPlayReason::Type reason)
{
    EngineAudio->Stop();
    if(IsValid(Range)) Range->Destroy();
    Super::EndPlay(reason);
}

void AHaulDriver::Message(FString text){Notice=MoveTemp(text); NoticeTime=2.3;}
void AHaulDriver::ResetRig()
{
    Rear=V(-323,204,0);
    Speed=Heading=Steer=ShiftTime=Pan=Tilt=Distance=BodyPitch=BodyRoll=WheelAngle=Remainder=Shake=0;
    Reverse=Parked=false; Ignition=true; Gear=1; Rpm=625;
    SetActorLocationAndRotation(V(0,204,0),FRotator::ZeroRotator);
    UpdateView(0);
}

// Rear bogie bicycle model in SI units, converted to Unreal cm only at the road.
// Drive force is capped by traction at launch and available power once moving.
void AHaulDriver::Advance(double dt,double gas,double brake,double turn)
{
    const double v=fabs(Speed);
    const bool asphalt=Pavement(GetActorLocation());
    const double lock=FMath::Min(.655,atan(5.55*(asphalt?3.45:2.1)/FMath::Max(1.,v*v)));
    Steer=FMath::FInterpConstantTo(Steer,lock*turn,dt,(fabs(turn)>.01?.79:1.12)*(.28+lock));
    constexpr double ratios[]={0,13.0,8.1,5.25,3.43,2.29,1.55,1.08,.81};
    const double shaft=v*3.75*60/(2.*PI*.52);
    ShiftTime=FMath::Max(0.,ShiftTime-dt);
    if(!Reverse && Ignition && ShiftTime<=0){
        if(Gear<8 && shaft*ratios[Gear]>1780){++Gear;ShiftTime=.36;}
        else if(Gear>1 && shaft*ratios[Gear]<975){--Gear;ShiftTime=.23;}
    }
    const double ratio=Reverse?10.:ratios[Gear];
    if(!Ignition || Parked || brake>.08) gas=0;
    const double target=Ignition?FMath::Clamp(FMath::Max(625.+gas*505.,shaft*ratio),625.,2150.):0.;
    Rpm=FMath::FInterpTo(Rpm,target,dt,7.);
    const double limit=Reverse?4.2:30.5;
    const double torque=1460.*FMath::Clamp(1.-fabs(Rpm-1350)*.00038,.62,1.);
    const double drive=gas*FMath::Min(asphalt?17500.:11300.,torque*ratio*3.75*.86/.52)
        *FMath::Clamp((limit-v)*1.2,0.,1.)*(ShiftTime>.04?.08:1.);
    V dir(cos(Heading),sin(Heading),0);
    const double slope=(Elevation(Rear.X+555*dir.X)-Elevation(Rear.X))/555.;
    constexpr double mass=8620.;
    const double drag=3.9*v*v/mass+(asphalt?.098:.54)+((Ignition && gas<.01)?.19:0.);
    double pending=Speed+dt*(drive*(Reverse?-1:1)/mass-9.81*slope);
    const double loss=dt*(drag+FMath::Max(brake*(asphalt?5.15:3.25),Parked?6.:0.));
    pending=FMath::Sign(pending)*FMath::Max(0.,fabs(pending)-loss);
    if(fabs(pending)<.024 && gas==0 && fabs(slope)<.014) pending=0;
    double accel=(pending-Speed)/dt;
    Speed=pending;
    const double yawRate=Speed*tan(Steer)/5.55;
    const double nextHeading=Heading+yawRate*dt;
    const V ahead(cos(nextHeading),sin(nextHeading),0);
    const V next=Rear+(dir+ahead)*50.*Speed*dt;
    bool hit=false;
    // Overlapping discs cover bumper to rear frame. Only solid scenery blocks the rig.
    for(int i=0;i<5 && !hit;i++){
        V p=next+ahead*(i*169.-107.);
        const double endX=p.X-FMath::Clamp(p.X,First,Last);
        if(endX!=0 && hypot(endX,p.Y+Radius)>7440)hit=true;
        if(RoadDistance(p.X,p.Y)>1850 && !(p.X>-9900 && p.X<9000 && p.Y>0 && p.Y<5500)) hit=true;
        if(!hit) for(const auto& bounds:Obstacles){
            if(bounds.ComputeSquaredDistanceToPoint(FVector2D(p.X,p.Y))<121*121){hit=true;break;}
        }
    }
    if(hit){
        if(v>.5) Shake=.6;
        Speed=0;
        Message(TEXT("Obstruction   /   back away or press R to reset"));
    }else{
        Rear=next; Heading=nextHeading;
        Distance+=fabs(Speed)*dt;
        WheelAngle+=Speed/.52*dt;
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
    for(int j=0;j<Wheels.Num();j++)
        Wheels[j]->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(WheelAngle),j<2?FMath::RadiansToDegrees(Steer):0.,0));
    Steering->SetRelativeRotation(FRotator(-27,0,Steer*920));
    SpeedNeedle->SetRelativeRotation(FRotator(0,0,-124+fabs(Speed)*2.23694*3.05));
    RevNeedle->SetRelativeRotation(FRotator(0,0,-124+Rpm*.1));
    double rumble=(Pavement(loc)?.15:.95)*FMath::Min(fabs(Speed)/7.,1.)*sin(Distance*2.1);
    if(Outside){
        FRotator orbit(-15+Tilt,Pan,0);
        Camera->SetRelativeLocationAndRotation(V(-35,0,147)-orbit.Vector()*1340,orbit);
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
    if(LastBrake && brake<.1) Hiss=1.;
    LastBrake=brake>.1;
    // Six cylinders, four-stroke. Synthesize harmonics continuously across audio blocks.
    int count=(4800-Diesel->GetAvailableAudioByteCount())/2;
    if(count<128)return;
    TArray<int16> pcm;pcm.SetNumUninitialized(count);
    for(int i=0;i<count;i++){
        SoundRPM+=(Rpm-SoundRPM)*.0012;
        SmoothedLoad+=(gas-SmoothedLoad)*.0006;
        Phase=fmod(Phase+2*PI*SoundRPM/60./24000.,4*PI);
        double noise=Noise.FRand()*2.-1.;
        Wind+=(noise-Wind)*.12;
        double motor=(sin(Phase*3)+.39*sin(Phase*6)+.26*sin(Phase*9)+.13*sin(Phase*12)+.20*sin(Phase*1.5))
            *(.75+.15*cos(Phase*.5)+.1*Wind);
        double output=motor*(.13+.13*SmoothedLoad)*FMath::Min(1.,SoundRPM/600.)+
            Wind*fabs(Speed)*.006+noise*.072*Hiss;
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
    if(press(EKeys::Escape)||press(EKeys::Gamepad_Special_Right)||press(EKeys::F1)){
        ShowHelp=!ShowHelp; EngineAudio->SetPaused(ShowHelp);
    }
    if(ShowHelp){
        if(press(EKeys::Q)) UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);
        return;
    }
    if(Testing){TestDrive();return;}
    NoticeTime-=dt;
    if(press(EKeys::R)||press(EKeys::Gamepad_FaceButton_Top)){ResetRig();Message(TEXT("Back at the line"));}
    if(press(EKeys::V)||press(EKeys::Gamepad_FaceButton_Right)){
        if(fabs(Speed)>.35) Message(TEXT("Stop first to change direction"));
        else {Reverse=!Reverse; Gear=1; Speed=0; Message(Reverse?TEXT("Reverse selected"):TEXT("Drive selected"));}
    }
    if(press(EKeys::SpaceBar)||press(EKeys::Gamepad_FaceButton_Bottom)){
        Parked=!Parked; Hiss=1.;
        Message(Parked?TEXT("Parking brake set"):TEXT("Parking brake released"));
    }
    if(press(EKeys::I)){
        if(fabs(Speed)<.25){Ignition=!Ignition;Message(Ignition?TEXT("Engine started"):TEXT("Engine off   /   I to start"));}
        else Message(TEXT("Stop first to turn off the engine"));
    }
    if(press(EKeys::C)||press(EKeys::Gamepad_FaceButton_Left)){Outside=!Outside;Pan=Tilt=0;}
    if(press(EKeys::M)){
        ShowMirror=!ShowMirror;
        SideView->FOVAngle=PassengerView->FOVAngle=ShowMirror?38.f:56.f;
        Message(ShowMirror?TEXT("Mirrors   /   Normal"):TEXT("Mirrors   /   Wide"));
    }
    if(press(EKeys::H))ShowHUD=!ShowHUD;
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
    UpdateView(dt);
    UpdateSound(gas,brake);
}

void AHaulDriver::TestDrive()
{
    // In-engine smoke run. Fixed inputs only when started with -HaulCheck.
    ++Frame;
    auto snap=[&](const TCHAR* id){
        if(!FParse::Param(FCommandLine::Get(),TEXT("nullrhi"))) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString(id)+TEXT(".png"),true,false);
    };
    if(Frame==55)snap(TEXT("Cab"));
    if(Frame==64){Outside=true;Pan=137;Tilt=-1;}
    if(Frame==96)snap(TEXT("Tractor"));
    if(Frame==100){Outside=false;Pan=Tilt=0;}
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
        ok &= TestCircuit();
        UE_LOG(LogTemp,Display,TEXT("HAUL_TEST %s peak %.1f mph brake reverse steer reset hold"),ok?TEXT("PASS"):TEXT("FAIL"),peak*2.23694);
        ResetRig();
        Outside=true;Pan=-29;
    }
    if(Frame==870)snap(TEXT("Chase"));
    if(Frame==874){ResetRig();Outside=false;Pan=61;}
    if(Frame==912)snap(TEXT("Passenger"));
    if(Frame==915){Pan=0;Rear.X=72500;Speed=9;Gear=5;Rpm=1420;}
    if(Frame==957)snap(TEXT("Bend"));
    if(Frame==963)FPlatformMisc::RequestExit(false);
    UpdateView(1./60.);
}

// Follow the right lane by aiming 10 m ahead at 20 mph. This uses the same
// steering rate, traction, obstructions and brakes as the real driver.
bool AHaulDriver::TestCircuit()
{
    ResetRig();
    constexpr double r=Radius+204, length=Last-First;
    const double circuit=2*length+2*PI*r;
    double worst=0;
    for(int i=0;i<39500 && Distance*100<circuit;i++){
        double s=fmod(Distance*100-First-323+1000,circuit);
        V aim;
        if(s<length)aim=V(First+s,204,0);
        else if(s<length+PI*r){double a=(s-length)/r;aim=V(Last+sin(a)*r,-Radius+cos(a)*r,0);}
        else if(s<2*length+PI*r)aim=V(Last-(s-length-PI*r),-Radius-r,0);
        else {double a=(s-2*length-PI*r)/r;aim=V(First-sin(a)*r,-Radius-cos(a)*r,0);}
        const V diff=aim-Rear;
        double requested=atan(1110.*(-sin(Heading)*diff.X+cos(Heading)*diff.Y)/FMath::Max(1.,diff.SizeSquared()));
        double available=FMath::Min(.655,atan(5.55*3.45/FMath::Max(1.,Speed*Speed)));
        Advance(1./120.,FMath::Clamp(9.-Speed,0.,1.),FMath::Clamp(Speed-9.1,0.,1.),FMath::Clamp(requested/available,-1.,1.));
        double offset=hypot(Rear.X-FMath::Clamp(Rear.X,First,Last),Rear.Y+Radius)-r;
        worst=FMath::Max(worst,fabs(offset));
    }
    bool ok=Distance*100>=circuit && worst<110;
    UE_LOG(LogTemp,Display,TEXT("HAUL_CIRCUIT %s %.1f m, max error %.1f cm"),ok?TEXT("PASS"):TEXT("FAIL"),Distance,worst);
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
    tap(230,EKeys::R);
    if(Frame==240)KeysOK &= !Parked && !Reverse && Distance==0;
    tap(250,EKeys::Escape);
    if(Frame==264){
        KeysOK &= ShowHelp;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Controls.png"),true,false);
    }
    tap(270,EKeys::Escape);
    if(Frame==295){
        UE_LOG(LogTemp,Display,TEXT("HAUL_INPUT %s"),(KeysOK && !ShowHelp)?TEXT("PASS"):TEXT("FAIL"));
        FPlatformMisc::RequestExit(false);
    }
}

