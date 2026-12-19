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
    FBatch land,road,paint,props,trees;
    auto ground=[](double x,double y,double h=0.){return V(x,y,Elevation(x)+h);};
    // A 2.28 km stadium circuit. Both straights share exactly the same hill.
    for(double x=-22000;x<89500;x+=250){
        for(double y=-26500;y<10000;y+=3650){
            land.Quad(ground(x,y,-6),ground(x+250,y,-6),ground(x+250,y+3650,-6),ground(x,y+3650,-6),0x898445,530);
        }
    }
    land.Box({33000,-7000,-69},{500000,500000,100},0x72763e);
    auto segment=[&](V start,V end,V right0,V right1,bool inYard){
        auto strip=[&](FBatch& b,double y0,double y1,double h,uint32 color){
            V z(0,0,h);
            b.Quad(start+right0*y0+z,end+right1*y0+z,end+right1*y1+z,start+right0*y1+z,color,315);
        };
        strip(land,-530,530,-3,0xa89475);
        strip(road,-435,435,0,0x56585a);
        for(double offset:{-300.,-108.,108.,300.})
            strip(road,offset-26,offset+26,.29,0x505153);
        for(double offset:{-12.,12.})strip(paint,offset-6,offset+6,1.65,0xf4b731);
        strip(paint,-391,-380,1.65,0xe8dfbf);
        if(!inYard)strip(paint,380,391,1.65,0xe8dfbf);
    };
    for(double x=First;x<Last;x+=250){
        segment(ground(x,0),ground(x+250,0),V::RightVector,V::RightVector,x>=-9500&&x<8750);
        segment(ground(x+250,-2*Radius),ground(x,-2*Radius),-V::RightVector,-V::RightVector,false);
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
        V p=ground(x,y);
        props.Box(p+V(0,0,116),{11,11,238},0x736752);
        props.Box(p+V(0,0,244),{12,291,101},0xf1e7d5);
        props.Box(p+V(-direction*7.,0,244),{5,282,93},bg);
        label(p+V(-direction*11.,0,244),direction==1?180:0,42,title,FColor::White);
        block(x,y,15,15);
    };
    sign(4850,588,TEXT("MILLHAVEN"),0x154f39);
    sign(12600,580,TEXT("GRADE   6%"),0x854724);
    sign(58000,601,TEXT("BRAKE TEST"),0x854724);
    sign(72400,586,TEXT("BEND  20 MPH"),0x854724);
    sign(19500,-14585,TEXT("YARD    0.2 MI"),0x154f39,-1);
    sign(-6000,-14585,TEXT("BEND  20 MPH"),0x854724,-1);
    for(double x=9800;x<78700;x+=1600)for(int side:{-1,1}){
        V p=ground(x,side>0?527:-14527,-4);
        props.Box(p+V(0,0,49),{12,12,98},0xd3ccb9);
        props.Box(p+V(0,0,88),{14,14,11},0xf6a339);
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
            if(dist<810 || (x>-10800 && x<14100 && y>-1210 && y<8270) || fabs(y+915)<210)continue;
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
        V p=ground(x,y,-9);
        double size=random(18,68);
        auto color=i%5==0?0x937031:i%3?0x646330:0x6d7738;
        land.Tube(p,p+V(0,0,size*.9),size*1.2,size*.56,color,6);
        land.Tube(p+V(size*.7,0,0),p+V(size*.7,0,size*.6),size,size*.5,color,5);
    }
    for(int i=0;i<2500;i++){
        double x=random(First,Last);
        double y=random(467,585)*(i%2?1:-1)+(i%4<2?0:-14000);
        if(y>0 && x<9000)continue;
        double size=random(4,18);
        land.Box(ground(x,y,-4),{size*1.5,size,size*.82},i%2?0x81715a:0xb5a479,FRotator(5,x,9));
    }
    // A few pavement repairs, all flush with the driving surface.
    for(int i=0;i<35;i++){
        double x=First+250*rand.RandRange(0,366);
        double y=(i%2?0:-14000)+random(95,295);
        double r=random(44,79);
        road.Quad(ground(x,y-r,.68),ground(x+250,y-r,.68),ground(x+250,y+r,.68),ground(x,y+r,.68),0x424647);
    }
    land.Finish(Range,root,TEXT("/Game/Haul/M_Aggregate.M_Aggregate"),false);
    road.Finish(Range,root,TEXT("/Game/Haul/M_Aggregate.M_Aggregate"),false);
    paint.Finish(Range,root,TEXT("/Game/Haul/M_Finish.M_Finish"),false);
    props.Finish(Range,root);
}

