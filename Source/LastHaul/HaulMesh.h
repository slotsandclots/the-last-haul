#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace Haul
{
using V=FVector;
inline FLinearColor Paint(uint32 rgb)
{
    return FLinearColor::FromSRGBColor(FColor((rgb>>16)&255,(rgb>>8)&255,rgb&255));
}
// A material batch has one draw section. Build once, then move with the vehicle.
struct FBatch
{
    TArray<V> P,N;
    TArray<int32> I;
    TArray<FLinearColor> C;
    TArray<FVector2D> UV;
    void Quad(V a,V b,V c,V d,uint32 col, float scale=300.f)
    {
        int n=P.Num();
        V normal=V::CrossProduct(b-a,d-a).GetSafeNormal();
        const double w=(b-a).Size()/scale, h=(d-a).Size()/scale;
        FLinearColor color=Paint(col);
        P.Append({a,b,c,d});
        UV.Append({{0,0},{w,0},{w,h},{0,h}});
        for(int j=0;j<4;j++){N.Add(normal); C.Add(color);}
        I.Append({n,n+2,n+1,n,n+3,n+2});
    }
    void Box(V o,V size,uint32 col,FRotator rot=FRotator::ZeroRotator)
    {
        const FQuat q=rot.Quaternion();
        V x=q.GetAxisX()*size.X*.5, y=q.GetAxisY()*size.Y*.5,z=q.GetAxisZ()*size.Z*.5;
        auto face=[&](V a,V b,V c){
            Quad(o+c-a-b,o+c+a-b,o+c+a+b,o+c-a+b,col);
            Quad(o-c-a+b,o-c+a+b,o-c+a-b,o-c-a-b,col);
        };
        face(x,y,z);face(y,z,x);face(z,x,y);
    }
    void Beam(V a,V b,double width,double depth,uint32 col)
    {
        Box((a+b)*.5,V((b-a).Size(),width,depth),col,(b-a).Rotation());
    }
    // Tapered cylinders with independent end radii, in cm.
    void Tube(V a,V b,double r,double t,uint32 col,int sides=12,bool cap=true)
    {
        V dir=(b-a).GetSafeNormal(),u,v;
        dir.FindBestAxisVectors(u,v);
        v=dir^u;
        V old=u;
        for(int j=1;j<=sides;j++){
            const double ang=2*PI*j/sides;
            V next=u*cos(ang)+v*sin(ang);
            Quad(a+old*r,a+next*r,b+next*t,b+old*t,col);
            if(cap){
                Quad(a,a+next*r,a+next*r,a+old*r,col);
                Quad(b,b+old*t,b+old*t,b+next*t,col);
            }
            old=next;
        }
    }
    void Round(V a,V b,double radius,uint32 col,int sides=12)
    {
        Tube(a,b,radius,radius,col,sides);
    }
    UProceduralMeshComponent* Finish(AActor* owner,USceneComponent* parent,const TCHAR* mat=TEXT("/Game/Haul/M_Finish.M_Finish"),bool shadow=true)
    {
        auto* comp=NewObject<UProceduralMeshComponent>(owner);
        comp->SetupAttachment(parent);
        comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        comp->SetCastShadow(shadow);
        comp->SetCanEverAffectNavigation(false);
        comp->CreateMeshSection_LinearColor(0,P,I,N,UV,C,{},false,false);
        auto* material=LoadObject<UMaterialInterface>(nullptr,mat);
        if(!material) UE_LOG(LogTemp,Error,TEXT("Missing material %s"),mat);
        comp->SetMaterial(0,material);
        comp->RegisterComponent();
        *this=FBatch();
        return comp;
    }
};
constexpr double First=-12500,Last=79500,Radius=7000;
inline double Elevation(double x)
{
    // One smooth hill, 7.4 m high. No discontinuities at either end.
    const double u=FMath::Clamp((x-15000.)/39500.,0.,1.);
    return 370.*(1.-cos(2.*PI*u));
}
inline double RoadDistance(double x,double y)
{
    return fabs(hypot(x-FMath::Clamp(x,First,Last),y+Radius)-Radius);
}
enum class ESurface : uint8
{
    Dirt = 0,
    Asphalt = 1,
    Gravel = 2,
    BridgeSeam = 3
};
inline bool InMillhavenYard(V p)
{
    return p.X>-9600 && p.X<8700 && p.Y>=0 && p.Y<5250;
}
inline bool InRivertonYard(V p)
{
    return p.X>56000 && p.X<67000 && p.Y<=-2*Radius && p.Y>-2*Radius-5400;
}
inline bool InMillhavenLoadBay(V p)
{
    return p.X >= 2450 && p.X <= 5250 && p.Y >= 3650 && p.Y <= 4650;
}
inline bool InMillhavenServiceBay(V p)
{
    return p.X >= -2400 && p.X <= 0 && p.Y >= 3750 && p.Y <= 4950;
}
inline bool InRivertonPullBay(V p)
{
    return p.X >= 61200 && p.X <= 65600 && p.Y >= -19150 && p.Y <= -18050;
}
inline bool InRivertonReverseBay(V p)
{
    return p.X >= 57800 && p.X <= 59200 && p.Y >= -19450 && p.Y <= -17050;
}
inline bool OnGravelApron(V p)
{
    return p.X>56000 && p.X<67000 && p.Y<-2*Radius-435 && p.Y>-2*Radius-1550;
}
inline bool OnBridgeSeam(V p)
{
    return fabs(p.Y+2*Radius)<=460 && (fabs(p.X-68200)<45 || fabs(p.X-73200)<45);
}
inline bool OnRidgeCutoff(V p)
{
    if(p.Y>435 || p.Y<-2*Radius-435) return false;
    const double dx=fabs(p.X-55200);
    if(dx<435) return true;
    if(p.Y>-1500 && p.Y<=435 && dx<435+1150*FMath::Clamp(1.-fabs(p.Y)/1500.,0.,1.)) return true;
    if(p.Y<-2*Radius+1500 && p.Y>=-2*Radius-435 && dx<435+1150*FMath::Clamp(1.-fabs(p.Y+2*Radius)/1500.,0.,1.)) return true;
    return false;
}
inline bool OnCutoffBridge(V p)
{
    return fabs(p.X-55200)<480 && p.Y<=-5600 && p.Y>=-8400;
}
inline bool OnCutoffGravel(V p)
{
    return fabs(p.X-55200)<435 && p.Y<-2000 && p.Y>-12000 && !OnCutoffBridge(p);
}
inline bool InPineCreekYard(V p)
{
    return p.X>-5200 && p.X<6200 && p.Y<=-2*Radius && p.Y>-2*Radius-5400;
}
inline bool OnPineCreekGravel(V p)
{
    return p.X>-5200 && p.X<6200 && p.Y<-2*Radius-435 && p.Y>-2*Radius-1700;
}
inline bool InPineCreekBay(V p)
{
    return p.X>=-3400 && p.X<=1200 && p.Y>=-19050 && p.Y<=-17850;
}
inline bool InRoadsideEventZone(V p)
{
    return p.X>=10200 && p.X<=14800 && p.Y>=-15600 && p.Y<=-14250;
}
// Kettle Brook Overlook: optional gravel pull-through on the outer (north) side of US 2 at the hill crest.
// Entry taper X=28950..32150, parking pad X=32150..37350, exit taper X=37350..40550. Ground follows Elevation(x).
constexpr double OverlookEntryX=28950,OverlookPadX0=32150,OverlookPadX1=37350,OverlookExitX=40550;
constexpr double OverlookRoadEdge=435,OverlookPadY0=600,OverlookPadY1=1800;
// Outer (north) edge of the drivable loop at a given X. Equals the highway edge outside the loop.
inline double OverlookOuterEdge(double x)
{
    if(x<=OverlookEntryX || x>=OverlookExitX) return OverlookRoadEdge;
    const double t=x<OverlookPadX0?(x-OverlookEntryX)/(OverlookPadX0-OverlookEntryX)
        :x>OverlookPadX1?(OverlookExitX-x)/(OverlookExitX-OverlookPadX1):1.;
    return OverlookRoadEdge+(OverlookPadY1-OverlookRoadEdge)*t*t*(3.-2.*t);
}
inline bool InOverlookZone(V p)
{
    return p.X>=OverlookPadX0 && p.X<=OverlookPadX1 && p.Y>=OverlookPadY0 && p.Y<=OverlookPadY1;
}
inline bool OnOverlookLoop(V p)
{
    return p.Y>=OverlookRoadEdge && p.X>OverlookEntryX && p.X<OverlookExitX && p.Y<=OverlookOuterEdge(p.X);
}
inline ESurface SurfaceAt(V p)
{
    if(OnBridgeSeam(p) || (fabs(p.X-55200)<460 && (fabs(p.Y+5600)<45 || fabs(p.Y+8400)<45))) return ESurface::BridgeSeam;
    if(OnGravelApron(p) || OnPineCreekGravel(p) || OnCutoffGravel(p) || InRoadsideEventZone(p) || OnOverlookLoop(p)) return ESurface::Gravel;
    if(RoadDistance(p.X,p.Y)<435 || OnRidgeCutoff(p) || OnCutoffBridge(p) || InMillhavenYard(p) || InRivertonYard(p) || InPineCreekYard(p)) return ESurface::Asphalt;
    return ESurface::Dirt;
}
inline bool Pavement(V p)
{
    const ESurface surface=SurfaceAt(p);
    return surface==ESurface::Asphalt || surface==ESurface::BridgeSeam;
}
}

