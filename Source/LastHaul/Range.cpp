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
    SunLight=sun;
    SkyLightComp=fill;
    HeightFogComp=fog;

    auto block=[&](double x,double y,double sx,double sy){
        Obstacles.Emplace(FVector2D(x-sx/2,y-sy/2),FVector2D(x+sx/2,y+sy/2));
    };
    FRandomStream rand(317);
    auto random=[&](double a,double b)->double{return rand.FRandRange(a,b);};
    FBatch land,road,paint,props,trees,water,lamps;
    auto ground=[](double x,double y,double h=0.){return V(x,y,Elevation(x)+h);};
    // Kettle Brook hollow: the ground north of the overlook (X=33000..39000, Y>=2000) falls away to the lowland.
    // It lies wholly beyond the driver's 18.5 m roadside limit, so no vehicle can ever stand on it.
    const double hollowX0=33000,hollowX1=39000,hollowY0=2000,hollowY1=10000;
    auto hollowZ=[&](double x,double y)->double{
        const double level=Elevation(x)-6.;
        if(x<=hollowX0 || x>=hollowX1 || y<=hollowY0) return level;
        auto ease=[](double t){t=FMath::Clamp(t,0.,1.);return t*t*(3.-2.*t);};
        const double across=ease((x-hollowX0)/1500.)*ease((hollowX1-x)/1500.);
        if(y>hollowY1) return FMath::Lerp(level,-19.,across);
        const double bed=FMath::Lerp(60.,-12.,FMath::Clamp((y-4600.)/5400.,0.,1.));
        return FMath::Lerp(level,bed,across*ease((y-hollowY0)/2600.));
    };
    // Ground kept free of the random trees, brush and pebbles: the overlook loop, its hollow and its highway signs.
    auto overlookClear=[&](double x,double y)->bool{
        return (x>28300 && x<40900 && y>300 && y<2400)
            || (x>hollowX0-150 && x<hollowX1+150 && y>=hollowY0 && y<17300)
            || (fabs(x-15000)<450 && y>300 && y<1500)
            || (y<-300 && y>-1500 && (fabs(x-52400)<450 || fabs(x-40750)<520));
    };
    FBatch scratch;
    // A 2.28 km stadium circuit. Both straights share exactly the same hill.
    for(double x=-22000;x<89500;x+=250){
        const bool atHollow=x>=hollowX0 && x<hollowX1;
        for(double y=-26500;y<10000;y+=3650){
            if(atHollow && y>0) continue;
            const double y1=(atHollow && y>-1000)?hollowY0:y+3650;
            land.Quad(ground(x,y,-6),ground(x+250,y,-6),ground(x+250,y1,-6),ground(x,y1,-6),0x898445,530);
        }
    }
    land.Box({33000,-7000,-69},{500000,500000,100},0x72763e);
    auto segment=[&](V start,V end,V right0,V right1,bool openRight,bool isBridge=false,bool openLeft=false,bool openCenter=false){
        auto strip=[&](FBatch& b,double y0,double y1,double h,uint32 color){
            V z(0,0,h);
            b.Quad(start+right0*y0+z,end+right1*y0+z,end+right1*y1+z,start+right0*y1+z,color,315);
        };
        if(!isBridge)strip(land,-530,530,-3,0xa89475);
        strip(road,-435,435,0,0x56585a);
        for(double offset:{-300.,-108.,108.,300.})
            strip(road,offset-26,offset+26,.29,0x505153);
        if(!openCenter)for(double offset:{-12.,12.})strip(paint,offset-6,offset+6,1.65,0xf4b731);
        if(!openLeft)strip(paint,-391,-380,1.65,0xe8dfbf);
        if(!openRight)strip(paint,380,391,1.65,0xe8dfbf);
    };
    for(double x=First;x<Last;x+=250){
        const bool atCutoff=x>=54000&&x<56500;
        const bool atCutoffCenter=x>=54750&&x<55750;
        const bool openWestSouth=(x>=56000&&x<67000)||(x>=-5250&&x<6250)||(x>=10250&&x<14750);
        const bool openNorth=(x>=-9500&&x<8750)||(x>=29000&&x<40500);
        segment(ground(x,0),ground(x+250,0),V::RightVector,V::RightVector,openNorth,false,atCutoff,atCutoffCenter);
        segment(ground(x+250,-2*Radius),ground(x,-2*Radius),-V::RightVector,-V::RightVector,openWestSouth,x>=68250&&x<73000,atCutoff,atCutoffCenter);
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
    // Advance highway signs for VT 14 Pine Ridge Cutoff, Pine Creek Sawmill, and Hank's US 2 Pull-Off (boards clear of +-435 road edges).
    sign(53200,780,TEXT("VT 14 CUTOFF  RIVERTON"),0x154f39,1);
    sign(53950,860,TEXT("BRIDGE LIMIT  36 TONS (72K LB)"),0x854724,1);
    sign(57100,-13100,TEXT("VT 14 CUTOFF  36T (72K LB) MAX"),0x854724,-1);
    sign(7600,-14720,TEXT("PINE CREEK TIMBER"),0x154f39,-1);
    sign(6950,-14860,TEXT("GRAVEL APRON"),0x854724,-1);
    sign(15250,-14720,TEXT("SCENIC PULL-OFF"),0x5c4632,-1);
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
    // Moved east from X=34500 to stand clear of the Kettle Brook Overlook pad.
    routeShield(42300,720,TEXT("VT 14"),TEXT("NORTH"),false,1);
    routeShield(53200,-14720,TEXT("US 2"),TEXT("WEST"),true,-1);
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
    // The crest rail is split around the Kettle Brook Overlook loop (X=28950..40550).
    timberGuardrail(28000,28800,690);
    timberGuardrail(40700,41980,690);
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
        if(side>0 && x>28900 && x<40600)continue;
        if(side<0 && ((x>55600 && x<67400) || (x>67900 && x<73500) || (x>=9800 && x<=15200) || (x>=-6400 && x<=7400) || fabs(x-55200)<1200))continue;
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
            // Warm amber dusk/night bridge lantern fixtures atop the pony-truss posts (zero extra footprint).
            for(double lx:{68700.,70700.,72700.}){
                props.Round({lx,yTruss,285},{lx,yTruss,372},7,0x353c3e,8);
                props.Beam({lx,yTruss,368},{lx,yTruss-side*48.,376},8,8,0x353c3e);
                props.Box({lx,yTruss-side*50.,376},{30,36,12},0x2c3234);
                lamps.Round({lx,yTruss-side*50.,350},{lx,yTruss-side*50.,370},12,0xffd782,10);
            }
            block(70700,-14000.+side*515.,5000,30);
        }
    }

    // Warm dusk/night yard lantern pole helper (strictly placed outside driving bays & highway lanes).
    auto yardLamp=[&](double x,double y,double armYawDeg){
        V lp=ground(x,y);
        const FRotator rot(0,armYawDeg,0);
        const V dir=rot.Vector();
        props.Round(lp,lp+V(0,0,590),13,0x494f4e,10);
        props.Beam(lp+V(0,0,572),lp+dir*165.+V(0,0,596),11,11,0x494f4e);
        props.Box(lp+dir*176.+V(0,0,594),{82,42,16},0x333839,rot);
        lamps.Box(lp+dir*176.+V(0,0,584),{70,32,7},0xffdf94,rot);
    };

    // VT 14 Pine Ridge Cutoff (X=55200, Y=0..-14000, flat Elevation(55200)==0):
    // Paved aprons + wide corner flares, gravel central span, 72,000 lb timber/steel bridge, and Pine Ridge Brook.
    const TArray<FVector2D> brookPts={
        {50800,-5400},{53100,-6250},{55200,-7000},{57300,-7700},{59800,-8650}
    };
    const double brookHW[]={680,760,820,760,640};
    auto inCutoffStream=[&](double x,double y,double margin)->bool{
        FVector2D q(x,y);
        for(int i=0;i+1<brookPts.Num();i++){
            FVector2D a=brookPts[i], b=brookPts[i+1], ab=b-a;
            double len2=FVector2D::DistSquared(a,b);
            double t=len2>1.?FMath::Clamp(FVector2D::DotProduct(q-a,ab)/len2,0.,1.):0.;
            FVector2D c=a+ab*t;
            double hw=FMath::Lerp(brookHW[i],brookHW[i+1],t);
            if(FVector2D::DistSquared(q,c)<FMath::Square(hw+margin)) return true;
        }
        return false;
    };
    {
        const double cx=55200.;
        // Shallow Pine Ridge Brook winding under the VT 14 bridge (Y=-5600..-8400).
        TArray<V> bPerp;
        bPerp.SetNum(brookPts.Num());
        for(int i=0;i<brookPts.Num();i++){
            FVector2D d=FVector2D::ZeroVector;
            if(i>0) d+=(brookPts[i]-brookPts[i-1]).GetSafeNormal();
            if(i+1<brookPts.Num()) d+=(brookPts[i+1]-brookPts[i]).GetSafeNormal();
            d=d.GetSafeNormal();
            bPerp[i]=V(-d.Y,d.X,0);
        }
        for(int i=0;i+1<brookPts.Num();i++){
            V a(brookPts[i].X,brookPts[i].Y,0), b(brookPts[i+1].X,brookPts[i+1].Y,0);
            auto bRibbon=[&](FBatch& batch,double s0,double s1,double z,uint32 col){
                V dz(0,0,z);
                batch.Quad(a-bPerp[i]*s0+dz,b-bPerp[i+1]*s1+dz,b+bPerp[i+1]*s1+dz,a+bPerp[i]*s0+dz,col,380);
            };
            bRibbon(land,brookHW[i]+240,brookHW[i+1]+240,-5.0,0x7a6f59);
            bRibbon(water,brookHW[i],brookHW[i+1],-4.0,0x466876);
            bRibbon(water,brookHW[i]*.52,brookHW[i+1]*.52,-3.7,0x365260);
        }
        // Creekside cobbles strictly clear of the VT 14 roadway.
        for(double bx:{52300.,53500.,54100.,56350.,57200.,58300.}){
            const double by=-7000.+(bx-55200.)*(-0.35)+((int(bx)%200==0)?780.:-780.);
            land.Box({bx,by,8},{95,72,34},0x747066,FRotator(6,bx*.1,4));
        }

        // North & South paved asphalt transition aprons (Y=-2000..-420 and Y=-13580..-12000).
        auto cutoffPaved=[&](double y0,double y1){
            land.Quad({cx-530,y0,-3},{cx+530,y0,-3},{cx+530,y1,-3},{cx-530,y1,-3},0xa89475,315);
            road.Quad({cx-435,y0,.05},{cx+435,y0,.05},{cx+435,y1,.05},{cx-435,y1,.05},0x56585a,315);
            for(double off:{-300.,-108.,108.,300.})
                road.Quad({cx+off-26,y0,.32},{cx+off+26,y0,.32},{cx+off+26,y1,.32},{cx+off-26,y1,.32},0x505153,315);
            for(double off:{-12.,12.})
                paint.Quad({cx+off-6,y0,1.65},{cx+off+6,y0,1.65},{cx+off+6,y1,1.65},{cx+off-6,y1,1.65},0xf4b731,315);
        };
        cutoffPaved(-2000.,-420.);
        cutoffPaved(-13580.,-12000.);
        // Straight white edge lines between flare ends and gravel transitions.
        for(int side:{-1,1}){
            paint.Box({cx+side*385.5,-1750,1.65},{11,500,1.2},0xe8dfbf);
            paint.Box({cx+side*385.5,-12250,1.65},{11,500,1.2},0xe8dfbf);
        }
        // Wide corner flares matching OnRidgeCutoff(p) at North (Y=0) and South (Y=-14000) junctions.
        auto cutoffFlare=[&](bool isNorth){
            const int steps=8;
            const double yOuter=isNorth?-420.:-13580.;
            const double yInner=isNorth?-1500.:-12500.;
            auto hwAt=[&](double y){
                const double d=isNorth?fabs(y):fabs(y+2.*Radius);
                return 435.+1150.*FMath::Clamp(1.-d/1500.,0.,1.);
            };
            for(int i=0;i<steps;i++){
                const double t0=double(i)/steps, t1=double(i+1)/steps;
                const double y0=FMath::Lerp(yInner,yOuter,t0), y1=FMath::Lerp(yInner,yOuter,t1);
                const double w0=hwAt(y0), w1=hwAt(y1);
                const double yl=FMath::Min(y0,y1), yh=FMath::Max(y0,y1);
                const double wl=(y0<y1)?w0:w1, wh=(y0<y1)?w1:w0;
                // Gravel shoulder flare outside asphalt flare.
                land.Quad(ground(cx-wl-110,yl,-3),ground(cx+wl+110,yl,-3),ground(cx+wh+110,yh,-3),ground(cx-wh-110,yh,-3),0xa89475,315);
                // Asphalt corner flare flush with US 2 grade.
                road.Quad(ground(cx-wl,yl,.06),ground(cx+wl,yl,.06),ground(cx+wh,yh,.06),ground(cx-wh,yh,.06),0x56585a,315);
                // Curved white edge stripes connecting US 2 edge line smoothly into VT 14.
                for(int side:{-1,1}){
                    const double ex0=cx+side*(w0-48.);
                    const double ex1=(i+1==steps)?(cx+side*1250.):(cx+side*(w1-48.));
                    const double ey1=(i+1==steps)?(isNorth?-385.5:-13614.5):y1;
                    paint.Beam(ground(ex0,y0,1.65),ground(ex1,ey1,1.65),11,1.2,0xe8dfbf);
                }
            }
            // Crisp white intersection stop bar at the VT 14 approach lane.
            const double yStop=isNorth?-540.:-13460.;
            paint.Box({cx+(isNorth?200.:-200.),yStop,1.65},{340,32,1.2},0xfbf3d4);
        };
        cutoffFlare(true);
        cutoffFlare(false);

        // Brownish-grey gravel central span (Y=-2000..-5600 and Y=-8400..-12000).
        auto cutoffGravel=[&](double y0,double y1){
            land.Quad({cx-545,y0,-2.8},{cx+545,y0,-2.8},{cx+545,y1,-2.8},{cx-545,y1,-2.8},0x9c8d74,340);
            land.Quad({cx-455,y0,-0.2},{cx+455,y0,-0.2},{cx+455,y1,-0.2},{cx-455,y1,-0.2},0x8c7f6a,300);
            for(double off:{-210.,210.})
                land.Quad({cx+off-85,y0,.15},{cx+off+85,y0,.15},{cx+off+85,y1,.15},{cx+off-85,y1,.15},0x7a6f5c,260);
            // Roadside timber reflector posts strictly outside the gravel roadway (visual only).
            for(double py=y0+350.;py<y1-200.;py+=900.) for(int side:{-1,1}){
                V p(cx+side*545.,py,-2);
                props.Box(p+V(0,0,46),{12,12,94},0x6d5c47);
                props.Box(p+V(0,0,82),{14,14,12},0xf4b731);
            }
        };
        cutoffGravel(-5600.,-2000.);
        cutoffGravel(-12000.,-8400.);
        // Asphalt-to-gravel transition thresholds at Y=-2000 and Y=-12000.
        for(double ty:{-2000.,-12000.})
            road.Box({cx,ty,0.15},{890,70,1.2},0x6c665d);

        // Regulatory 36-ton bridge limit signs inside both VT 14 approaches (strictly outside X=55200+-435, visual only).
        auto cutoffSign=[&](double sx,double sy,double yawDeg,FString title,uint32 bg){
            const double w=FMath::Max(310.,title.Len()*21.+32.);
            const FRotator rot(0,yawDeg,0);
            const FQuat q=rot.Quaternion();
            V p(sx,sy,0);
            props.Box(p+V(0,0,116),{11,11,238},0x736752);
            props.Box(p+V(0,0,244),{12,w,100},0xf1e7d5,rot);
            props.Box(p+q.RotateVector({7.,0,244}),{5,w-9.,92},bg,rot);
            label(p+q.RotateVector({11.,0,244}),yawDeg,36,title,FColor::White);
        };
        cutoffSign(cx-780.,-2050.,90.,TEXT("WEIGHT LIMIT  36T (72K LB)"),0x854724);
        cutoffSign(cx+780.,-11950.,-90.,TEXT("WEIGHT LIMIT  36T (72K LB)"),0x854724);

        // Timber & steel deck bridge (X=55200, Y=-5600..-8400, 72,000 lb limit).
        road.Quad({cx-475,-8400,.65},{cx+475,-8400,.65},{cx+475,-5600,.65},{cx-475,-5600,.65},0x73604b,240);
        // Transverse timber deck planking & steel wheel-runner strips along both travel lanes.
        for(double py=-8360.;py<-5640.;py+=80.){
            const uint32 plankCol=(int(fabs(py)/80.)%2==0)?0x78644f:0x6b5845;
            road.Quad({cx-468,py,.82},{cx+468,py,.82},{cx+468,py+72,.82},{cx-468,py+72,.82},plankCol,180);
        }
        for(double rx:{-205.,205.})
            road.Quad({cx+rx-78,-8390,1.02},{cx+rx+78,-8390,1.02},{cx+rx+78,-5610,1.02},{cx+rx-78,-5610,1.02},0x484d50,240);
        // Steel expansion seams & concrete abutments at Y=-5600 and Y=-8400.
        for(double sy:{-5600.,-8400.}){
            props.Box({cx,sy,1.0},{920,56,1.8},0x32373b);
            props.Box({cx,sy-14,1.35},{920,10,1.7},0x6c7378);
            props.Box({cx,sy+14,1.35},{920,10,1.7},0x6c7378);
            props.Box({cx,sy,1.45},{920,8,1.7},0x191b1c);
            for(int side:{-1,1}){
                const double bx=cx+side*495.;
                props.Box({bx,sy,36},{70,95,96},0x95938a);
                props.Box({cx+side*462.,sy+(sy>-7000.?30.:-30.),112},{26,8,72},0xf4b731);
                for(int b=0;b<3;b++)
                    props.Box({cx+side*462.,sy+(sy>-7000.?34.:-34.),88.+b*24.},{24,3,10},0x1f211f);
            }
        }
        // Concrete piers beneath abutments and mid-span.
        for(double py:{-5640.,-7000.,-8360.}) for(int side:{-1,1})
            props.Box({cx+side*458.,py,-14},{86,76,34},0x848279);
        // Steel pony-truss railings STRICTLY outside X=55200+-485 (block ONLY outside railings at +-520).
        for(int side:{-1,1}){
            const double xCurb=cx+side*472., xTruss=cx+side*495.;
            props.Box({xCurb,-7000,10},{34,2800,24},0x63523f);
            props.Box({xTruss,-7000,10},{26,2800,26},0x4b5659);
            props.Box({xTruss-side*12.,-7000,78},{12,2920,24},0xa2a8a1);
            props.Beam({xTruss,-5600,26},{xTruss,-6000,245},20,20,0x445256);
            props.Beam({xTruss,-6000,245},{xTruss,-8000,245},20,20,0x445256);
            props.Beam({xTruss,-8000,245},{xTruss,-8400,26},20,20,0x445256);
            for(int p=0;p<5;p++){
                const double y0=-6000.-p*400., y1=y0-400.;
                props.Box({xTruss,y0,136},{16,16,220},0x445256);
                if(p%2==0) props.Beam({xTruss,y0,26},{xTruss,y1,245},14,14,0x526165);
                else props.Beam({xTruss,y0,245},{xTruss,y1,26},14,14,0x526165);
            }
            props.Box({xTruss,-8000,136},{16,16,220},0x445256);
            // Warm amber dusk/night lanterns atop the cutoff bridge truss posts.
            for(double ly:{-6000.,-7000.,-8000.}){
                props.Round({xTruss,ly,245},{xTruss,ly,326},7,0x333a3c,8);
                props.Beam({xTruss,ly,322},{xTruss-side*44.,ly,330},8,8,0x333a3c);
                props.Box({xTruss-side*46.,ly,330},{34,28,12},0x2c3234);
                lamps.Round({xTruss-side*46.,ly,306},{xTruss-side*46.,ly,324},11,0xffd782,10);
            }
            block(cx+side*520.,-7000.,30,2800);
        }
    }

    // Hank's US 2 Roadside Pull-Off (X=10200..14800, Y=-15600..-14250, flat Elevation==0).
    // Clean gravel pull-off strictly clear of obstacles so Hank's stranded rig and player assist have ample room.
    {
        for(int i=0;i<3;i++) paint.Box({10900.+i*1600.,-14390,2},{560,12,2},0xe8dfbf);
        land.Box({12500,-15025,-2.4},{4800,1250,4},0x8e806b);
        land.Box({12500,-14950,-2.0},{4300,640,3.8},0x7c705d);
        // Tapered gravel entrance (east) and exit (west) aprons.
        land.Quad({14850,-15650,-0.4},{14920,-15650,-0.4},{15550,-14435,-0.4},{14850,-14435,-0.4},0x8e806b,300);
        land.Quad({10080,-15650,-0.4},{10150,-15650,-0.4},{10150,-14435,-0.4},{9450,-14435,-0.4},0x8e806b,300);
        // Rustic weathered timber wheel-stops strictly outside InRoadsideEventZone (Y=-15760, visual only).
        for(double wx:{10800.,11900.,13100.,14200.})
            props.Box({wx,-15760,11},{620,24,22},0x6b5842);
        props.Box({10020,-15760,65},{18,18,136},0x66543f);
        props.Box({10020,-15760,112},{20,20,14},0xf4b731);
    }

    // Kettle Brook Overlook (optional scenic pull-through on the outer side of US 2 at the hill crest).
    // Entry taper X=28950..32150, gravel pad X=32150..37350 / Y=600..1800, exit taper X=37350..40550.
    // All drivable ground follows Elevation(x). Every solid prop stands outside OnOverlookLoop.
    {
        const double padX0=OverlookPadX0, padX1=OverlookPadX1, padMid=(OverlookPadX0+OverlookPadX1)*.5;
        FRandomStream okRand(1406);
        auto okr=[&](double a,double b)->double{return okRand.FRandRange(a,b);};

        // Gravel loop and pad, tucked under the asphalt edge so it blends into the highway shoulder.
        for(double x=OverlookEntryX;x<OverlookExitX-1.;x+=200){
            const double x1=x+200;
            const double w0=OverlookOuterEdge(x)-435., w1=OverlookOuterEdge(x1)-435.;
            const double m0=FMath::Min(70.,w0*.5), m1=FMath::Min(70.,w1*.5);
            land.Quad(ground(x,428,-.6),ground(x1,428,-.6),ground(x1,435.+w1+m1,-.6),ground(x,435.+w0+m0,-.6),0x8e806b,300);
            const double c0=FMath::Max(w0,4.), c1=FMath::Max(w1,4.);
            land.Quad(ground(x,435.+c0*.2,-.25),ground(x1,435.+c1*.2,-.25),ground(x1,435.+c1*.88,-.25),ground(x,435.+c0*.88,-.25),0x7c705d,300);
        }
        // Dashed edge line across the open mouth of the loop, as at the other pull-offs.
        for(double x=29250;x<40500;x+=1500) for(int k=0;k<2;k++){
            const double d0=x+k*250., d1=d0+250.;
            paint.Quad(ground(d0,380,1.65),ground(d1,380,1.65),ground(d1,391,1.65),ground(d0,391,1.65),0xe8dfbf,315);
        }

        // Timber-edged grass island between the highway shoulder and the pad (X=33400..36100, Y=505..585).
        for(double x=33400;x<36100;x+=300){
            for(double ty:{505.,585.}) props.Beam(ground(x,ty,9),ground(x+300,ty,9),16,18,0x61503c);
            land.Quad(ground(x,513,16),ground(x+300,513,16),ground(x+300,577,16),ground(x,577,16),0x7f8043,200);
        }
        for(double tx:{33400.,36100.}) props.Beam(ground(tx,497,9),ground(tx,593,9),16,18,0x61503c);
        for(double rx:{33480.,padMid,36020.}){
            V p=ground(rx,545);
            props.Box(p+V(0,0,58),{12,12,98},0xd3ccb9);
            props.Box(p+V(0,0,97),{14,14,11},0xf6a339);
        }
        block(padMid,545,2700,90);
        // Old granite mile marker at the west tip of the island.
        {
            V p=ground(33330,545);
            props.Box(p+V(0,0,44),{18,32,100},0xa7a59c,FRotator(2,0,3));
            props.Box(p+V(0,0,2),{34,46,10},0x8d8b83);
            label(p+V(-11,0,66),180,11,TEXT("US 2"),FColor(62,62,58));
            block(33330,545,34,46);
        }

        // Low timber guard rail along the valley edge of the pad, with boulders closing both ends.
        timberGuardrail(padX0,padX1,1835);
        block(padMid,1835,padX1-padX0,22);
        auto boulder=[&](double x,double y,double s,double yaw){
            V p=ground(x,y);
            props.Box(p+V(0,0,s*.3),{s*1.25,s,s*.8},0x77746b,FRotator(7,yaw,5));
            props.Box(p+V(s*.5,s*.3,s*.2),{s*.6,s*.55,s*.45},0x8a877d,FRotator(-6,yaw+40.,9));
            block(x,y,s*1.3,s*1.3);
        };
        boulder(31350,1720,88,20);
        boulder(31750,1860,104,65);
        boulder(32050,1905,80,130);
        boulder(37450,1905,84,15);
        boulder(37750,1860,100,100);
        boulder(38150,1720,92,50);

        // Shuttered rest-area hut behind the west end of the rail: closed, but swept and kept up by locals.
        {
            V p=ground(32600,2090);
            block(32600,2090,600,420);
            props.Box(p+V(0,0,4),{600,420,36},0x73716b);
            props.Box(p+V(0,0,150),{560,380,270},0x6c5a47);
            props.Box(p+V(0,0,298),{552,220,30},0x6c5a47);
            for(double sx:{-280.,280.}) for(double sy:{-190.,190.})
                props.Box(p+V(sx,sy,150),{20,20,272},0x4a3d30);
            for(int s:{-1,1}) props.Box(p+V(0,s*112.,311),{640,250,18},0x3d4340,FRotator(0,0,s*15));
            // Barred door, two boarded shutters and a plain notice on the front (-Y) wall.
            props.Box(p+V(-130,-192,118),{96,8,200},0x284e3d);
            props.Box(p+V(-130,-198,122),{132,6,14},0x857157);
            props.Box(p+V(-88,-200,122),{12,6,18},0x2c3234);
            for(double wx:{50.,185.}){
                props.Box(p+V(wx,-192,165),{104,8,92},0x4a3d30);
                for(double bz:{138.,192.}) props.Box(p+V(wx,-197,bz),{110,5,10},0x3a3027);
            }
            props.Box(p+V(118,-194,250),{250,6,40},0xf1e7d5);
            label(p+V(118,-198,250),-90,22,TEXT("REST AREA CLOSED"),FColor(58,46,36));
            // Neat stack of split firewood against the east wall.
            for(int row=0;row<3;row++) for(int k=0;k<5;k++){
                const double lx=298.+k*24.+(row%2)*12., lz=30.+row*22.;
                props.Round(p+V(lx,-150,lz),p+V(lx,-60,lz),12,(k+row)%2?0x6a5038:0x7c6146,8);
            }
        }

        // Rustic routed-timber name sign behind the rail, facing the pad and the highway.
        {
            V p=ground(33700,1895);
            for(double sx:{-420.,420.}){
                props.Round(p+V(sx,0,0),p+V(sx,0,262),14,0x5a4530,10);
                block(33700.+sx,1895,30,30);
            }
            props.Box(p+V(0,0,254),{960,22,12},0x4a3826);
            props.Box(p+V(0,0,190),{900,14,112},0x6b5237);
            props.Box(p+V(0,-6,190),{872,6,88},0x4f3b27);
            label(p+V(0,-11,192),-90,58,TEXT("KETTLE BROOK OVERLOOK"),FColor(240,222,170));
            props.Box(p+V(0,0,112),{520,12,38},0x6b5237);
            label(p+V(0,-8,112),-90,22,TEXT("US 2   /   EST. 1936"),FColor(226,208,160));
        }

        // Picnic tables on the grass ledge between the rail and the slope.
        auto picnic=[&](double x,double y,double yawDeg){
            const V p(x,y,hollowZ(x,y));
            const FRotator rot(0,yawDeg,0);
            const FQuat q=rot.Quaternion();
            props.Box(p+q.RotateVector({0,0,78}),{190,80,7},0x857159,rot);
            for(double by:{-64.,64.}) props.Box(p+q.RotateVector({0,by,46}),{190,28,6},0x7a6650,rot);
            for(double lx:{-68.,68.}){
                props.Beam(p+q.RotateVector({lx,-78,0}),p+q.RotateVector({lx,30,76}),9,9,0x5d4b39);
                props.Beam(p+q.RotateVector({lx,78,0}),p+q.RotateVector({lx,-30,76}),9,9,0x5d4b39);
                props.Box(p+q.RotateVector({lx,0,42}),{9,156,7},0x5d4b39,rot);
            }
            block(x,y,200,170);
        };
        picnic(34800,2080,0);
        picnic(35600,2110,12);

        // Weathered interpretive board under a small shingle roof.
        {
            V p=ground(36300,1885);
            for(double sx:{-125.,125.}) props.Box(p+V(sx,0,112),{12,12,236},0x5d4b39);
            props.Box(p+V(0,0,165),{270,10,126},0x6b5237);
            props.Box(p+V(0,-5,165),{252,4,110},0xcfc6ae);
            for(int s:{-1,1}) props.Box(p+V(0,s*24.,240),{300,60,8},0x3d4340,FRotator(0,0,s*20));
            label(p+V(0,-8,200),-90,20,TEXT("KETTLE BROOK"),FColor(54,44,34));
            label(p+V(0,-8,168),-90,10,TEXT("SPRING-FED. RUNS NORTH TO THE RIVER."),FColor(70,58,46));
            label(p+V(0,-8,140),-90,10,TEXT("KEPT UP BY THE MILLHAVEN GRANGE"),FColor(70,58,46));
            block(36300,1885,270,20);
        }

        // Stone cairn at the east end of the ledge.
        {
            const V c(36950,1935,hollowZ(36950,1935));
            double r=52., z=0.;
            for(int k=0;k<6;k++){
                const double tall=26.-k*2.;
                const V o(k%2?4.:-3.,k%2?-3.:4.,z);
                props.Tube(c+o,c+o+V(0,0,tall),r,r*.86,k%2?0x7b7a72:0x8d8a80,7);
                z+=tall; r*=.8;
            }
            block(36950,1935,110,110);
        }

        // One warm lamp over the east end of the pad, lit at dusk with the other yard lamps.
        yardLamp(37150,1890,-90);
        block(37150,1890,30,30);

        // Highway signs. Eastbound boards stand on the outer verge, westbound boards on the inner verge, all clear of the lanes.
        sign(15000,760,TEXT("SCENIC OVERLOOK 1/4 MI"),0x5c4632,1);
        sign(52400,-780,TEXT("SCENIC OVERLOOK 1/4 MI"),0x5c4632,-1);
        auto entrySign=[&](double x,double y,int direction){
            const double w=700.;
            V p=ground(x,y);
            for(double sy:{-230.,230.}){
                props.Box(p+V(0,sy,116),{11,11,238},0x736752);
                block(x,y+sy,15,15);
            }
            props.Box(p+V(0,0,250),{12,w,112},0xf1e7d5);
            props.Box(p+V(-direction*7.,0,250),{5,w-9.,104},0x5c4632);
            label(p+V(-direction*11.,-65,250),direction==1?180:0,42,TEXT("KETTLE BROOK OVERLOOK"),FColor::White);
            // Arrow toward the overlook (+Y): right for eastbound drivers, left for westbound.
            const double fx=-direction*10.5;
            props.Beam(p+V(fx,212,250),p+V(fx,318,250),2,13,0xf1e7d5);
            for(int z:{-1,1}) props.Beam(p+V(fx,324,250),p+V(fx,286,250.+z*36.),2,13,0xf1e7d5);
        };
        entrySign(28850,820,1);
        entrySign(40750,-820,-1);

        // The view: a grassy hollow falling away north of the rail.
        for(double x=hollowX0;x<hollowX1;x+=250) for(double y=hollowY0;y<hollowY1;y+=400){
            auto at=[&](double px,double py){return V(px,py,hollowZ(px,py));};
            const bool low=hollowZ(x+125,y+200)<Elevation(x)-260.;
            land.Quad(at(x,y),at(x+250,y),at(x+250,y+400),at(x,y+400),low?0x7f8043:0x898445,530);
        }
        // Kettle Brook: rises at a spring on the east rim, tumbles down the hollow wall in a short falls,
        // then winds north across the floor and out over the lowland.
        const TArray<FVector2D> kettlePts={
            {38960,5150},{38450,5230},{37900,5330},{37450,5560},{37000,6050},{36650,6800},
            {36450,7700},{36550,8700},{36350,10000},{36100,12000},{36400,14500},{36000,17600}
        };
        auto segDist=[](double x,double y,FVector2D a,FVector2D b)->double{
            const FVector2D q(x,y), ab=b-a;
            const double len2=FVector2D::DistSquared(a,b);
            const double t=len2>1.?FMath::Clamp(FVector2D::DotProduct(q-a,ab)/len2,0.,1.):0.;
            return FVector2D::Distance(q,a+ab*t);
        };
        auto nearKettle=[&](double x,double y,double margin)->bool{
            for(int i=0;i+1<kettlePts.Num();i++)
                if(segDist(x,y,kettlePts[i],kettlePts[i+1])<margin) return true;
            return false;
        };
        {
            TArray<V> bk;
            for(int i=0;i+1<kettlePts.Num();i++){
                const FVector2D a=kettlePts[i], b=kettlePts[i+1];
                const int n=FMath::Max(1,int(ceil(FVector2D::Distance(a,b)/200.)));
                for(int k=0;k<n;k++){
                    const FVector2D c=a+(b-a)*(double(k)/n);
                    bk.Add(V(c.X,c.Y,hollowZ(c.X,c.Y)));
                }
            }
            const FVector2D mouth=kettlePts.Last();
            bk.Add(V(mouth.X,mouth.Y,hollowZ(mouth.X,mouth.Y)));
            TArray<V> perp;
            perp.SetNum(bk.Num());
            for(int i=0;i<bk.Num();i++){
                V d=V::ZeroVector;
                if(i>0) d+=(bk[i]-bk[i-1]).GetSafeNormal2D();
                if(i+1<bk.Num()) d+=(bk[i+1]-bk[i]).GetSafeNormal2D();
                d=d.GetSafeNormal2D();
                perp[i]=V(-d.Y,d.X,0);
            }
            for(int i=0;i+1<bk.Num();i++){
                const V a=bk[i], b=bk[i+1];
                const bool falls=a.X>37480;
                const double hw=falls?95.:(a.Y>hollowY1?170.:130.);
                auto ribbon=[&](FBatch& batch,double s,double z,uint32 col){
                    V dz(0,0,z);
                    batch.Quad(a-perp[i]*s+dz,b-perp[i+1]*s+dz,b+perp[i+1]*s+dz,a+perp[i]*s+dz,col,380);
                };
                ribbon(land,hw+60.,3.,0x7a6f59);
                ribbon(water,hw,6.5,falls?0x8fb0b8:0x4c6b78);
                ribbon(water,hw*.5,7.2,falls?(i%2?0xe9f0ee:0xc4d6d8):0x3a5664);
                // Ledge stones either side of the white water.
                if(falls && i%2==0) for(int side:{-1,1})
                    props.Box(a+perp[i]*(side*(hw+75.))+V(0,0,22),{120,105,90},i%4?0x747066:0x85827a,FRotator(8,i*37.,6));
            }
            // Stone-ringed spring pool on the rim and a foaming plunge pool at the foot of the falls.
            const V spring(39030,5150,Elevation(39030)-6.);
            water.Round(spring+V(0,0,1),spring+V(0,0,7),135,0x3a5664,12);
            for(int k=0;k<8;k++){
                if(k==4) continue;
                const double ang=k*PI/4.;
                props.Box(spring+V(cos(ang)*150.,sin(ang)*150.,10),{70,56,44},k%2?0x747066:0x85827a,FRotator(5,k*45.,7));
            }
            const V plunge(37450,5560,hollowZ(37450,5560));
            water.Round(plunge+V(0,0,5),plunge+V(0,0,9),230,0x4c6b78,14);
            water.Round(plunge+V(40,-10,9),plunge+V(40,-10,10.5),100,0xe2ebe9,10);
        }

        // Autumn maples and birches in red, orange and gold, with a few dark spruce for contrast.
        FBatch vista;
        constexpr uint32 maple[]={0x95412a,0xae4f20,0xc16b2b,0xb23a26,0xc89437};
        constexpr uint32 birch[]={0xe3a234,0xd9b540};
        auto leafy=[&](V p,double h,uint32 tint,uint32 bark){
            vista.Tube(p,p+V(0,0,h*.72),h*.021,h*.009,bark,6,false);
            for(int j=0;j<3;j++){
                const double ox=okr(-.14,.14), oy=okr(-.14,.14), oz=okr(.52,.88);
                V o=p+V(ox,oy,oz)*h;
                double r=okr(.152,.269)*h;
                vista.Tube(o-V(0,0,r),o-V(0,0,r*.18),r*.22,r,tint,7,false);
                vista.Tube(o-V(0,0,r*.18),o+V(0,0,r*.62),r,r*.84,tint,7,false);
                vista.Tube(o+V(0,0,r*.62),o+V(0,0,r),r*.84,2,tint,7,false);
            }
        };
        auto plant=[&](V p,double h){
            const double kind=okr(0,1);
            if(kind<.5) leafy(p,h,maple[okRand.RandRange(0,4)],0x4c3828);
            else if(kind<.82) leafy(p,h*.9,birch[okRand.RandRange(0,1)],0xe4dfd0);
            else{
                vista.Tube(p,p+V(0,0,h*.72),h*.021,h*.009,0x4c3828,6,false);
                for(int tier=0;tier<4;tier++){
                    const double z=h*(.19+.155*tier);
                    vista.Tube(p+V(0,0,z),p+V(0,0,z+h*.365),h*(.223-.033*tier),2,0x244636,8,false);
                }
            }
        };
        // Young trees in the hollow and taller ones on the lowland beyond, leaving the brook and the line of sight to the falls open.
        for(int n=0;n<150;n++){
            const double x=okr(hollowX0+100,hollowX1-100), y=okr(3200,16800);
            if(y>hollowY1 && (x<34500 || x>37500)) continue;
            if(nearKettle(x,y,420) || segDist(x,y,{35000,1900},{38500,5200})<650) continue;
            plant(V(x,y,hollowZ(x,y)-35.),y>hollowY1?okr(900,1900):okr(480,1000));
        }
        // Trees flanking the tapers, well outside the drivable loop.
        for(int n=0;n<34;n++){
            const double x=n%2?okr(37700,40700):okr(29200,31200);
            const double y=okr(OverlookOuterEdge(x)+480.,n%2?2330.:2080.);
            block(x,y,47,47);
            plant(V(x,y,hollowZ(x,y)-29.),okr(800,1500));
        }
        vista.Finish(Range,root);

        // Nearer layered ridgelines north of the hollow, in front of the far mountains.
        const double ridges[][5]={
            {30000,27000,3400,9500,2400},{41500,30000,4200,12500,3100},{24500,36000,5200,14500,3600},
            {35500,38000,6400,17000,4200},{47500,40000,5800,16000,4000}
        };
        constexpr uint32 ridgeTint[]={0x7d6a3a,0x86703a,0x5f6f58,0x566a5c,0x4d615b};
        for(int i=0;i<5;i++)
            land.Tube(V(ridges[i][0],ridges[i][1],-60),V(ridges[i][0],ridges[i][1],ridges[i][2]),ridges[i][3],ridges[i][4],ridgeTint[i],11);
    }

    // Pine Creek Sawmill (X=-5200..6200, Y=-14000..-19400, flat Elevation==0):
    // Third regional destination — distinct North Woods timber-framed sawmill, log decks, sawdust silo & lumber bay.
    {
        for(int i=0;i<6;i++) paint.Box({-4550.+i*1920.,-14390,2},{560,12,2},0xe8dfbf);
        // Gravel logging apron (Y=-14435..-15700) + compacted timber yard (Y=-15700..-19400).
        land.Box({500,-15067.5,-2.5},{11400,1265,4},0x8b7b63);
        for(double tx:{-3400.,-1100.,1400.,4100.})
            land.Box({tx,-15067.5,-2.1},{960,1180,3.8},0x786954);
        road.Box({500,-17550,-2.5},{11400,3700,4},0x5d5e5b);
        road.Box({500,-15700,-1.8},{11400,36,4},0x968975);
        // Subtle sawdust-dusted timber yard fringes along far perimeter edges.
        land.Box({500,-19360,-2.0},{11400,140,3.8},0xa48c64);

        // Forgiving Pine Creek Pull-Through Bay (X=-3400..1200, Y=-19050..-17850).
        road.Box({-1100,-18450,-1.6},{4640,1240,2.6},0x525554);
        for(double by:{-17850.,-19050.}){
            paint.Box({-1100,by,1.2},{4620,22,1.2},0xf4b731);
            paint.Box({-1100,by+(by>-18450?-34:34),1.2},{4540,9,1.2},0xf2ead6);
        }
        for(double ex:{-3400.,1200.}){
            for(int s=-1;s<=1;s+=2) paint.Box({ex,-18450.+s*450.,1.2},{18,240,1.2},0xf4b731);
            paint.Box({ex,-18450,1.2},{14,320,1.2},0xf2ead6);
        }
        for(int i=0;i<5;i++) paint.Box({-2700.+i*820.,-18450,1.2},{340,12,1.2},0xe8dfbf);
        paint.Box({-3020,-18450,1.2},{38,1040,1.2},0xfbf3d4);
        for(double ax:{-2250.,450.}){
            paint.Box({ax,-18450,1.2},{260,26,1.2},0xfbf3d4);
            paint.Beam({ax-140,-18450,1.2},{ax-40,-18365,1.2},24,2,0xfbf3d4);
            paint.Beam({ax-140,-18450,1.2},{ax-40,-18535,1.2},24,2,0xfbf3d4);
        }
        paintWord(TEXT("LOAD BAY"),{-950,-18450,1.3},V(1,0,0),V(0,-1,0),112,180,148,0xf2ead6);
        // Four glowing amber corner guide beacons outside bay perimeter (visual only, zero block).
        for(double bx:{-3520.,1320.}) for(double by:{-17740.,-19160.}){
            props.Round({bx,by,0},{bx,by,94},10,0x3c4142,10);
            props.Round({bx,by,64},{bx,by,82},10.5,0xf4b731,10);
            lamps.Round({bx,by,94},{bx,by,110},10,0xffaa28,10);
        }
        // Prominent bay sign strictly south of driving yard (Y=-19580 < -19400).
        {
            V p(-1100,-19580,0);
            const FString title=TEXT("PINE CREEK SAWMILL   /   LUMBER BAY (E)");
            const double w=title.Len()*21.+44.;
            props.Box(p+V(-w*.32,0,118),{12,12,240},0x5e4934);
            props.Box(p+V(w*.32,0,118),{12,12,240},0x5e4934);
            props.Box(p+V(0,0,248),{w,14,100},0xf1e7d5);
            props.Box(p+V(0,8,248),{w-10.,5,90},0x154f39);
            label(p+V(0,13,248),90,38,title,FColor::White);
            block(p.X,p.Y,w*.68,24);
        }

        // Timber-framed open sawmill shed with sawtooth roof (south of yard at Y=-20750, block south of -19825).
        {
            V p(-1100,-20750,0);
            const double w=5600, d=1850, h=720;
            block(p.X,p.Y,w,d);
            // Concrete mill slab + heavy cedar perimeter timber posts + upper plank siding.
            props.Box(p+V(0,0,18),{w+40,d+40,42},0x7a7770);
            props.Box(p+V(0,-d*.5+14,h*.5),{w,28,h},0x6f5136);
            for(int s:{-1,1}) props.Box(p+V(s*(w*.5-14),0,h*.5),{28,d,h},0x6f5136);
            // Upper front apron wall above open saw-floor bays (Z=420..720).
            props.Box(p+V(0,d*.5-18,570),{w,36,300},0x7c5b3e);
            for(double px=-w*.5+40;px<=w*.5-40;px+=790.){
                props.Box(p+V(px,d*.5-22,h*.5),{36,36,h},0x523924);
                props.Beam(p+V(px,d*.5-22,340),p+V(px+(px<0?140.:-140.),d*.5-22,430),18,18,0x523924);
            }
            // Open saw-floor interior: timber headrig carriage, stacked rough-cut boards & warm overhead worklamps.
            for(double bx:{-2100.,-850.,400.,1650.}){
                for(int k=0;k<6;k++)
                    props.Box(p+V(bx,120,44.+k*30.),{760,360,26},k%2?0xd2a467:0xbe8e52);
                props.Box(p+V(bx,460,412),{110,36,16},0x333839);
                lamps.Box(p+V(bx,460,402),{96,26,7},0xffe29c);
            }
            // Sawtooth north-light corrugated tin roof (4 distinct stepped bays!).
            for(int bay=0;bay<4;bay++){
                const double bx=-w*.5+700.+bay*1400.;
                props.Box(p+V(bx,0,h+95),{1420,d+120,24},0x3c4d45,FRotator(16,0,0));
                props.Box(p+V(bx-685,0,h+145),{22,d+40,185},0x2e4249);
            }
            props.Box(p+V(0,d*.5+24,h-20),{w+24,52,24},0xe5dbc5);
            label({p.X,p.Y+d*.5+34,605},90,114,TEXT("PINE   CREEK   SAWMILL"),FColor(246,232,194));
        }

        // Tall galvanized sawdust silo + overhead cyclone blower pipe + sawdust pile (east of sawmill, Y=-20850).
        {
            V sl(2550,-20850,0);
            block(sl.X,sl.Y,1000,1000);
            for(int j=0;j<4;j++){
                V off(j&1?250:-250,j&2?250:-250,0);
                props.Round(sl+off,sl+off+V(0,0,720),22,0x4d5354,10);
                props.Beam(sl+off,sl+V(off.X,-off.Y,680),14,14,0x3c4243);
            }
            props.Tube(sl+V(0,0,500),sl+V(0,0,780),75,380,0x8d9491,20);
            props.Round(sl+V(0,0,780),sl+V(0,0,1860),380,0xa4aba8,22);
            props.Round(sl+V(0,0,1320),sl+V(0,0,1460),384,0x1b5239,22);
            props.Tube(sl+V(0,0,1860),sl+V(0,0,2100),398,28,0x49514e,22);
            // Overhead steel sawdust blower duct from sawmill roof to silo top.
            props.Round({1650,-20750,840},{2550,-20850,1920},38,0x7f8786,12);
            // Golden conical sawdust pile beside the silo.
            V sp(3580,-20680,0);
            block(sp.X,sp.Y,960,960);
            props.Tube(sp,sp+V(0,0,460),510,48,0xd1b174,18);
        }

        // Cedar Scale & Dispatch Office outside east yard edge (X=6680, Y=-16800, block X=6360..7000 > 6200).
        {
            V sc(6680,-16800,0);
            block(sc.X,sc.Y,640,920);
            props.Box(sc+V(0,0,165),{620,900,330},0x78593d);
            for(int s:{-1,1})
                props.Box(sc+V(s*165.,0,368),{380,980,20},0x384941,FRotator(s*15,0,0));
            props.Box(sc+V(-314,0,175),{14,340,126},0x3a3228);
            lamps.Box(sc+V(-322,0,175),{6,314,104},0xffe5ad);
            props.Box(sc+V(-318,0,292),{12,560,64},0x164a35);
            label(sc+V(-326,0,292),180,32,TEXT("SCALE & DISPATCH"),FColor(248,240,218));
        }

        // Huge stacked pine log decks strictly outside west yard edge (X=-5900, max X=-5540 < -5200).
        for(double py:{-16100.,-17400.,-18700.}){
            V p(-5900,py,0);
            block(p.X,p.Y,720,980);
            for(double sx:{-260.,260.}) props.Box(p+V(sx,0,16),{28,960,32},0x463424);
            // 3-tier pyramid of spruce/pine sawlogs with bark + pale cut-wood ends.
            for(int tier=0;tier<3;tier++){
                const int count=5-tier;
                const double z=78.+tier*78.;
                for(int k=0;k<count;k++){
                    const double ly=py+(k-(count-1)*.5)*96.;
                    props.Round({p.X-340,ly,z},{p.X+340,ly,z},46,(k+tier)%2?0x59422e:0x4c3725,12);
                    props.Round({p.X+338,ly,z},{p.X+344,ly,z},41,0xdcb880,12);
                    props.Round({p.X-344,ly,z},{p.X-338,ly,z},41,0xdcb880,12);
                }
            }
        }

        // Bundled cedar lumber stacks outside east & southeast yard edges.
        auto lumberStack=[&](double lx,double ly){
            V p(lx,ly,0);
            block(lx,ly,760,440);
            for(int k=0;k<9;k++) props.Box(p+V(0,0,18.+k*32.),{756,436,28},k%2?0xd2a467:0xbe8e52);
            for(double dx:{-235.,235.}) props.Box(p+V(dx,0,152),{14,442,306},0x2d2b28);
        };
        lumberStack(6850,-18200);
        lumberStack(6850,-19300);
        lumberStack(4850,-20450);

        // Warm dusk/night yard floodlights along Pine Creek Sawmill perimeter.
        yardLamp(-5350,-15900,0);
        yardLamp(-3200,-19620,90);
        yardLamp(1200,-19620,90);
        yardLamp(6350,-15900,180);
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
        // Warm dusk/night yard perimeter lamps around Riverton Paper Mill (outside yard edges).
        yardLamp(55850,-15900,0);
        yardLamp(56180,-19620,60);
        yardLamp(67150,-15900,180);
        yardLamp(66780,-19620,120);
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
    // Warm dusk/night yard lamps along Millhaven Yard perimeter & highway exit apron.
    yardLamp(-7800,5280,-90);
    yardLamp(-4200,5280,-90);
    yardLamp(1100,5280,-90);
    yardLamp(6900,5280,-90);
    yardLamp(8760,1260,-135);
    V tower(17040,3170,Elevation(17040));
    for(int j=0;j<4;j++){
        V offset(j&1?280:-280,j&2?280:-280,0);
        props.Round(tower+offset,tower+offset+V(0,0,1790),25,0x696960);
        props.Beam(tower+offset,tower+V(offset.X,-offset.Y,1470),16,16,0x544a3f);
    }
    props.Round(tower+V(0,0,1480),tower+V(0,0,2230),472,0xc5baa3,24);
    props.Round(tower+V(0,0,1970),tower+V(0,0,2060),475,0x943727,24);
    props.Tube(tower+V(0,0,2220),tower+V(0,0,2420),495,20,0x575148,24);
    {
        // Roadside utility poles along Y=-915, excluding VT 14 Cutoff (fabs(x-55200)<1200) while spanning lines cleanly overhead.
        TArray<double> poleX;
        for(double x=-9800;x<78500;x+=4100){
            if(fabs(x-55200)<1200){
                poleX.Add(53600);
                poleX.Add(56800);
            }else{
                poleX.Add(x);
            }
        }
        for(int i=0;i<poleX.Num();i++){
            const double x=poleX[i];
            V p=ground(x,-915);
            props.Round(p,p+V(0,0,1130),17,0x573f2a,8);
            props.Box(p+V(0,0,1030),{17,270,17},0x57442c);
            block(x,-915,30,30);
            if(i+1<poleX.Num()){
                V q=ground(poleX[i+1],-915);
                for(double y:{-112.,112.}){
                    V top(0,y,1055);
                    V mid=(p+q)*.5+top-V(0,0,124);
                    props.Beam(p+top,mid,3.8,3.8,0x292c27);props.Beam(mid,q+top,3.8,3.8,0x292c27);
                }
            }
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
                (fabs(x-55200)<1200 && y<=800 && y>=-14800) ||
                (fabs(x-55200)<1850 && (fabs(y)<1800 || fabs(y+14000)<1800)) ||
                (x>-6400 && x<7400 && y<-13500 && y>-22500) ||
                (x>9600 && x<15400 && y<-13800 && y>-16400) ||
                hypot(x-31500,y-3200)<1550 || hypot(x-44500,y+17200)<1450 || hypot(x-23500,y+16200)<1250 ||
                inRiver(x,y,750) || inCutoffStream(x,y,500) || fabs(y+915)<210)continue;
            // Trees on the overlook are drawn into a discarded batch so the random sequence, and so every other tree, is unchanged.
            const bool cleared=overlookClear(x,y);
            FBatch& grove=cleared?scratch:trees;
            if(dist<2020 && !cleared)block(x,y,47,47);
            V p=ground(x,y,-35);
            double h=random(820,2210);
            grove.Tube(p,p+V(0,0,h*.72),h*.021,9,0x4c3828,6,false);
            if(random(0,1)<.57){
                uint32 tint=n%3?0x244636:0x37523a;
                for(int tier=0;tier<4;tier++){
                    double z=h*(.19+.155*tier);
                    grove.Tube(p+V(0,0,z),p+V(0,0,z+h*.365),h*(.223-.033*tier),2,tint,8,false);
                }
            }else{
                uint32 tint=leaves[rand.RandRange(0,6)];
                for(int j=0;j<3;j++){
                    V o=p+V(random(-.14,.14),random(-.14,.14),random(.52,.88))*h;
                    double r=random(.152,.269)*h;
                    grove.Tube(o-V(0,0,r),o-V(0,0,r*.18),r*.22,r,tint,7,false);
                    grove.Tube(o-V(0,0,r*.18),o+V(0,0,r*.62),r,r*.84,tint,7,false);
                    grove.Tube(o+V(0,0,r*.62),o+V(0,0,r),r*.84,2,tint,7,false);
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
        if(fabs(x-55200)<1700 && y<=800 && y>=-14800)continue;
        if(x>-6400 && x<7400 && y<-13500 && y>-22500)continue;
        if(x>9600 && x<15400 && y<-13800 && y>-16400)continue;
        if(inRiver(x,y,450) || inCutoffStream(x,y,400) || (x>67800 && x<73600 && y<-13000))continue;
        V p=ground(x,y,-9);
        double size=random(18,68);
        auto color=i%5==0?0x937031:i%3?0x646330:0x6d7738;
        FBatch& tuft=overlookClear(x,y)?scratch:land;
        tuft.Tube(p,p+V(0,0,size*.9),size*1.2,size*.56,color,6);
        tuft.Tube(p+V(size*.7,0,0),p+V(size*.7,0,size*.6),size,size*.5,color,5);
    }
    for(int i=0;i<2500;i++){
        double x=random(First,Last);
        double y=random(467,585)*(i%2?1:-1)+(i%4<2?0:-14000);
        if(y>0 && x<10600)continue;
        if(x>55500 && x<67500 && y<-14000)continue;
        if(fabs(x-55200)<1700 && y<=800 && y>=-14800)continue;
        if(x>-6400 && x<7400 && y<-13500 && y>-22500)continue;
        if(x>9600 && x<15400 && y<-13800 && y>-16400)continue;
        if(x>67900 && x<73500 && y<-13000)continue;
        double size=random(4,18);
        FBatch& pebble=overlookClear(x,y)?scratch:land;
        pebble.Box(ground(x,y,-4),{size*1.5,size,size*.82},i%2?0x81715a:0xb5a479,FRotator(5,x,9));
    }
    // A few pavement repairs, all flush with the driving surface.
    for(int i=0;i<35;i++){
        double x=First+250*rand.RandRange(0,366);
        double y=(i%2?0:-14000)+random(95,295);
        double r=random(44,79);
        if(i%2==0 && x>=68000 && x<73250)continue;
        if(fabs(x-55200)<600)continue;
        road.Quad(ground(x,y-r,.68),ground(x+250,y-r,.68),ground(x+250,y+r,.68),ground(x,y+r,.68),0x424647);
    }
    land.Finish(Range,root,TEXT("/Game/Haul/M_Aggregate.M_Aggregate"),false);
    road.Finish(Range,root,TEXT("/Game/Haul/M_Aggregate.M_Aggregate"),false);
    water.Finish(Range,root,TEXT("/Game/Haul/M_Finish.M_Finish"),false);
    paint.Finish(Range,root,TEXT("/Game/Haul/M_Finish.M_Finish"),false);
    props.Finish(Range,root);
    lamps.Finish(Range,root,TEXT("/Game/Haul/M_Lamp.M_Lamp"),false);
}

