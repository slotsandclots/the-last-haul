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
    FBatch land,road,paint,props,trees,water;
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
    for(int i=0;i<6;i++)cone(550.+i*1000,2700+(i%2)*860.);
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
        // Forgiving pull-through bay (east-south side, open on both ends).
        for(double by:{-18250.,-18950.}) paint.Box({63400,by,1.2},{3600,16,1.2},0xf4b731);
        for(int i=0;i<4;i++) paint.Box({62250.+i*760.,-18600,1.2},{340,10,1.2},0xe8dfbf);
        paint.Box({61900,-18600,1.2},{34,670,1.2},0xfbf3d4);
        for(double ax:{63100.,64500.}){
            paint.Box({ax,-18600,1.2},{260,24,1.2},0xfbf3d4);
            paint.Beam({ax-140,-18600,1.2},{ax-40,-18520,1.2},22,2,0xfbf3d4);
            paint.Beam({ax-140,-18600,1.2},{ax-40,-18680,1.2},22,2,0xfbf3d4);
        }
        yardSign(63400,-19560,TEXT("PULL-THROUGH BAY"),0x154f39);
        // Marked reverse bay (west-south side, framed with cones and dock door behind).
        for(double bx:{58160.,58860.}) paint.Box({bx,-18250,1.2},{16,2000,1.2},0xe6dfc3);
        paint.Box({58510,-19230,1.2},{716,22,1.2},0xf4b731);
        paint.Beam({58160,-17250,1.2},{57960,-16980,1.2},14,2,0xf4b731);
        paint.Beam({58860,-17250,1.2},{59060,-16980,1.2},14,2,0xf4b731);
        for(int side:{-1,1})
            for(double cy:{-17250.,-17900.,-18550.,-19180.}) cone(58510.+side*375.,cy);
        yardSign(57720,-19540,TEXT("REVERSE BAY"),0x854724);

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
            }
            props.Box(p+V(0,d*.5+34,h-26),{w+20,68,26},0xe3dac6);
            label({60600,-19685,650},90,118,TEXT("RIVERTON   PAPER   MILL"),FColor(245,228,185));
        }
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

    // Mixed autumn hardwoods and conifers. Split into groves for view culling.
    constexpr uint32 leaves[]={0xc16b2b,0x95412a,0xc89437,0x8b8733,0x947331,0xae4f20,0xe3a234};
    for(int band=-4;band<=11;band++){
        for(int n=0;n<252;n++){
            double x=band*8200+random(0,8200), y=random(-32500,17100);
            double dist=RoadDistance(x,y);
            if(dist<810 || (x>-10800 && x<14100 && y>-1210 && y<8270) ||
                (x>54300 && x<68300 && y<-13400 && y>-22600) ||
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
}

