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
    FLinearColor alert=Haul::Paint(0xff6347),warnInk(.065f,.012f,.010f,.93f),gravelCol=Haul::Paint(0xd4c3a3);
    auto rect=[&](float x,float y,float a,float b,FLinearColor rgb){DrawRect(rgb,x*s,y*s,a*s,b*s);};
    auto txt=[&](float x,float y,FString t,float size,FLinearColor color){
        DrawText(t,color,x*s,y*s,GEngine->GetLargeFont(),size*s*1.16f);
    };
    const float cardW=268.f,x=w-cardW-22.f,y=h-117.f;
    if(d->ShowHUD){
        // Main lower-right instrument card
        rect(x,y,cardW,93,ink);rect(x,y,4,93,gold);
        txt(x+17,y+6,FString::Printf(TEXT("%02d"),(int32)FMath::RoundToInt(fabs(d->Speed)*2.23694)),2.6f,cream);
        txt(x+89,y+26,TEXT("MPH"),.95f,soft);
        FString gear=d->Parked?TEXT("PARK"):d->Reverse?TEXT("R"):FString::Printf(TEXT("D%d"),d->Gear);
        txt(x+184,y+10,gear,d->Parked?1.25f:1.95f,gold);
        rect(x+19,y+59,228,3,Haul::Paint(0x4b5857));
        rect(x+19,y+59,FMath::Clamp(d->Rpm,0.,2260.)/2260.*228.,3,gold);
        txt(x+18,y+66,FString::Printf(TEXT("%4d RPM"),(int32)FMath::RoundToInt(d->Rpm)),.91f,cream);
        txt(x+150,y+66,FString::Printf(TEXT("%.2f MI"),d->Distance/1609.344),.91f,soft);

        // Compact rig / load / gross weight strip directly above instrument card
        const float sy=y-36.f;
        const FString rigLabel=!d->TrailerAttached?TEXT("TRACTOR ONLY"):d->TrailerLoaded?TEXT("LOADED VAN"):TEXT("EMPTY VAN");
        const FLinearColor rigCol=!d->TrailerAttached?soft:d->TrailerLoaded?gold:cream;
        const int32 grossLb=FMath::RoundToInt((d->CurrentGrossKg*2.20462)/100.0)*100;
        const FString weightLabel=grossLb>=1000
            ? FString::Printf(TEXT("%d,%03d LB"),grossLb/1000,grossLb%1000)
            : FString::Printf(TEXT("%d LB"),grossLb);
        rect(x,sy,cardW,30,ink);rect(x,sy,4,30,rigCol);
        txt(x+16,sy+6,rigLabel,.86f,rigCol);
        float ww=0.f,wh=0.f;
        GetTextSize(weightLabel,ww,wh,GEngine->GetLargeFont(),.86f*s*1.16f);
        txt(FMath::Max(x+152.f,x+cardW-14.f-ww/s),sy+6,weightLabel,.86f,cream);

        // Conditional angle / jackknife and off-asphalt surface indicators stacked cleanly above
        float tagY=sy-34.f;
        const double absAng=fabs(d->ArticulationDeg);
        if(d->TrailerAttached && (absAng>5. || d->JackknifeWarning)){
            const int32 deg=(int32)FMath::RoundToInt(absAng);
            const FLinearColor angBg=d->JackknifeWarning?warnInk:ink;
            const FLinearColor angCol=d->JackknifeWarning?alert:(absAng>35.?gold:cream);
            const FString angText=d->JackknifeWarning
                ? FString::Printf(TEXT("JACKKNIFE   %d DEG"),deg)
                : FString::Printf(TEXT("TRAILER   %d DEG"),deg);
            rect(x,tagY,cardW,28,angBg);rect(x,tagY,4,28,angCol);
            txt(x+16,tagY+5,angText,.86f,angCol);
            tagY-=34.f;
        }
        if(d->CurrentSurface==Haul::ESurface::Gravel || d->CurrentSurface==Haul::ESurface::Dirt){
            const bool isGravel=d->CurrentSurface==Haul::ESurface::Gravel;
            const float tagW=112.f;
            rect(x+cardW-tagW,tagY,tagW,28,ink);rect(x+cardW-tagW,tagY,4,28,gravelCol);
            txt(x+cardW-tagW+16,tagY+5,isGravel?TEXT("GRAVEL"):TEXT("DIRT"),.86f,gravelCol);
        }

        // Initial driving hint / live notice bar (lower-left)
        if(d->Distance<40 || d->NoticeTime>0 || d->Parked || !d->Ignition){
            const FString msg=d->NoticeTime>0?d->Notice:!d->Ignition?TEXT("I   Start engine"):d->Parked?TEXT("SPACE   Release parking brake"):
                TEXT("W / S   Drive     A / D   Steer     L   Load     T   Hitch     ESC   Controls");
            const float hintScale=.95f;
            float tw=0.f,th=0.f;
            GetTextSize(msg,tw,th,GEngine->GetLargeFont(),hintScale*s*1.16f);
            const float boxW=FMath::Clamp(tw/s+32.f,260.f,x-44.f);
            rect(22,h-68,boxW,44,ink);rect(22,h-68,4,44,gold);
            txt(38,h-56,msg,hintScale,cream);
        }
    }
    if(!d->ShowHelp) return;
    rect(0,0,w,h,FLinearColor(.002f,.005f,.007f,.58f));
    float a=w/2-360,b=h/2-310;
    rect(a,b,720,620,ink);rect(a,b,720,4,gold);
    txt(a+34,b+24,TEXT("THE LAST HAUL"),1.97f,cream);
    txt(a+34,b+70,TEXT("MILLHAVEN  -  RIVERTON    /    MILESTONE 1 DRIVING PROOF      PAUSED"),.94f,gold);
    const TCHAR* rows[][3]={
        {TEXT("Accelerate / brake"),TEXT("W / S"),TEXT("RT / LT")},
        {TEXT("Steer"),TEXT("A / D"),TEXT("Left stick")},
        {TEXT("Drive / reverse at rest"),TEXT("V"),TEXT("B")},
        {TEXT("Parking brake"),TEXT("Space"),TEXT("A")},
        {TEXT("Empty / loaded van (stopped)"),TEXT("L"),TEXT("D-Pad Up")},
        {TEXT("Hitch / unhitch (stopped)"),TEXT("T"),TEXT("D-Pad Down")},
        {TEXT("Cab / chase"),TEXT("C"),TEXT("X")},
        {TEXT("Look around"),TEXT("Hold right mouse"),TEXT("Right stick")},
        {TEXT("Center view"),TEXT("F"),TEXT("Click right stick")},
        {TEXT("Reset truck"),TEXT("R"),TEXT("Y")},
        {TEXT("Engine on / off"),TEXT("I at rest"),TEXT("")},
        {TEXT("Mirror zoom / HUD"),TEXT("M / H"),TEXT("")}
    };
    for(int i=0;i<12;i++){
        float yy=b+122+i*34;
        txt(a+34,yy,rows[i][0],1.0f,soft);
        txt(a+332,yy,rows[i][1],1.0f,cream);
        txt(a+516,yy,rows[i][2],1.0f,cream);
    }
    rect(a+34,b+546,652,1,Haul::Paint(0x576660));
    txt(a+34,b+567,TEXT("ESC / START    Resume"),1.08f,gold);
    txt(a+516,b+567,TEXT("Q    Quit game"),1.08f,cream);
}

