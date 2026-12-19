#include "HaulDriver.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "HaulMesh.h"

void AHaulHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* d=Cast<AHaulDriver>(PlayerOwner->GetPawn());
    if(!d || !Canvas || (!d->ShowHUD && !d->ShowHelp)) return;
    const float s=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float w=Canvas->SizeX/s,h=Canvas->SizeY/s;
    FLinearColor ink(.006f,.012f,.013f,.89f),cream=Haul::Paint(0xfff4db),gold=Haul::Paint(0xf7aa4b),soft=Haul::Paint(0xc1cfc6);
    auto rect=[&](float x,float y,float a,float b,FLinearColor rgb){DrawRect(rgb,x*s,y*s,a*s,b*s);};
    auto txt=[&](float x,float y,FString t,float size,FLinearColor color){
        DrawText(t,color,x*s,y*s,GEngine->GetLargeFont(),size*s*1.16f);
    };
    const float x=w-274,y=h-117;
    rect(x,y,252,93,ink);rect(x,y,4,93,gold);
    txt(x+17,y+6,FString::Printf(TEXT("%02d"),(int32)FMath::RoundToInt(fabs(d->Speed)*2.23694)),2.6f,cream);
    txt(x+87,y+26,TEXT("MPH"),.95f,soft);
    FString gear=d->Parked?TEXT("PARK"):d->Reverse?TEXT("R"):FString::Printf(TEXT("D%d"),d->Gear);
    txt(x+175,y+10,gear,d->Parked?1.25f:1.95f,gold);
    rect(x+19,y+59,211,3,Haul::Paint(0x4b5857));
    rect(x+19,y+59,d->Rpm*.093,3,gold);
    txt(x+18,y+66,FString::Printf(TEXT("%4d RPM"),(int32)FMath::RoundToInt(d->Rpm)),.91f,cream);
    txt(x+138,y+66,FString::Printf(TEXT("%.2f MI"),d->Distance/1609.344),.91f,soft);
    if(d->Distance<40 || d->NoticeTime>0 || d->Parked || !d->Ignition){
        const FString msg=d->NoticeTime>0?d->Notice:!d->Ignition?TEXT("I   Start engine"):d->Parked?TEXT("SPACE   Release parking brake"):
            TEXT("W   Accelerate     S   Brake     A / D   Steer     ESC   Controls");
        rect(22,h-68,485,44,ink);txt(36,h-56,msg,1.,cream);
    }
    if(!d->ShowHelp) return;
    rect(0,0,w,h,FLinearColor(.002f,.005f,.007f,.58f));
    float a=w/2-360,b=h/2-276;
    rect(a,b,720,552,ink);rect(a,b,720,4,gold);
    txt(a+34,b+24,TEXT("THE LAST HAUL"),1.97f,cream);
    txt(a+34,b+70,TEXT("MILLHAVEN    /    PRACTICE CIRCUIT                      PAUSED"),1.04f,gold);
    const TCHAR* rows[][3]={
        {TEXT("Accelerate / brake"),TEXT("W / S"),TEXT("RT / LT")},
        {TEXT("Steer"),TEXT("A / D"),TEXT("Left stick")},
        {TEXT("Drive / reverse at rest"),TEXT("V"),TEXT("B")},
        {TEXT("Parking brake"),TEXT("Space"),TEXT("A")},
        {TEXT("Cab / chase"),TEXT("C"),TEXT("X")},
        {TEXT("Look around"),TEXT("Hold right mouse"),TEXT("Right stick")},
        {TEXT("Center view"),TEXT("F"),TEXT("Click right stick")},
        {TEXT("Reset truck"),TEXT("R"),TEXT("Y")},
        {TEXT("Engine on / off"),TEXT("I at rest"),TEXT("")},
        {TEXT("Mirror zoom / HUD"),TEXT("M / H"),TEXT("")}
    };
    for(int i=0;i<10;i++){
        float yy=b+122+i*34;
        txt(a+34,yy,rows[i][0],1.04f,soft);
        txt(a+305,yy,rows[i][1],1.04f,cream);
        txt(a+504,yy,rows[i][2],1.04f,cream);
    }
    rect(a+34,b+478,652,1,Haul::Paint(0x576660));
    txt(a+34,b+499,TEXT("ESC / START    Resume"),1.08f,gold);
    txt(a+505,b+499,TEXT("Q    Quit game"),1.08f,cream);
}

