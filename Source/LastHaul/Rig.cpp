#include "HaulDriver.h"
#include "HaulMesh.h"
#include "Components/SpotLightComponent.h"
#include "Components/TextRenderComponent.h"

using namespace Haul;
// The original Milestone 5 cab paint. Paint scheme 0 always uses these.
static constexpr uint32 CabBodyRgb=0x943727, CabTrimRgb=0xe7c694;
void AHaulDriver::MakeRig()
{
    // Batch p holds only the exterior painted panels and paint stripes, so ApplyCabPaint can recolour them.
    FBatch b,l,p;
    constexpr uint32 red=CabBodyRgb, trim=CabTrimRgb,steel=0x97a6a7, black=0x191f22, rubber=0x141719,wood=0x75412b;
    // Riveted long hood, twin rails, steps, air cleaners and saddle tanks.
    for(int side:{-1,1}){
        b.Box({-60.,side*40.,80},{815,12,30},black);
        p.Box({228.,side*99.,123},{214,52,23},red);
        p.Box({225.,side*122.,127},{212,4,6},trim);
        p.Box({300.,side*99.,94},{46,52,48},red);
        b.Box({324.,side*99.,102},{5,49,29},steel);
        for(int off:{-11,11})l.Box({327.,side*99.+off,103},{3,18,17},0xffecba);
        b.Round({-238.,side*83.,72},{-94.,side*83.,72},36,steel,24);
        for(double x:{-215.,-116.})b.Round({x,side*83.,72},{x+9,side*83.,72},37,black,24);
        b.Box({0.,side*94.,82},{170,52,39},steel);
        b.Box({0.,side*100.,55},{170,54,9},steel);
        for(int n=0;n<2;n++)b.Box({0.,side*119.,60.+n*43},{169,15,4},black);
        b.Round({123.,side*95.,122},{123.,side*95.,216},22,steel,20);
        for(double z:{142.,192.,217.})b.Round({123.,side*95.,z},{123.,side*95.,z+6},23,black,20);
        b.Round({-117.,side*103.,81},{-117.,side*103.,391},8,steel,16);
        b.Round({-117.,side*103.,121},{-117.,side*103.,284},14,0x596162,16);
        b.Round({-117.,side*103.,391},{-117.,side*103.,392},7,black,16);
        for(int j=0;j<11;j++) b.Round({-117.,side*103.,129.+j*14},{-117.,side*103.,132.+j*14},14.5,steel);
        b.Box({-454.,side*94.,48},{6,59,82},rubber);
        b.Box({-458.,side*94.,16},{2,56,6},trim);
        for(double z:{97.,195.})p.Box({6.,side*113.,z},{173,5,5},trim);
    }
    p.Box({224,0,152},{222,148,66},red);
    b.Box({225,0,186},{220,5,2},steel);
    b.Box({335,0,127},{14,151,134},steel);
    b.Box({343,0,127},{4,136,119},black);
    for(int j=-10;j<=10;j++)b.Box({346.,j*6.2,127},{4,2.6,116},steel);
    b.Box({349,0,49},{17,252,38},steel);
    b.Box({359,0,47},{3,49,22},0x283636);
    p.Box({349,0,175},{5,33,12},red);
    p.Box({352,0,175},{1,20,3},trim);
    b.Round({326,0,186},{326,0,197},3,steel);
    b.Box({326,0,197},{5,23,2},steel);
    b.Box({-445,0,80},{39,150,27},black);
    for(int j:{-1,1})for(int k:{0,1})l.Round({-466.,j*(34.+21*k),80},{-469.,j*(34.+21*k),80},8,0xd62f19);
    b.Box({-179,0,102},{156,114,9},0x687476);
    for(int j=0;j<12;j++)b.Box({-249.+j*12,0,109},{3,110,4},steel);
    b.Round({-325,0,101},{-325,0,125},49,black,24);
    b.Box({-325,0,114},{88,118,11},black);
    // Fifth-wheel slider rails, trunnion saddles, entry ramps, and release handle.
    for(int side:{-1,1}){
        b.Box({-325.,side*40.,97},{148,10,7},0x2b3134);
        b.Box({-325.,side*44.,108},{28,14,16},0x2b3134);
        b.Box({-368.,side*25.,118},{36,22,9},black,FRotator(16,0,0));
    }
    b.Round({-318,-48,114},{-318,-74,114},1.8,steel,8);
    b.Box({-318,-76,114},{8,3,5},steel);
    // Behind-cab pogo stick, coiled air/electrical lines, and gladhand stow bar (clear of trailer swing).
    b.Round({-116,-24,106},{-118,-24,232},2.4,steel,10);
    b.Round({-116,-24,106},{-116,-24,124},4.4,black,10);
    b.Box({-118,-24,230},{7,24,6},black);
    b.Box({-107,-10,206},{4,48,16},black);
    b.Box({-114,-10,172},{8,46,6},black);
    const uint32 lineCol[3]={0xb52b22,0x1c1f21,0x255b99};
    for(int k=0;k<3;k++){
        double ly=-24.+k*12.;
        b.Round({-109.,ly,206},{-118.,-24.+(k-1)*6.,228},1.9,lineCol[k],8);
        b.Round({-118.,-24.+(k-1)*6.,228},{-125.,ly,200},1.9,lineCol[k],8);
        b.Round({-125.,ly,200},{-118.,ly,172},1.9,lineCol[k],8);
        b.Round({-116.,ly,172},{-121.,ly,172},3.0,lineCol[k],10);
    }
    for(int side:{-1,1})l.Box({-107.,side*72.,286},{3,12,7},0xffe9bd);

    // Cab shell with open glazing and a split windshield.
    p.Box({0,0,143},{208,226,75},red);
    b.Box({0,0,181},{196,210,5},black);
    b.Box({66,0,187},{63,214,31},black);
    for(int side:{-1,1})b.Box({3.,side*108.,190},{196,11,32},0x49392e);
    // Padded seat backs and lower door trims.
    for(int side:{-1,1}){
        b.Box({-58.,side*54.,187},{54,52,12},0x4d3930);
        b.Box({-90.,side*54.,235},{12,43,46},0x604638);
        for(int j=-2;j<=2;j++)b.Box({-73.,side*54.+j*9.,225},{4,7,52},0x604638);
    }
    p.Box({-101,0,248},{10,225,89},red);
    b.Box({-95,0,249},{4,211,80},0x433930);
    p.Box({-6,0,302},{211,233,20},red);
    b.Box({-6,0,292},{206,222,5},0x423a31);
    b.Box({106,0,296},{52,230,5},0x3c3a35,FRotator(-9,0,0));
    for(int j=-2;j<=2;j++)l.Box({96.,j*47.,315},{14,13,8},0xff962d);
    for(int side:{-1,1}){
        p.Box({-77.,side*108.,247},{42,9,90},red);
        b.Box({4.,side*108.,205},{174,10,20},black);
        b.Box({-49.,side*111.,191},{24,10,5},steel);
        b.Box({-82.,side*51.,220},{12,52,77},0x3d3029);
        p.Beam({101.,side*105.,206},{83.,side*105.,294},13,12,red);
        b.Beam({94.,side*100.,206},{76.,side*100.,294},8,8,black);
        for(double z:{212.,274.})b.Round({69.,side*108.,z},{67.,side*142.,z},2.3,steel);
        b.Box({69.,side*142.,245},{7,30,66},black);
        b.Box({65.,side*142.,245},{2,27,62},0x29312e);
    }
    // Articulated split-windshield wipers pivoted at {91, +/-50, 214}; rotate around local X.
    for(int side:{-1,1}){
        FBatch w;
        // Pivot spindle cap & spring base resting at the lower cowl edge.
        w.Round({5.2,0.,0.},{8.8,0.,0.},2.2,black,10);
        w.Round({8.6,0.,0.},{9.4,0.,0.},1.1,steel,8);
        w.Box({7.6,0.,5.5},{2.4,2.8,10.0},black);
        // Sweeping wiper arm aligned to the windshield rake (-11.5 deg).
        w.Beam({8.2,0.,1.5},{4.2,0.,26.5},1.8,1.9,black);
        w.Beam({4.2,0.,26.5},{0.8,0.,45.0},1.4,1.6,black);
        w.Round({4.2,-1.1,26.5},{4.2,1.1,26.5},0.9,steel,8);
        // Twin-yoke blade frame & rubber squeegee (z = 22..66; clears pillars at +/-34 deg).
        w.Beam({4.8,0.,23.0},{-3.8,0.,65.0},1.5,1.8,black);
        w.Beam({3.8,0.,22.0},{-4.8,0.,66.0},1.2,2.2,rubber);
        for(double bz:{32.,44.,56.}){
            const double bx=FMath::Lerp(4.6,-3.6,(bz-23.)/42.);
            w.Box({bx,0.,bz},{2.0,2.2,1.6},black);
        }
        auto* wiper=w.Finish(this,RootComponent,TEXT("/Game/Haul/M_Finish.M_Finish"),false);
        wiper->SetRelativeLocation({91.,side*50.,214.});
        wiper->SetRelativeRotation(FRotator(0.,0.,side*32.));
        if(side<0) WiperL=wiper;
        else WiperR=wiper;
    }
    // Working halogen tractor headlights (toggled via HeadlightsOn in UpdateAtmosphere).
    for(int side:{-1,1}){
        auto* spot=NewObject<USpotLightComponent>(this);
        spot->SetupAttachment(RootComponent);
        spot->SetRelativeLocationAndRotation(V(334.,side*99.,103.),FRotator(-6.f,0.f,0.f));
        spot->SetMobility(EComponentMobility::Movable);
        spot->SetIntensityUnits(ELightUnits::Candelas);
        spot->SetLightColor(FLinearColor(1.0f,0.94f,0.80f));
        spot->SetAttenuationRadius(11000.f);
        spot->SetInnerConeAngle(18.f);
        spot->SetOuterConeAngle(42.f);
        spot->SetSourceRadius(12.f);
        spot->SetIntensity(28000.f);
        spot->SetCastShadows(false);
        spot->SetVisibility(HeadlightsOn);
        spot->RegisterComponent();
        if(side<0) HeadlightL=spot;
        else HeadlightR=spot;
    }
    b.Beam({101,0,209},{82,0,294},4,7,black);
    b.Box({73,0,204},{48,212,24},black);
    b.Box({49,0,205},{4,207,18},wood);
    b.Box({54,-47,212},{24,86,21},0x242524);
    b.Box({42,-47,212},{4,84,19},wood);
    for(int j=0;j<7;j++) b.Box({66.,-91.+j*28.,217},{8,21,1},rubber);
    for(int j=0;j<4;j++){
        b.Box({46.,12.+j*6.,207},{4,4,8},black);
        l.Box({43.,12.+j*6.,210},{1,3,1},j==0?0xed8a31:0x7c9489);
    }
    b.Box({46,50,207},{4,28,7},black);
    for(int j=0;j<6;j++)b.Box({43.,39.+j*4.,207},{1,1,7},steel);
    b.Box({46,86,207},{4,31,8},0x322721);
    b.Box({43,86,207},{2,24,1.5},trim);
    // Warm cab dash accent trim, brass gauge surround, and classic air-brake dash valves.
    b.Box({46.8,49,213.3},{0.6,106,0.9},trim);
    b.Box({46.8,0,196.7},{0.6,204,0.9},trim);
    b.Box({39.8,-47,221.1},{0.6,84.4,0.8},trim);
    b.Box({39.8,-47,202.9},{0.6,84.4,0.8},trim);
    for(double ey:{-88.8,-5.2}) b.Box({39.8,ey,212.0},{0.6,0.8,18.8},trim);
    l.Box({41.5,-47,222.0},{1.2,80,0.5},0xffb85e);
    // Yellow tractor park valve (diamond) and red trailer air supply valve (octagon).
    b.Round({47,1,200.5},{43.6,1,200.5},0.75,steel,8);
    b.Box({42.8,1,200.5},{1.5,3.0,3.0},0xe6b422,FRotator(0,0,45));
    b.Round({47,7,200.5},{43.6,7,200.5},0.75,steel,8);
    b.Round({43.6,7,200.5},{42.1,7,200.5},1.75,0xc82b1e,8);
    // Upper cab console with CB radio and hanging coiled microphone (clear of windshield & mirrors).
    b.Box({66,0,286.5},{26,68,7},0x26211e);
    b.Box({52.8,0,284.2},{1.0,66,1.5},trim);
    b.Box({62,6,280.5},{18,26,7},black);
    b.Box({52.8,6,280.5},{0.8,24,5.8},steel);
    l.Box({52.2,12.5,281.2},{0.4,5.2,2.0},0xff9a38);
    l.Box({52.2,3.0,281.2},{0.4,6.2,1.8},0x9ce29a);
    for(double ky:{-3.5,0.5,16.5}) b.Round({52.6,6.+ky,279.0},{51.2,6.+ky,279.0},0.95,0x222528,10);
    b.Box({52.5,-14,281.2},{2.0,4.4,5.2},steel);
    b.Box({51.0,-14,277.5},{3.0,5.0,7.2},0x1b1e20);
    for(int g=-1;g<=1;g++) b.Box({49.4,-14,278.7+g*1.1},{0.4,3.4,0.48},steel);
    b.Box({51.0,-16.6,278.0},{1.6,0.7,3.0},0x8f2d22);
    {
        constexpr int coilSteps=22;
        V prevCoil(52.4,-3.5,279.2);
        for(int k=1;k<=coilSteps;k++){
            const double t=static_cast<double>(k)/coilSteps;
            const double cx=FMath::Lerp(52.4,51.0,t);
            const double cy=FMath::Lerp(-3.5,-14.0,t);
            const double cz=FMath::Lerp(279.2,273.8,t)-6.8*sin(PI*t);
            const double spiral=t*7.0*2.0*PI;
            const double amp=0.85*sin(PI*t);
            V nextCoil(cx+cos(spiral)*amp,cy,cz+sin(spiral)*amp);
            b.Round(prevCoil,nextCoil,0.36,rubber,6);
            prevCoil=nextCoil;
        }
    }
    // Road speed, engine revs, fuel, truck condition and air pressure. Needles rotate about local X.
    auto legend=[&](V origin,FString text,float height){
        auto* mark=NewObject<UTextRenderComponent>(this);
        mark->SetupAttachment(RootComponent);
        mark->SetRelativeLocationAndRotation(origin,FRotator(0,180,0));
        mark->SetText(FText::FromString(text));mark->SetWorldSize(height);
        mark->SetHorizontalAlignment(EHTA_Center);mark->SetVerticalAlignment(EVRTA_TextCenter);
        mark->SetTextRenderColor(FColor(255,234,189));mark->SetCastShadow(false);
        mark->RegisterComponent();
    };
    for(double y:{-83.,-68.,-48.,-31.,-18.}){
        double r=(y==-68||y==-48)?9.:5.1;
        b.Round({42,y,212},{39,y,212},r,steel,32);
        b.Round({39,y,212},{38,y,212},r*.91,0x0e1416,32);
        for(int j=0;j<=20;j++){
            double ang=FMath::DegreesToRadians(j*12.4-124.);
            V v(0,sin(ang),cos(ang));
            V o(37.7,y,212);
            const uint32 tickCol=(r<=6 && j<=4)?0xe84a27:0xffe6bc;
            l.Beam(o+v*(r*(j%4==0?.57:.73)),o+v*r*.85,.24,.24,tickCol);
        }
        if(r>6){
            legend(V(37.36,y,208.8),y==-68?TEXT("MPH"):TEXT("RPM"),1.48f);
            for(int j=0;j<5;j++){
                double a=FMath::DegreesToRadians(-124.+j*(y==-68?61.:50.));
                legend(V(37.39,y+sin(a)*4.82,212+cos(a)*4.82),FString::FromInt(j*(y==-68?20:5)),1.2f);
            }
            FBatch needle;
            needle.Box({0,0,3},{.31,.47,7.6},0xff7335);
            auto* part=needle.Finish(this,RootComponent,TEXT("/Game/Haul/M_Lamp.M_Lamp"),false);
            part->SetRelativeLocation({37,y,212});
            if(y==-68)SpeedNeedle=part;else RevNeedle=part;
        }else{
            b.Box({39.8,y,204.9},{0.4,7.6,2.3},0x14181a);
            const TCHAR* gaugeLabel=(y==-83.)?TEXT("FUEL"):((y==-31.)?TEXT("COND"):TEXT("AIR"));
            legend(V(39.42,y,204.9),gaugeLabel,1.38f);
            FBatch needle;
            needle.Box({0,0,1.65},{.28,.38,4.3},0xff7335);
            auto* part=needle.Finish(this,RootComponent,TEXT("/Game/Haul/M_Lamp.M_Lamp"),false);
            part->SetRelativeLocation({37,y,212});
            part->SetRelativeRotation(FRotator(0,0,100));
            if(y==-83.) FuelNeedle=part;
            else if(y==-31.) TempNeedle=part;
            else AirNeedle=part;
        }
        b.Round({37,y,212},{36.5,y,212},r>6?1.0:0.72,steel);
    }
    b.Round({46,-54,185},{12,-54,194},4,black,20);
    FBatch wheel;
    for(int j=0;j<48;j++){
        auto rim=[](double i){return V(0,22.5*sin(i*PI/24),22.5*cos(i*PI/24));};
        wheel.Tube(rim(j),rim(j+1),1.64,1.64,0x231f1c,10,false);
    }
    for(int j:{-1,1}){
        wheel.Beam({1,0,0},{0.,21.*j,2},4,3,steel);
        wheel.Beam({1,0,0},{0.,15.*j,-16},3,2,steel);
    }
    wheel.Round({3,0,0},{-2,0,0},6,black,24);
    wheel.Round({-2,0,0},{-2.4,0,0},3,red,24);
    wheel.Box({-2.6,0,0},{.5,4,1},trim);
    Steering=wheel.Finish(this,RootComponent);
    Steering->SetRelativeLocation({12,-54,194});
    for(double x:{232.,-253.,-393.}){
        b.Round({x,-97,52},{x,97,52},10,black);
        for(int side:{-1,1}){
            FBatch tire;
            for(int dual=0;dual<(x>0?1:2);dual++){
                double y=-side*dual*29.;
                tire.Round({0,y-13,0},{0,y+13,0},52,rubber,36);
                for(int t=0;t<4;t++) tire.Round({0,y-12+t*6,0},{0,y-7+t*6,0},52.4,0x242628,36);
            }
            tire.Round({0,side*13.,0},{0,side*14.,0},34,0x3f4646,36);
            tire.Round({0,side*14.,0},{0,side*16.,0},30,steel,32);
            tire.Round({0,side*16.,0},{0,side*17.,0},22,black,24);
            tire.Round({0,side*17.,0},{0,side*21.,0},13,steel,24);
            for(int j=0;j<10;j++){
                V offset(17*cos(j*PI/5.),0,17*sin(j*PI/5.));
                tire.Round(offset+V(0,side*17.,0),offset+V(0,side*20.,0),2.35,steel,6);
            }
            auto* component=tire.Finish(this,RootComponent);
            component->SetRelativeLocation({x,side*102.,52});
            Wheels.Add(component);
        }
    }
    b.Finish(this,RootComponent);
    l.Finish(this,RootComponent,TEXT("/Game/Haul/M_Lamp.M_Lamp"),false);
    CabPaintSource=p;
    CabPaintMesh=p.Finish(this,RootComponent);
    if(Career.CabPaint!=0) ApplyCabPaint();
}

// Recolours the painted cab panels for Career.CabPaint. Safe to call at any time, any number of times.
void AHaulDriver::ApplyCabPaint()
{
    if(!CabPaintMesh || CabPaintSource.P.Num()==0) return;
    const FLinearColor oldBody=Paint(CabBodyRgb), oldTrim=Paint(CabTrimRgb);
    FLinearColor newBody=oldBody, newTrim=oldTrim;
    if(Career.CabPaint!=0){
        const FCabPaintDef& def=FCareerState::CabPaintDef(Career.CabPaint);
        newBody=Paint(def.BodyRgb);
        newTrim=Paint(def.TrimRgb);
    }
    TArray<FLinearColor> colors=CabPaintSource.C;
    for(FLinearColor& c:colors){
        if(c.Equals(oldBody,1.e-4f)) c=newBody;
        else if(c.Equals(oldTrim,1.e-4f)) c=newTrim;
    }
    CabPaintMesh->CreateMeshSection_LinearColor(0,CabPaintSource.P,CabPaintSource.I,CabPaintSource.N,CabPaintSource.UV,colors,{},false,false);
}

