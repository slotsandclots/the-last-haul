#include "HaulDriver.h"
#include "HaulMesh.h"
#include "Engine/World.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/TextRenderComponent.h"

using namespace Haul;
void AHaulDriver::MakeRange()
{
    Range=GetWorld()->SpawnActor<AActor>();
    auto* root=NewObject<USceneComponent>(Range);
    Range->SetRootComponent(root);root->RegisterComponent();
    auto* sky=NewObject<USkyAtmosphereComponent>(Range);
    sky->SetupAttachment(root);sky->RegisterComponent();
    auto* sun=NewObject<UDirectionalLightComponent>(Range);
    sun->SetupAttachment(root);sun->SetMobility(EComponentMobility::Movable);
    sun->SetRelativeRotation(FRotator(-32,47,0));
    sun->SetAtmosphereSunLight(true);
    sun->SetLightColor(FLinearColor(1.f,.84f,.65f));
    sun->SetIntensity(6.3f);
    sun->SetDynamicShadowDistanceMovableLight(14000);
    sun->RegisterComponent();
    auto* fill=NewObject<USkyLightComponent>(Range);
    fill->SetupAttachment(root);fill->SetMobility(EComponentMobility::Movable);
    fill->SetRealTimeCapture(true);fill->SetIntensity(1.65f);fill->RegisterComponent();
    auto* fog=NewObject<UExponentialHeightFogComponent>(Range);
    fog->SetupAttachment(root);
    fog->SetFogDensity(.012f);
    fog->SetFogHeightFalloff(.19f);
    fog->SetStartDistance(3800);
    fog->SetFogInscatteringColor(FLinearColor(.61f,.69f,.76f));
    fog->RegisterComponent();

    auto block=[&](double x,double y,double sx,double sy){
        Obstacles.Emplace(FVector2D(x-sx/2,y-sy/2),FVector2D(x+sx/2,y+sy/2));
    };
    FRandomStream rand(317);
    auto random=[&](double a,double b)->double{return rand.FRandRange(a,b);};
    FBatch land,road,paint,props,trees,water,lamps;
    auto ground=[](double x,double y,double h=0.){return V(x,y,Elevation(x)+h);};
    // A 2.28 km stadium circuit. Both straights share exactly the same hill.
    for(double x=-22000;x<89500;x+=250){
        for(double y=-26500;y<10000;y+=3650){
            land.Quad(ground(x,y,-6),ground(x+250,y,-6),ground(x+250,y+3650,-6),ground(x,y+3650,-6),0x898445,530);
        }
    }
    land.Box({33000,-7000,-69},{500000,500000,100},0x72763e);
    auto segment=[&](V start,V end,V right0,V right1,bool inYard,bool isBridge=false){
        auto strip=[&](FBatch& b,double y0,double y1,double h,uint32 color){
            V z(0,0,h);
            b.Quad(start+right0*y0+z,end+right1*y0+z,end+right1*y1+z,start+right0*y1+z,color,315);
        };
        if(!isBridge)strip(land,-530,530,-3,0xa89475);
        strip(road,-435,435,0,0x56585a);
        for(double offset:{-300.,-108.,108.,300.})
            strip(road,offset-26,offset+26,.29,0x505153);
        for(double offset:{-12.,12.})strip(paint,offset-6,offset+6,1.65,0xf4b731);
        strip(paint,-391,-380,1.65,0xe8dfbf);
        if(!inYard)strip(paint,380,391,1.65,0xe8dfbf);
    };
    for(double x=First;x<Last;x+=250){
        segment(ground(x,0),ground(x+250,0),V::RightVector,V::RightVector,x>=-9500&&x<8750);
        segment(ground(x+250,-2*Radius),ground(x,-2*Radius),-V::RightVector,-V::RightVector,x>=56000&&x<67000,x>=68250&&x<73000);
    }
    for(int side:{-1,1}){
        const V origin(side>0?Last:First,-Radius,0);
        auto radial=[&](double i){return V(side*sin(PI*i/100),side*cos(PI*i/100),0);};
        for(int i=0;i<100;i++){
            V a=radial(i),b=radial(i+1);
            segment(origin+a*Radius,origin+b*Radius,a,b,false);
            if(i%6==0){
                V p=origin+a*568+Radius*a;
                V q=origin+radial(i+6)*7568;
                props.Beam(p+V(0,0,81),q+V(0,0,81),13,26,0xb2b5aa);
                props.Box(p+V(0,0,45),{17,17,100},0x63533d);
                if(i%12==0){
                    const V across(a.Y,-a.X,0);
                    const V mid=p+V(0,0,181);
                    props.Box(p+V(0,0,116),{9,9,179},0x706957);
                    props.Box(mid,{8,78,96},0xf6b323,across.Rotation());
                    for(int z:{-1,1}){
                        V begin=mid-across*6-a*16;
                        props.Beam(begin,begin+a*31+V(0,0,z*34.),13,14,0x202320);
                    }
                }
            }
        }
    }
    // Paved practice apron, reverse bays and traffic cones.
    road.Box({-450,2785,-2.5},{18300,4950,4},0x676668);
    for(int i=0;i<9;i++){
        paint.Box({-7600.+i*540,4120,1},{12,1730,1},0xe6dfc3);
    }
    paint.Box({-5440,4960,1},{4330,13,1},0xe6dfc3);
    auto cone=[&](double x,double y){
        V p=ground(x,y);
        props.Box(p+V(0,0,3),{47,47,6},0x2f3230);
        props.Tube(p+V(0,0,6),p+V(0,0,77),18,4,0xf05418,10);
        for(double z:{32.,52.})props.Tube(p+V(0,0,z),p+V(0,0,z+10),20-z*.196,18-z*.196,0xfff4d8,10,false);
    };
    for(int i=0;i<9;i++) cone(-7600.+i*540,3260);
    for(int i=0;i<6;i++)for(int side:{-1,1})cone(1600.+i*1040,204.+side*199);
    // Keep slalom practice cones south of Y=2400 so semis have a clean turning apron into Load & Service bays.
    for(int i=0;i<5;i++)cone(550.+i*1000,1680.+(i%2)*680.);
    for(double at:{7300.,13200.,63000.,72500.}){
        paint.Box(ground(at,201,2),{34,350,2},0xfbf3d4);
    }
    for(int i=0;i<10;i++)paint.Box({-8900.+i*1810,390,2},{560,12,2},0xe8dfbf);
    auto label=[&](V p,double yaw,double height,FString title,FColor color){
        auto* text=NewObject<UTextRenderComponent>(Range);
        text->SetupAttachment(root);text->SetRelativeLocationAndRotation(p,FRotator(0,yaw,0));
        text->SetText(FText::FromString(title));
        text->SetHorizontalAlignment(EHTA_Center);text->SetVerticalAlignment(EVRTA_TextCenter);
        text->SetTextRenderColor(color);text->SetWorldSize(height);
        text->SetCastShadow(false);text->RegisterComponent();
    };
    auto sign=[&](double x,double y,FString title,uint32 bg,int direction=1){
        const double w=FMath::Max(291.,title.Len()*24.+32.);
        V p=ground(x,y);
        props.Box(p+V(0,0,116),{11,11,238},0x736752);
        props.Box(p+V(0,0,244),{12,w,101},0xf1e7d5);
        props.Box(p+V(-direction*7.,0,244),{5,w-9.,93},bg);
        label(p+V(-direction*11.,0,244),direction==1?180:0,42,title,FColor::White);
        block(x,y,15,15);
    };
    sign(4850,588,TEXT("MILLHAVEN"),0x154f39);
    sign(12600,580,TEXT("GRADE   6%"),0x854724);
    sign(58000,601,TEXT("BRAKE TEST"),0x854724);
    sign(72400,586,TEXT("BEND  20 MPH"),0x854724);
    sign(74800,-14585,TEXT("RIVERTON BRIDGE"),0x854724,-1);
    sign(67650,-14585,TEXT("RIVERTON MILL"),0x154f39,-1);
    sign(67280,-14860,TEXT("GRAVEL APRON"),0x854724,-1);
    sign(19500,-14585,TEXT("YARD    0.2 MI"),0x154f39,-1);
    sign(-6000,-14585,TEXT("BEND  20 MPH"),0x854724,-1);
    // Iconic New England US 2 / VT 14 route shield signs (all placed at RoadDistance >= 720).
    auto routeShield=[&](double x,double y,FString code,FString dirText,bool isUS,int direction){
        V p=ground(x,y);
        props.Box(p+V(0,0,124),{11,11,254},0x6d614e);
        props.Box(p+V(0,0,260),{10,196,154},0xf1e7d5);
        props.Box(p+V(-direction*6.,0,260),{4,186,144},0x16523a);
        // White route shield plaque centered on the upper green board.
        props.Box(p+V(-direction*8.5,0,274),{3,104,76},0xf5f0e2);
        props.Box(p+V(-direction*9.5,0,298),{2,96,18},isUS?0x1f2523:0x16523a);
        label(p+V(-direction*11.5,0,266),direction==1?180:0,34,code,FColor(22,26,24));
        label(p+V(-direction*11.5,0,210),direction==1?180:0,24,dirText,FColor(246,241,226));
        block(x,y,16,16);
    };
    routeShield(10200,720,TEXT("US 2"),TEXT("EAST"),true,1);
    routeShield(34500,720,TEXT("VT 14"),TEXT("NORTH"),false,1);
    routeShield(54500,-14720,TEXT("US 2"),TEXT("WEST"),true,-1);
    routeShield(29000,-14720,TEXT("VT 14"),TEXT("SOUTH"),false,-1);

    // Scenic New England timber post-and-rail roadside guardrails (strictly outside RoadDistance >= 690).
    auto timberGuardrail=[&](double x0,double x1,double y){
        const double step=320.;
        for(double x=x0;x<x1;x+=step){
            const double nx=FMath::Min(x+step,x1);
            V a=ground(x,y), b=ground(nx,y);
            props.Box(a+V(0,0,46),{18,18,96},0x61503c);
            props.Beam(a+V(0,0,76),b+V(0,0,76),10,18,0x857157);
            props.Beam(a+V(0,0,44),b+V(0,0,44),8,14,0x78654d);
        }
        V endP=ground(x1,y);
        props.Box(endP+V(0,0,46),{18,18,96},0x61503c);
    };
    timberGuardrail(14800,22800,-690);
    timberGuardrail(28000,41000,690);
    timberGuardrail(36000,49000,-14690);
    timberGuardrail(12000,18500,-13310);

    // Helper for stenciling crisp block-letter pavement markings (rightDir/upDir in XY plane).
    auto paintWord=[&](const FString& word,V center,V rightDir,V upDir,double cw,double ch,double step,uint32 col){
        const double t=14.;
        const double yaw=FMath::RadiansToDegrees(atan2(rightDir.Y,rightDir.X));
        const FRotator rot(0,yaw,0);
        auto stroke=[&](V origin,double ox,double oy,double sx,double sy){
            paint.Box(origin+rightDir*ox+upDir*oy,V(sx,sy,1.2),col,rot);
        };
        const double startOffset=-0.5*(word.Len()-1)*step;
        for(int i=0;i<word.Len();i++){
            const TCHAR c=FChar::ToUpper(word[i]);
            if(c==' ') continue;
            V o=center+rightDir*(startOffset+i*step);
            const double hx=cw*.5-t*.5, hy=ch*.5-t*.5;
            switch(c){
            case 'L':
                stroke(o,-hx,0,t,ch); stroke(o,0,-hy,cw,t); break;
            case 'O':
                stroke(o,-hx,0,t,ch); stroke(o,hx,0,t,ch); stroke(o,0,hy,cw,t); stroke(o,0,-hy,cw,t); break;
            case 'A':
                stroke(o,-hx,0,t,ch); stroke(o,hx,0,t,ch); stroke(o,0,hy,cw,t); stroke(o,0,0,cw,t); break;
            case 'D':
                stroke(o,-hx,0,t,ch); stroke(o,hx,0,t,ch-t); stroke(o,-t*.2,hy,cw-t*.4,t); stroke(o,-t*.2,-hy,cw-t*.4,t); break;
            case 'B':
                stroke(o,-hx,0,t,ch); stroke(o,hx,0,t,ch-t); stroke(o,0,hy,cw,t); stroke(o,0,0,cw,t); stroke(o,0,-hy,cw,t); break;
            case 'Y':
                stroke(o,-hx,hy*.5,t,ch*.5); stroke(o,hx,hy*.5,t,ch*.5); stroke(o,0,0,cw,t); stroke(o,0,-hy*.5,t,ch*.5); break;
            default: break;
            }
        }
    };

    // Helper for parked New England utility pickups / cargo vans (placed strictly at yard edges).
    auto parkedVehicle=[&](V pos,double yawDeg,uint32 bodyCol,uint32 trimCol,bool isVan){
        const FRotator rot(0,yawDeg,0);
        const FQuat q=rot.Quaternion();
        auto boxL=[&](V lp,V sz,uint32 col){ props.Box(pos+q.RotateVector(lp),sz,col,rot); };
        auto lampL=[&](V lp,V sz,uint32 col){ lamps.Box(pos+q.RotateVector(lp),sz,col,rot); };
        // Chassis & chrome bumpers.
        boxL({0,0,46},{485,176,22},0x232729);
        boxL({252,0,50},{16,184,22},0x9ca4a5);
        boxL({-250,0,50},{16,184,22},0x9ca4a5);
        if(isVan){
            // Utility cargo van body.
            boxL({-20,0,126},{475,186,144},bodyCol);
            boxL({-20,0,108},{479,190,18},trimCol);
            boxL({224,0,104},{32,178,78},bodyCol);
            boxL({234,0,106},{8,128,44},0x252a2c);
            boxL({194,0,164},{30,170,56},0x2d3c42);
            // Roof utility rack rails.
            for(double sy:{-72.,72.}) boxL({-45,sy,208},{330,8,8},0x4b5152);
            for(double rx:{-185.,-45.,95.}) boxL({rx,0,206},{10,152,6},0x4b5152);
        }else{
            // Classic square-body utility pickup (cab + hood + cargo bed + aluminum toolbox).
            boxL({162,0,98},{155,184,68},bodyCol);
            boxL({242,0,96},{6,134,42},0x262b2d);
            boxL({42,0,132},{132,184,128},bodyCol);
            boxL({52,0,162},{104,174,50},0x2d3c42);
            boxL({-134,0,98},{220,184,68},bodyCol);
            boxL({-134,0,126},{206,162,14},0x2b2f30);
            boxL({-58,0,142},{56,168,38},0xaab2b3);
            boxL({16,0,92},{468,188,10},trimCol);
        }
        // Headlights and taillights.
        for(double sy:{-68.,68.}){
            lampL({245,sy,96},{5,24,18},0xffe8b5);
            lampL({-246,sy,96},{5,18,24},0xc92a1e);
        }
        // Four tires with steel rims.
        for(double wx:{152.,-146.}) for(int side:{-1,1}){
            V a=pos+q.RotateVector({wx,side*82.,38}), b=pos+q.RotateVector({wx,side*104.,38});
            props.Round(a,b,38,0x191c1e,14);
            V ra=pos+q.RotateVector({wx,side*103.,38}), rb=pos+q.RotateVector({wx,side*106.,38});
            props.Round(ra,rb,21,0x8f9798,12);
        }
    };
    for(double x=9800;x<78700;x+=1600)for(int side:{-1,1}){
        if(side>0 && x<10600)continue;
        if(side<0 && ((x>55600 && x<67400) || (x>67900 && x<73500)))continue;
        V p=ground(x,side>0?527:-14527,-4);
        props.Box(p+V(0,0,49),{12,12,98},0xd3ccb9);
        props.Box(p+V(0,0,88),{14,14,11},0xf6a339);
    }

    // Millhaven town exit right-turn curb guide for judging trailer off-tracking.
    // Kept outside Y=440 so the main lane (Y=204) remains completely clear.
    {
        const TArray<FVector2D> curbArc={{8700,960},{8750,720},{8855,555},{9020,470}};
        for(int i=0;i+1<curbArc.Num();i++){
            V a(curbArc[i].X,curbArc[i].Y,7), b(curbArc[i+1].X,curbArc[i+1].Y,7);
            props.Beam(a,b,44,18,0xa6a399);
            paint.Beam(a+V(0,0,9.5),b+V(0,0,9.5),38,2,i%2?0xf2ead6:0xf4b731);
        }
        for(int i=0;i<7;i++){
            const double cx=9020.+i*197.+98.5;
            props.Box({cx,470,7},{197,44,18},0xa6a399);
            paint.Box({cx,470,16.5},{195,38,2},i%2?0xf2ead6:0xf4b731);
        }
        for(double bx:{9100.,9420.,9740.,10060.,10380.}){
            props.Round({bx,515,0},{bx,515,102},9,0xf4b731,10);
            props.Round({bx,515,74},{bx,515,92},9.5,0xf7f2e4,10);
            props.Round({bx,515,0},{bx,515,8},14,0x464846,10);
        }
        const TArray<FVector2D> exitCones={{8700,1040},{8745,800},{8850,610},{9000,505}};
        for(const FVector2D& c : exitCones) cone(c.X,c.Y);
    }

    // Shallow blue-grey river channel and Patched River Bridge (X=68200..73200, Y=-14000).
    const TArray<FVector2D> riverPts={
        {73200,-27000},{72000,-22500},{71000,-18000},{70700,-14000},
        {70300,-10500},{68800,-7200},{65400,-4600},{60800,-3400}
    };
    const double riverHW[]={2050,1950,1850,1750,1800,1900,1700,1200};
    auto inRiver=[&](double x,double y,double margin)->bool{
        FVector2D q(x,y);
        for(int i=0;i+1<riverPts.Num();i++){
            FVector2D a=riverPts[i], b=riverPts[i+1], ab=b-a;
            double len2=FVector2D::DistSquared(a,b);
            double t=len2>1.?FMath::Clamp(FVector2D::DotProduct(q-a,ab)/len2,0.,1.):0.;
            FVector2D c=a+ab*t;
            double hw=FMath::Lerp(riverHW[i],riverHW[i+1],t);
            if(FVector2D::DistSquared(q,c)<FMath::Square(hw+margin)) return true;
        }
        return false;
    };
    {
        TArray<V> perp;
        perp.SetNum(riverPts.Num());
        for(int i=0;i<riverPts.Num();i++){
            FVector2D d=FVector2D::ZeroVector;
            if(i>0) d+=(riverPts[i]-riverPts[i-1]).GetSafeNormal();
            if(i+1<riverPts.Num()) d+=(riverPts[i+1]-riverPts[i]).GetSafeNormal();
            d=d.GetSafeNormal();
            perp[i]=V(-d.Y,d.X,0);
        }
        for(int i=0;i+1<riverPts.Num();i++){
            V a(riverPts[i].X,riverPts[i].Y,0), b(riverPts[i+1].X,riverPts[i+1].Y,0);
            auto ribbon=[&](FBatch& batch,double s0,double s1,double z,uint32 col){
                V dz(0,0,z);
                batch.Quad(a-perp[i]*s0+dz,b-perp[i+1]*s1+dz,b+perp[i+1]*s1+dz,a+perp[i]*s0+dz,col,420);
            };
            ribbon(land,riverHW[i]+360,riverHW[i+1]+360,-5.1,0x796f59);
            ribbon(water,riverHW[i],riverHW[i+1],-4.2,0x4c6b78);
            ribbon(water,riverHW[i]*.56,riverHW[i+1]*.56,-3.9,0x3a5664);
        }
        // Concrete bridge deck, asphalt patches, expansion seams, piers, and steel pony truss.
        road.Quad({68200,-14485,.75},{73200,-14485,.75},{73200,-13515,.75},{68200,-13515,.75},0x8c8d86,315);
        for(int k=0;k<5;k++){
            const double px=68850.+k*880., py=-14000.+(k%2?175.:-185.);
            road.Quad({px,py-95.,1.05},{px+440.,py-95.,1.05},{px+440.,py+95.,1.05},{px,py+95.,1.05},0x4c4e50,240);
        }
        for(double sx:{68200.,73200.}){
            props.Box({sx,-14000,1.0},{56,890,1.8},0x32373b);
            props.Box({sx-14,-14000,1.35},{10,890,1.7},0x6c7378);
            props.Box({sx+14,-14000,1.35},{10,890,1.7},0x6c7378);
            props.Box({sx,-14000,1.45},{8,890,1.7},0x191b1c);
            for(int side:{-1,1}){
                const double y=-14000.+side*485.;
                props.Box({sx,y,36},{95,70,96},0x9b998f);
                props.Box({sx+(sx<70000?-30:30),-14000.+side*458.,115},{8,26,72},0xf4b731);
                for(int b=0;b<3;b++)
                    props.Box({sx+(sx<70000?-34:34),-14000.+side*458.,91.+b*24.},{3,24,10},0x1f211f);
            }
        }
        for(double px:{68250.,69880.,71520.,73150.})for(int side:{-1,1})
            props.Box({px,-14000.+side*455.,-14},{75,90,32},0x87857c);
        for(int side:{-1,1}){
            const double yCurb=-14000.+side*462., yTruss=-14000.+side*485.;
            props.Box({70700,yCurb,10},{5000,36,24},0xa2a096);
            props.Box({70700,yTruss,10},{5000,28,28},0x596266);
            props.Box({70700,yTruss-side*14.,78},{5240,12,26},0xa8aea7);
            props.Beam({68200,yTruss,28},{68700,yTruss,285},22,22,0x4b585e);
            props.Beam({68700,yTruss,285},{72700,yTruss,285},22,22,0x4b585e);
            props.Beam({72700,yTruss,285},{73200,yTruss,28},22,22,0x4b585e);
            for(int p=0;p<8;p++){
                const double x0=68700.+p*500., x1=x0+500.;
                props.Box({x0,yTruss,156},{18,18,258},0x4b585e);
                if(p%2==0) props.Beam({x0,yTruss,28},{x1,yTruss,285},15,15,0x58666c);
                else props.Beam({x0,yTruss,285},{x1,yTruss,28},15,15,0x58666c);
            }
            props.Box({72700,yTruss,156},{18,18,258},0x4b585e);
            block(70700,-14000.+side*515.,5000,30);
        }
    }

    // Riverton Paper Mill yard: gravel apron (Y=-14435..-15550) and paved yard (Y=-15550..-19400).
    {
        for(int i=0;i<6;i++) paint.Box({56750.+i*1750.,-14390,2},{560,12,2},0xe8dfbf);
        land.Box({61500,-14992.5,-2.5},{11000,1115,4},0x8e806b);
        for(double tx:{57800.,60400.,63600.,65600.})
            land.Box({tx,-14992.5,-2.1},{920,1040,3.8},0x7c705d);
        road.Box({61500,-17475,-2.5},{11000,3850,4},0x626466);
        road.Box({61500,-15550,-1.8},{11000,34,4},0x9b998f);
        auto yardSign=[&](double x,double y,FString title,uint32 bg){
            const double w=FMath::Max(320.,title.Len()*22.+36.);
            V p=ground(x,y);
            props.Box(p+V(0,0,116),{11,11,238},0x736752);
            props.Box(p+V(0,0,244),{w,12,96},0xf1e7d5);
            props.Box(p+V(0,7,244),{w-9.,5,88},bg);
            label(p+V(0,11,244),90,38,title,FColor::White);
            block(x,y,15,15);
        };
        // Forgiving pull-through bay (east-south side, open on both ends: X=61600..65200, Y=-18950..-18250).
        road.Box({63400,-18600,-1.6},{3660,760,2.6},0x585a5c);
        for(double by:{-18250.,-18950.}){
            paint.Box({63400,by,1.2},{3640,22,1.2},0xf4b731);
            paint.Box({63400,by+(by>-18600?-32:32),1.2},{3580,8,1.2},0xf2ead6);
        }
        for(double ex:{61600.,65200.}){
            for(int s=-1;s<=1;s+=2){
                paint.Box({ex,-18600.+s*270.,1.2},{18,160,1.2},0xf4b731);
            }
            paint.Box({ex,-18600,1.2},{14,220,1.2},0xf2ead6);
        }
        for(int i=0;i<4;i++) paint.Box({62250.+i*760.,-18600,1.2},{340,12,1.2},0xe8dfbf);
        paint.Box({61900,-18600,1.2},{38,670,1.2},0xfbf3d4);
        for(double ax:{63100.,64500.}){
            paint.Box({ax,-18600,1.2},{260,26,1.2},0xfbf3d4);
            paint.Beam({ax-140,-18600,1.2},{ax-40,-18515,1.2},24,2,0xfbf3d4);
            paint.Beam({ax-140,-18600,1.2},{ax-40,-18685,1.2},24,2,0xfbf3d4);
        }
        // Low-profile amber guide beacons outside the pull-through perimeter (visual only, no block).
        for(double bx:{61500.,65300.}) for(double by:{-18120.,-19080.}){
            props.Round({bx,by,0},{bx,by,92},10,0x3c4142,10);
            props.Round({bx,by,62},{bx,by,80},10.5,0xf4b731,10);
            lamps.Round({bx,by,92},{bx,by,108},9.5,0xffaa28,10);
        }
        // Warm overhead yard light pole behind the pull-through bay (outside bay at Y=-19620).
        {
            V lp(63400,-19620,0);
            props.Round(lp,lp+V(0,0,590),14,0x494f4e,10);
            props.Beam(lp+V(0,0,575),lp+V(0,180,595),12,12,0x494f4e);
            props.Box(lp+V(0,190,592),{96,44,16},0x333839);
            lamps.Box(lp+V(0,190,582),{82,34,6},0xffe5ad);
        }
        yardSign(63400,-19560,TEXT("PULL-THROUGH BAY  (E)"),0x154f39);
        // Marked reverse bay (west-south side, framed with cones and dock door behind: X=58160..58860, Y=-19250..-17250).
        road.Box({58510,-18250,-1.6},{740,2040,2.6},0x585a5c);
        for(double bx:{58160.,58860.}){
            paint.Box({bx,-18250,1.2},{22,2020,1.2},0xf4b731);
            paint.Box({bx+(bx<58510?28:-28),-18250,1.2},{8,1960,1.2},0xf2ead6);
        }
        paint.Box({58510,-19230,1.2},{724,28,1.2},0xf4b731);
        for(int i=0;i<5;i++) paint.Box({58510,-17480.-i*360.,1.2},{14,180,1.2},0xf2ead6);
        paint.Beam({58160,-17250,1.2},{57960,-16980,1.2},18,2,0xf4b731);
        paint.Beam({58860,-17250,1.2},{59060,-16980,1.2},18,2,0xf4b731);
        for(int side:{-1,1})
            for(double cy:{-17250.,-17900.,-18550.,-19180.}) cone(58510.+side*375.,cy);
        // Amber guide beacons on the reverse bay dock bumpers (outside trigger zone at Y=-19630).
        for(int side:{-1,1}){
            lamps.Round({58510.+side*255.,-19630,108},{58510.+side*255.,-19630,124},11,0xffaa28,10);
        }
        yardSign(57560,-19580,TEXT("REVERSE BAY  +$150 BONUS"),0x854724);

        // Riverton Paper Mill main hall (south of yard, facing +Y).
        {
            V p(60600,-20650,0);
            const double w=6200, d=1900, h=780;
            block(p.X,p.Y,w,d);
            props.Box(p+V(0,0,h*.5-6),{w,d,h},0x767c78);
            props.Box(p+V(0,0,105),{w+12,d+12,210},0x444b4c);
            for(int i=0;i<2;i++){
                double s=i==0?-1:1;
                props.Box(p+V(0,d*s*.25,h+62),{w+110,d*.54,24},0x3e4544,FRotator(0,0,s*11));
            }
            // Raised mill clerestory monitor along the roof ridge.
            props.Box(p+V(0,0,h+195),{w*.76,420,165},0x57605f);
            props.Box(p+V(0,213,h+195),{w*.72,6,85},0x2e3e44);
            props.Box(p+V(0,0,h+285),{w*.78,480,22},0x3a403f);
            // Loading dock roller doors along the north (+Y) wall.
            for(double dx:{-2090.,-1240.,-390.,460.,1310.,2160.}){
                V o=p+V(dx,d*.5,0);
                props.Box(o+V(0,9,215),{470,30,430},0x403e38);
                props.Box(o+V(0,28,202),{423,8,404},0xb0ab9c);
                for(int k=0;k<9;k++) props.Box(o+V(0,34,27.+k*43),{422,4,5},0x615d52);
                for(int j:{-1,1}) props.Round(o+V(j*248.,64,0),o+V(j*248.,64,108),12,0xf6ac22);
                // Warm dock floodlamp above each roller door.
                props.Box(o+V(0,46,464),{86,34,16},0x333839);
                lamps.Box(o+V(0,46,454),{74,26,6},0xffe3a6);
            }
            // Overhead dock plaque directly above the Reverse Bay door (clear of floodlamp & mill title).
            props.Box({58510,-19684,524},{780,16,74},0xf1e7d5);
            props.Box({58510,-19675,524},{764,6,62},0x854724);
            label({58510,-19668,524},90,34,TEXT("REVERSE BAY  +$150 BONUS"),FColor(250,242,220));
            props.Box(p+V(0,d*.5+34,h-26),{w+20,68,26},0xe3dac6);
            label({60600,-19685,650},90,118,TEXT("RIVERTON   PAPER   MILL"),FColor(245,228,185));
        }
        // Parked mill utility cargo van on the far west yard edge (well clear of all lanes & bays).
        parkedVehicle({56450,-19050,0},75,0xd9d2be,0x1e523d,true);
        block(56450,-19050,240,540);
        // Boiler house & tall brick smokestack (west of mill hall).
        {
            V st(56700,-20700,0);
            block(st.X,st.Y,920,920);
            props.Box(st+V(0,0,240),{920,920,480},0x6b5647);
            props.Tube(st,st+V(0,0,2850),175,105,0x8c5642,16);
            for(double z:{750.,1350.,1950.})
                props.Tube(st+V(0,0,z),st+V(0,0,z+28),175-z*.0245+6,175-z*.0245+6,0x2f3332,16,false);
            props.Tube(st+V(0,0,2350),st+V(0,0,2550),118,113,0xd63e28,16,false);
            props.Tube(st+V(0,0,2550),st+V(0,0,2750),113,108,0xf2ead6,16,false);
        }
        // Mill water / pulp storage tank (east of mill hall).
        {
            V tk(65100,-20650,0);
            block(tk.X,tk.Y,960,960);
            for(int j=0;j<4;j++){
                V off(j&1?280:-280,j&2?280:-280,0);
                props.Round(tk+off,tk+off+V(0,0,860),24,0x5f6461);
                props.Beam(tk+off,tk+V(off.X,-off.Y,820),16,16,0x4c504d);
            }
            props.Round(tk+V(0,0,820),tk+V(0,0,1680),450,0x939e9c,24);
            props.Round(tk+V(0,0,1260),tk+V(0,0,1380),454,0x1e523d,24);
            props.Tube(tk+V(0,0,1680),tk+V(0,0,1920),472,22,0x4d5452,24);
        }
        // Pulpwood stacks outside the west edge of the yard.
        for(double py:{-16200.,-17350.,-18500.}){
            V p(55100,py,0);
            block(p.X,p.Y,760,420);
            for(int k=0;k<8;k++) props.Box(p+V(0,0,18.+k*34),{756,416,30},k%2?0xd1b382:0xb29162);
            for(double dx:{-240.,240.}) props.Box(p+V(dx,0,145),{14,420,295},0x383229);
        }
        // Kraft paper reels outside the east edge of the yard (well west of the river).
        for(double py:{-16800.,-17900.,-19000.}){
            V p(67480,py,0);
            block(p.X,p.Y,560,560);
            for(int row=0;row<2;row++){
                double rx=p.X+(row==0?-125.:125.);
                props.Round({rx,py-230,96},{rx,py+230,96},96,0xd8c8a8,18);
                props.Round({rx,py-232,96},{rx,py+232,96},28,0x524234,12);
            }
            props.Round({p.X,py-230,262},{p.X,py+230,262},96,0xe2d4b7,18);
            props.Round({p.X,py-232,262},{p.X,py+232,262},28,0x524234,12);
        }
    }

    // Mill, siding, roller doors, timber stacks and the town water tower.
    auto shed=[&](V p,double width,double depth,double height,uint32 color){
        block(p.X,p.Y,width,depth);
        props.Box(p+V(0,0,height*.5-6),{width,depth,height},color);
        for(int i=0;i<2;i++){
            double s=i==0?-1:1;
            props.Box(p+V(0,depth*s*.25,height+59),{width+90,depth*.53,22},0x434a47,FRotator(0,0,s*12));
        }
        for(double dx=-width*.5+330;dx<width*.5;dx+=650){
            V o=p+V(dx,-depth*.5,0);
            props.Box(o+V(0,-9,215),{470,30,430},0x433f36);
            props.Box(o+V(0,-28,202),{423,8,404},0xb4ad99);
            for(int k=0;k<9;k++)props.Box(o+V(0,-34,27.+k*43),{422,4,5},0x645d50);
            props.Box(o+V(0,-35,303),{363,5,61},0x35444a);
            for(int j=-2;j<=2;j++)props.Box(o+V(j*70.,-41,303),{6,4,61},0xaaa899);
            for(int j:{-1,1})props.Round(o+V(j*245.,-75,0),o+V(j*245.,-75,108),12,0xf6ac22);
        }
        props.Box(p+V(0,-depth*.5-27,height-20),{width+12,55,23},0xe7ddc8);
    };
    shed({3850,6000,0},4650,1620,661,0x913d32);
    label({3850,5181,538},-90,111,TEXT("MILLHAVEN   /   FREIGHT   CO-OP"),FColor(245,224,175));

    // Millhaven Loading Dock Bay (X=2450..5250, Y=3650..4650) directly in front of Freight Co-op.
    {
        // Darker paved loading lane pad + yellow/cream perimeter stripes.
        road.Box({3850,4150,-1.6},{2840,1040,2.6},0x585a5c);
        for(double by:{3650.,4650.}){
            paint.Box({3850,by,1.2},{2820,20,1.2},0xf4b731);
            paint.Box({3850,by+(by<4150?30:-30),1.2},{2760,8,1.2},0xf2ead6);
        }
        for(double ex:{2450.,5250.}){
            for(int s=-1;s<=1;s+=2) paint.Box({ex,4150.+s*385.,1.2},{18,220,1.2},0xf4b731);
            paint.Box({ex,4150,1.2},{14,280,1.2},0xf2ead6);
        }
        // Dock apron warning hash strip north of the loading lane (Y=4730..4860).
        for(double hx=2550.;hx<=5150.;hx+=200.){
            paint.Beam({hx-45,4740,1.2},{hx+45,4850,1.2},22,1.6,0xf4b731);
        }
        // Pull-through centerline, stop bar, arrows (+X toward highway exit), and LOAD BAY stencil.
        paint.Box({4980,4150,1.2},{36,880,1.2},0xfbf3d4);
        for(double ax:{2860.,4760.}){
            paint.Box({ax,4150,1.2},{240,26,1.2},0xfbf3d4);
            paint.Beam({ax+135,4150,1.2},{ax+40,4235,1.2},24,2,0xfbf3d4);
            paint.Beam({ax+135,4150,1.2},{ax+40,4065,1.2},24,2,0xfbf3d4);
        }
        paintWord(TEXT("LOAD BAY"),{3850,4150,1.3},V(-1,0,0),V(0,1,0),112,180,148,0xf2ead6);

        // Glowing amber bay corner guide beacons (outside bay perimeter, visual only so turns never snag).
        for(double bx:{2360.,5340.}) for(double by:{3570.,4730.}){
            props.Round({bx,by,0},{bx,by,94},10,0x3c4142,10);
            props.Round({bx,by,64},{bx,by,82},10.5,0xf4b731,10);
            lamps.Round({bx,by,94},{bx,by,110},10,0xffaa28,10);
        }

        // Overhead Loading Bay fascia board + warm dock floodlamps on the warehouse front wall.
        props.Box({3850,5152,446},{1180,18,76},0xf1e7d5);
        props.Box({3850,5142,446},{1160,6,64},0x154f39);
        label({3850,5134,446},-90,38,TEXT("LOADING BAY   /   PRESS E"),FColor(250,242,220));
        for(double lx:{2230.,2880.,3210.,4490.,4830.,5480.}){
            props.Box({lx,5152,456},{82,34,15},0x333839);
            lamps.Box({lx,5152,446},{70,24,6},0xffe3a6);
        }

        // Staged wooden pallets & crated replacement parts along dock apron (Y=4970..5130, block strictly Y>=5000).
        auto cratePallet=[&](double x,double y,bool tarped){
            // Slatted pine pallet base.
            props.Box({x,y,7},{144,124,14},0x9b7544);
            for(double sx:{-52.,0.,52.}) props.Box({x+sx,y,15},{26,124,4},0xc49c64);
            if(tarped){
                props.Box({x,y,72},{134,114,108},0x4f5f56);
                for(double bx:{-38.,38.}) props.Box({x+bx,y,72},{7,118,112},0x282d2b);
            }else{
                // Framed timber shipping crate with cross-bracing and iron corner straps.
                props.Box({x,y,70},{134,112,104},0xb8905c);
                for(double sx:{-62.,62.}) props.Box({x+sx,y,70},{12,116,108},0x8f6b3e);
                for(double sz:{24.,116.}) props.Box({x,y,sz},{138,116,12},0x8f6b3e);
                props.Beam({x-54,y-58,28},{x+54,y-58,112},8,8,0x8f6b3e);
                for(double sx:{-64.,64.}) for(double sz:{22.,118.})
                    props.Box({x+sx,y-57,sz},{16,5,14},0x323739);
            }
        };
        for(int i=0;i<5;i++){
            const double px=2160.+i*845.;
            cratePallet(px-78.,5055.,i%2==0);
            cratePallet(px+78.,5055.,i%2!=0);
            // Second-tier smaller crate on alternating stacks.
            if(i%2==0) props.Box({px-72.,5055.,156},{108,96,68},0xc7a06a);
            block(px,5055.,310,110);
        }
        // Pair of 55-gallon shop oil drums near the east dock corner.
        for(int d=0;d<2;d++){
            V dp(5920.+d*74.,5060.,0);
            props.Round(dp,dp+V(0,0,88),29,d==0?0xd49624:0x2b5670,14);
            for(double rz:{28.,60.}) props.Round(dp+V(0,0,rz),dp+V(0,0,rz+4),30.5,0x252a2c,14);
        }
        // Parked Millhaven Freight Co-op utility pickup at east warehouse edge (outside driving lanes & bay).
        parkedVehicle({6380,4920,0},-105,0x2d543f,0xe5dcc3,false);
        block(6380,4920,220,520);
    }

    // Millhaven Diesel & Service Station (bay X=-2400..0, Y=3750..4950; block() strictly Y>=5000!).
    {
        // Concrete lane pad + apron under fuel island & service shed.
        road.Box({-1200,4350,-1.6},{2440,1240,2.6},0x6e6d68);
        road.Box({-1200,5820,-2.2},{2560,1280,4.0},0x686764);

        // Bright gold/white service bay floor stripes inside X=-2400..0, Y=3750..4950.
        for(double by:{3750.,4950.}){
            paint.Box({-1200,by,1.2},{2420,20,1.2},0xf4b731);
            paint.Box({-1200,by+(by<4350?32:-32),1.2},{2360,9,1.2},0xf2ead6);
        }
        for(double ex:{-2400.,0.}){
            for(int s=-1;s<=1;s+=2) paint.Box({ex,4350.+s*465.,1.2},{18,240,1.2},0xf4b731);
            paint.Box({ex,4350,1.2},{14,320,1.2},0xf2ead6);
        }
        for(int i=0;i<3;i++) paint.Box({-2050.+i*700.,4350,1.2},{280,12,1.2},0xf2ead6);
        paint.Box({-340,4350,1.2},{36,1020,1.2},0xfbf3d4);
        for(double ax:{-1750.,-850.}){
            paint.Box({ax,4350,1.2},{230,24,1.2},0xf4b731);
            paint.Beam({ax+130,4350,1.2},{ax+35,4430,1.2},22,2,0xf4b731);
            paint.Beam({ax+130,4350,1.2},{ax+35,4270,1.2},22,2,0xf4b731);
        }

        // Overhead steel diesel canopy (underside Z=560 -> 152 cm clearance above 408 cm trailer!).
        // Four steel columns stand OUTSIDE the Y=3750..4950 drive-through lane (at Y=3580 and Y=5050).
        for(double cx:{-2100.,-300.}) for(double cy:{3580.,5050.}){
            props.Box({cx,cy,26},{64,64,52},0x9b978d);
            props.Box({cx,cy,66},{52,52,28},0xf4b731);
            props.Box({cx,cy,308},{36,36,512},0x3e4648);
            props.Box({cx,cy,550},{68,68,20},0x2e3436);
        }
        // Canopy steel deck, soffit, fascia trim, and 6 bright overhead under-canopy lights (M_Lamp).
        props.Box({-1200,4315,595},{2300,1660,70},0x1b4d38);
        props.Box({-1200,4315,561},{2260,1620,6},0xc9c6bb);
        props.Box({-1200,4315,632},{2320,1680,10},0x3a403e);
        for(double fz:{568.,622.}) props.Box({-1200,4315,fz},{2308,1668,8},0xefe5ce);
        props.Box({-1200,4315,595},{2312,1672,14},0x9c3528);
        label({-1200,3474,598},-90,52,TEXT("DIESEL   /   SERVICE   /   PRESS E"),FColor(250,244,224));
        for(double lx:{-1900.,-1200.,-500.}) for(double ly:{4000.,4650.}){
            props.Box({lx,ly,556},{190,56,8},0x363b3c);
            lamps.Box({lx,ly,551},{174,44,4},0xfff2cf);
        }

        // Raised concrete diesel fuel island curb along north edge (Y=5020..5200; block strictly Y>=5080).
        props.Box({-1200,5110,11},{1520,180,22},0xa39f95);
        props.Box({-1200,5022,12},{1524,10,20},0xf4b731);
        block(-1200,5150,1520,140);
        for(double bx:{-1970.,-430.}){
            props.Round({bx,5095,0},{bx,5095,104},12,0xf4b731,12);
            props.Round({bx,5095,78},{bx,5095,94},12.5,0xf7f2e4,12);
            lamps.Round({bx,5095,104},{bx,5095,118},11,0xffaa28,10);
        }
        // Two vintage red/cream diesel dispensers with backlit dials, hoses, and green DIESEL headers.
        for(double px:{-1580.,-820.}){
            const double py=5095.;
            props.Box({px,py,58},{92,66,74},0x9e2d24);
            props.Box({px,py,126},{88,62,64},0xf0e6d0);
            props.Box({px,py,164},{96,68,14},0xaab2b3);
            props.Box({px,py,186},{84,48,30},0x1b633c);
            // Backlit price/gallon meter face facing the drive-through lane (-Y).
            props.Box({px,py-32,128},{68,5,40},0x24292b);
            lamps.Box({px,py-34,128},{58,3,30},0xffe49c);
            // Chrome side trim & hanging black fuel hose + steel nozzle.
            for(double sx:{-46.,46.}) props.Box({px+sx,py,92},{4,66,136},0xaeb5b6);
            props.Round({px+52,py,134},{px+60,py,96},3.6,0x191c1e,8);
            props.Round({px+60,py,96},{px+52,py,56},3.6,0x191c1e,8);
            props.Round({px+52,py,56},{px+48,py,116},3.6,0x191c1e,8);
            props.Box({px+50,py-6,120},{10,16,22},0x9aa2a3);
        }
        // Windshield squeegee bucket & waste bin between the pumps.
        props.Box({-1200,5105,52},{54,54,64},0x2f3b38);
        props.Box({-1200,5105,88},{58,58,10},0x46524f);
        props.Round({-1160,5095,22},{-1160,5095,84},2.4,0xb89660,8);

        // Weathered wood/brick repair shed behind fuel island (X=-1200, Y=5850, W=2200, D=1000, H=540).
        {
            V p(-1200,5850,0);
            const double w=2200, d=1000, h=540;
            block(p.X,p.Y,w,d);
            // Lower brick wainscoting + upper weathered timber siding + corner trim.
            props.Box(p+V(0,0,96),{w,d,198},0x7d4234);
            props.Box(p+V(0,0,368),{w-6,d-6,348},0x877b6a);
            props.Box(p+V(0,0,198),{w+12,d+12,14},0x47413a);
            for(double sx:{-w*.5,w*.5}) for(double sy:{-d*.5,d*.5})
                props.Box(p+V(sx,sy,h*.5),{24,24,h},0x3e3933);
            // Standing-seam gabled roof + eaves + stove flue pipe.
            for(int i=0;i<2;i++){
                double s=i==0?-1:1;
                props.Box(p+V(0,d*s*.25,h+46),{w+110,d*.56,22},0x3f4745,FRotator(0,0,s*12));
            }
            props.Round(p+V(680,180,h+30),p+V(680,180,h+195),22,0x494e4f,12);
            props.Tube(p+V(680,180,h+195),p+V(680,180,h+215),34,6,0x343839,12);

            // Open service bay silhouette on west-center front face (X=-1620, Y=5350).
            V bay(-1620,5350,0);
            props.Box(bay+V(0,-6,172),{520,26,344},0x3a3731);
            props.Box(bay+V(0,-14,165),{470,12,330},0x1b1e20);
            // Partially rolled-up slatted bay door at the top + warm glowing shop light inside.
            props.Box(bay+V(0,-18,286),{466,10,82},0xb0a998);
            for(int k=0;k<3;k++) props.Box(bay+V(0,-24,256.+k*24.),{464,4,4},0x615d52);
            lamps.Box(bay+V(0,-20,234),{240,6,14},0xffe9b5);
            for(int j:{-1,1}) props.Round(bay+V(j*262.,-36,0),bay+V(j*262.,-36,102),11,0xf4b731,10);
            // Red mechanic tool chest & stacked spare semi tires flanking the open service bay.
            props.Box({-1250,5312,62},{118,58,124},0x9e2a22);
            for(int dr=0;dr<4;dr++) props.Box({-1250,5282,24.+dr*24.},{102,4,16},0x7a1f19);
            for(int t=0;t<3;t++) props.Round({-1980,5308,16.+t*30.},{-1980,5308,42.+t*30.},46,0x1d2022,14);

            // Shop office door + multi-pane glowing office window on east-center front face.
            props.Box({-920,5344,112},{116,16,224},0x403b34);
            props.Box({-920,5336,112},{98,10,208},0x284e3d);
            props.Box({-520,5342,168},{340,16,136},0x403b34);
            lamps.Box({-520,5334,168},{316,6,112},0xffe5ad);
            for(double mx:{-600.,-520.,-440.}) props.Box({mx,5330,168},{8,6,118},0xe8dfc8);
            props.Box({-520,5330,168},{324,6,8},0xe8dfc8);

            // Bold facility fascia signage: MILLHAVEN DIESEL & SERVICE + FUEL / REPAIR / UPGRADES.
            props.Box({-1200,5340,474},{1620,18,86},0xf1e7d5);
            props.Box({-1200,5330,474},{1600,6,72},0x164a35);
            label({-1200,5322,474},-90,50,TEXT("MILLHAVEN DIESEL & SERVICE"),FColor(250,242,218));
            props.Box({-1200,5338,396},{1120,14,54},0x222628);
            label({-1200,5328,396},-90,30,TEXT("FUEL / REPAIR / UPGRADES"),FColor(246,194,68));
        }
    }
    shed({-3990,7540,0},3270,1620,710,0x675c4e);
    shed({11150,3040,0},2650,1610,720,0x8c4437);
    for(int j=0;j<3;j++){
        V p(7600,1530.+j*1230,0);
        block(p.X,p.Y,880,421);
        for(int k=0;k<10;k++)props.Box(p+V(0,0,17.+k*31),{876,417,28},k%2?0xc79255:0xa16637);
        for(double dx:{-300.,245.})props.Box(p+V(dx,0,155),{13,420,314},0x342f27);
    }
    V tower(17040,3170,Elevation(17040));
    for(int j=0;j<4;j++){
        V offset(j&1?280:-280,j&2?280:-280,0);
        props.Round(tower+offset,tower+offset+V(0,0,1790),25,0x696960);
        props.Beam(tower+offset,tower+V(offset.X,-offset.Y,1470),16,16,0x544a3f);
    }
    props.Round(tower+V(0,0,1480),tower+V(0,0,2230),472,0xc5baa3,24);
    props.Round(tower+V(0,0,1970),tower+V(0,0,2060),475,0x943727,24);
    props.Tube(tower+V(0,0,2220),tower+V(0,0,2420),495,20,0x575148,24);
    for(double x=-9800;x<78500;x+=4100){
        V p=ground(x,-915);
        props.Round(p,p+V(0,0,1130),17,0x573f2a,8);
        props.Box(p+V(0,0,1030),{17,270,17},0x57442c);
        block(x,-915,30,30);
        for(double y:{-112.,112.}){
            V q=ground(x+4100,-915);
            V top(0,y,1055);
            V mid=(p+q)*.5+top-V(0,0,124);
            props.Beam(p+top,mid,3.8,3.8,0x292c27);props.Beam(mid,q+top,3.8,3.8,0x292c27);
        }
    }

    // Distant New England red barns + silo and shuttered roadside rest area (RoadDistance >= 2200).
    auto redBarn=[&](double x,double y,double yawDeg,bool withSilo){
        const V p=ground(x,y);
        const FRotator rot(0,yawDeg,0);
        const FQuat q=rot.Quaternion();
        auto boxL=[&](V lp,V sz,uint32 col,FRotator extra=FRotator::ZeroRotator){
            props.Box(p+q.RotateVector(lp),sz,col,(q*extra.Quaternion()).Rotator());
        };
        // Stone foundation (extended into hillside) + weathered red timber walls + white trim & loft doors.
        boxL({0,0,22},{1420,960,160},0x73716b);
        boxL({0,0,285},{1390,930,380},0x873228);
        // Gable end-wall infill under the gambrel roof.
        boxL({0,0,558},{1386,740,176},0x873228);
        boxL({0,0,695},{1386,430,115},0x873228);
        for(double sx:{-695.,695.}) for(double sy:{-465.,465.}) boxL({sx,sy,285},{26,26,385},0xe6dec9);
        // Gambrel roof slopes.
        for(int s:{-1,1}){
            boxL({0,s*360.,575},{1460,340,22},0x434846,FRotator(0,0,s*52));
            boxL({0,s*130.,748},{1460,295,22},0x434846,FRotator(0,0,s*18));
        }
        // White-trimmed barn double doors & hayloft hatch facing road.
        boxL({0,-470,210},{260,16,250},0xe6dec9);
        boxL({0,-476,210},{232,10,224},0x6d261e);
        boxL({0,-470,485},{145,16,155},0xe6dec9);
        boxL({0,-476,485},{118,10,128},0x3a322d);
        if(withSilo){
            V sp=p+q.RotateVector({860,140,0});
            props.Round(sp,sp+V(0,0,1080),195,0x9f998e,18);
            for(double sz:{220.,460.,700.,940.}) props.Round(sp+V(0,0,sz),sp+V(0,0,sz+12),199,0x494d4d,18);
            props.Tube(sp+V(0,0,1080),sp+V(0,0,1240),200,18,0x8d9596,18);
        }
        // Split-rail pasture fence along barn front.
        for(double fx=-1100.;fx<=1100.;fx+=275.){
            V fp=p+q.RotateVector({fx,-820,0});
            props.Box(fp+V(0,0,58),{16,16,118},0x6d5d4a,rot);
            if(fx<1100.){
                V fq=p+q.RotateVector({fx+275.,-820,0});
                props.Beam(fp+V(0,0,88),fq+V(0,0,88),10,12,0x88755e);
                props.Beam(fp+V(0,0,46),fq+V(0,0,46),10,12,0x88755e);
            }
        }
    };
    redBarn(31500,3200,8,true);
    redBarn(44500,-17200,174,false);

    // Shuttered roadside rest area & timber picnic pavilion (south overlook, RoadDistance = 2200).
    {
        V rp=ground(23500,-16200);
        land.Box(rp+V(0,180,-30),{1750,860,64},0x8f826c);
        // Shuttered timber restroom/kiosk cabin (plinth seated into hillside grade).
        props.Box(rp+V(-320,0,140),{640,420,380},0x6c5a47);
        for(int s:{-1,1}) props.Box(rp+V(-320,s*125.,356),{720,275,20},0x3d4340,FRotator(0,0,s*15));
        for(double wx:{-460.,-180.}) props.Box(rp+V(wx,214,185),{132,12,96},0x4a3d30);
        // Open timber picnic shelter + weathered benches.
        for(double px:{220.,680.}) for(double py:{-140.,140.})
            props.Box(rp+V(px,py,115),{20,20,330},0x5d4b39);
        for(int s:{-1,1}) props.Box(rp+V(450,s*95.,300),{560,220,18},0x3d4340,FRotator(0,0,s*14));
        props.Box(rp+V(450,0,76),{210,84,12},0x857159);
        for(double by:{-62.,62.}) props.Box(rp+V(450,by,46),{210,30,10},0x7a6650);
    }

    // Mixed autumn hardwoods and conifers. Split into groves for view culling.
    constexpr uint32 leaves[]={0xc16b2b,0x95412a,0xc89437,0x8b8733,0x947331,0xae4f20,0xe3a234};
    for(int band=-4;band<=11;band++){
        for(int n=0;n<252;n++){
            double x=band*8200+random(0,8200), y=random(-32500,17100);
            double dist=RoadDistance(x,y);
            if(dist<810 || (x>-10800 && x<14100 && y>-1210 && y<8270) ||
                (x>54300 && x<68300 && y<-13400 && y>-22600) ||
                hypot(x-31500,y-3200)<1550 || hypot(x-44500,y+17200)<1450 || hypot(x-23500,y+16200)<1250 ||
                inRiver(x,y,750) || fabs(y+915)<210)continue;
            if(dist<2020)block(x,y,47,47);
            V p=ground(x,y,-35);
            double h=random(820,2210);
            trees.Tube(p,p+V(0,0,h*.72),h*.021,9,0x4c3828,6,false);
            if(random(0,1)<.57){
                uint32 tint=n%3?0x244636:0x37523a;
                for(int tier=0;tier<4;tier++){
                    double z=h*(.19+.155*tier);
                    trees.Tube(p+V(0,0,z),p+V(0,0,z+h*.365),h*(.223-.033*tier),2,tint,8,false);
                }
            }else{
                uint32 tint=leaves[rand.RandRange(0,6)];
                for(int j=0;j<3;j++){
                    V o=p+V(random(-.14,.14),random(-.14,.14),random(.52,.88))*h;
                    double r=random(.152,.269)*h;
                    trees.Tube(o-V(0,0,r),o-V(0,0,r*.18),r*.22,r,tint,7,false);
                    trees.Tube(o-V(0,0,r*.18),o+V(0,0,r*.62),r,r*.84,tint,7,false);
                    trees.Tube(o+V(0,0,r*.62),o+V(0,0,r),r*.84,2,tint,7,false);
                }
            }
        }
        trees.Finish(Range,root);
    }
    for(int i=0;i<51;i++){
        double a=i*2*PI/51;
        V p(33000+cos(a)*random(102000,143000),-7000+sin(a)*random(62000,109000),-3400);
        land.Tube(p,p+V(0,0,random(11700,29400)),random(29800,48400),random(3100,10100),i%2?0x394d4b:0x3e524f,11);
    }
    // Roadside brush and gravel above the shoulder.
    for(int i=0;i<1900;i++){
        double x=random(First,Last);
        double y=random(608,2100)*(i%2?1:-1)+(i%4<2?0:-14000);
        if(y>0 && x<13500)continue;
        if(x>54400 && x<68200 && y<-14000)continue;
        if(inRiver(x,y,450) || (x>67800 && x<73600 && y<-13000))continue;
        V p=ground(x,y,-9);
        double size=random(18,68);
        auto color=i%5==0?0x937031:i%3?0x646330:0x6d7738;
        land.Tube(p,p+V(0,0,size*.9),size*1.2,size*.56,color,6);
        land.Tube(p+V(size*.7,0,0),p+V(size*.7,0,size*.6),size,size*.5,color,5);
    }
    for(int i=0;i<2500;i++){
        double x=random(First,Last);
        double y=random(467,585)*(i%2?1:-1)+(i%4<2?0:-14000);
        if(y>0 && x<10600)continue;
        if(x>55500 && x<67500 && y<-14000)continue;
        if(x>67900 && x<73500 && y<-13000)continue;
        double size=random(4,18);
        land.Box(ground(x,y,-4),{size*1.5,size,size*.82},i%2?0x81715a:0xb5a479,FRotator(5,x,9));
    }
    // A few pavement repairs, all flush with the driving surface.
    for(int i=0;i<35;i++){
        double x=First+250*rand.RandRange(0,366);
        double y=(i%2?0:-14000)+random(95,295);
        double r=random(44,79);
        if(i%2==0 && x>=68000 && x<73250)continue;
        road.Quad(ground(x,y-r,.68),ground(x+250,y-r,.68),ground(x+250,y+r,.68),ground(x,y+r,.68),0x424647);
    }
    land.Finish(Range,root,TEXT("/Game/Haul/M_Aggregate.M_Aggregate"),false);
    road.Finish(Range,root,TEXT("/Game/Haul/M_Aggregate.M_Aggregate"),false);
    water.Finish(Range,root,TEXT("/Game/Haul/M_Finish.M_Finish"),false);
    paint.Finish(Range,root,TEXT("/Game/Haul/M_Finish.M_Finish"),false);
    props.Finish(Range,root);
    lamps.Finish(Range,root,TEXT("/Game/Haul/M_Lamp.M_Lamp"),false);
}

