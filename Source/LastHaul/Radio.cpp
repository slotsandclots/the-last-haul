#include "HaulDriver.h"
#include "HaulMesh.h"
#include "HaulCareer.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Sound/SoundWaveProcedural.h"

using namespace Haul;

// Cab radio (M6 F2). Three stations synthesized sample by sample at 24 kHz mono, same
// feeding scheme as the engine sound. All music timing runs off the sample counter.

static constexpr double RadioSR=24000.;
static constexpr int32 RadioBufferBytes=4800;
static constexpr int32 RadioMaxBlock=RadioBufferBytes/2;
static constexpr int32 RadioTuneSamples=9000;      // length of the tuning static burst
static constexpr double RadioMasterGain=0.22;      // keeps the radio under the engine
static constexpr int32 RadioEchoSize=8192;
static constexpr int32 RadioEchoDelay=7200;

// ---------------------------------------------------------------------------------------
// Tunes. Melody notation is ABC-like: C..B is the octave from middle C, c..b the octave
// above, ' and , shift an octave, a trailing number is the length in eighth notes, z is a
// rest, | and spaces are ignored. Sharps lists the letters the key signature sharpens.
// Chords: one per bar. Every bar must add up to UnitsPerBar.
// ---------------------------------------------------------------------------------------
enum ERadioStyle { RadioJig=0, RadioReel=1, RadioWaltz=2, RadioBallad=3 };

struct FRadioTune
{
    const TCHAR* Title;
    const char* Sharps;
    int32 Style;
    int32 UnitsPerBar;
    double UnitSec;
    const char* Form;
    const char* A;
    const char* AChords;
    const char* B;
    const char* BChords;
};

static const FRadioTune RadioAmTunes[]={
    {TEXT("Kettle Brook Jig"),"FC",RadioJig,6,.178,"AABBAABB",
        "d2f afd|e2g bge|d2f afd|ecA A3|d2f afd|g2b bag|gec ecA|d3 d2z",
        "D Em D A D G A D",
        "a2f d2f|g2e c2e|a2f d2f|e2d c2A|b2g d2g|a2f d2f|gfe cde|d3 d2z",
        "D A D A G D A D"},
    {TEXT("Sugarhouse Road Reel"),"F",RadioReel,8,.152,"AABBAABB",
        "G2BG dGBG|A2cA eAcA|G2BG dGBd|edcB A2D2|G2BG dGBG|c2ec gcec|dgfe dcBA|G2B2 G2z2",
        "G Am G D G C D G",
        "g2dg bgdg|f2df afdf|g2dg bgdg|agfe d2B2|e2Be gfed|c2ec gcec|dcBA GFED|G2B2 G2z2",
        "G D G D Em C D G"},
    {TEXT("Pine Creek Lamplight Waltz"),"FC",RadioWaltz,6,.235,"AABBAABB",
        "A2d2f2|a4f2|g2e2c2|e4A2|B2d2g2|b4g2|a2g2e2|d4z2",
        "D D A A G G A7 D",
        "f4ed|f4a2|g4fe|g4b2|a2f2d2|B2d2g2|f2e3c|d4z2",
        "D D G G D G A7 D"},
    {TEXT("Granite Notch Reel"),"F",RadioReel,8,.156,"AABBAABB",
        "A2eA cAeA|G2dG BGdG|A2eA cAea|gedB A2A2|A2eA cAeA|G2dG BGdG|eaag edBd|e2A2 A2z2",
        "Am G Am Em Am G Am Am",
        "a2ge a2ge|g2dB g2dB|a2ge abag|edBG A2A2|a2ge a2ge|g2dB g2dB|eaag edBd|e2A2 A2z2",
        "Am G Am Em Am G Am Am"},
    {TEXT("Mud Season Jig"),"F",RadioJig,6,.182,"AABBAABB",
        "d2d fed|c2c ege|d2d fed|cec d3|d2d fed|c2c ege|fed cAc|d3 d2z",
        "D C D D D C D D",
        "a2a afd|g2g gec|a2a afd|gec d3|a2a afd|g2g gec|fed cAc|d3 d2z",
        "D C D C D C D D"},
};
static constexpr int32 RadioAmTuneCount=UE_ARRAY_COUNT(RadioAmTunes);

static const FRadioTune RadioFmTunes[]={
    {TEXT("Last Light on Fourteen"),"F",RadioBallad,8,.395,"AABA",
        "B3d d2B2|e4 z2dB|c3e e2c2|d6 z2|B3d d2g2|e4 z2ed|c2B2 A2F2|G6 z2",
        "G Em C D G Em D7 G",
        "e3g g2e2|d4 B4|e3g g2e2|a4 f4|g3e e2B2|c4 e4|A2c2 e2c2|d6 z2",
        "C G C D Em C Am D"},
    {TEXT("Slow Water at Riverton"),"",RadioBallad,8,.41,"AABA",
        "e4 g2e2|c4 A4|A3c c2f2|d6 z2|e4 g2c'2|a4 e4|d2f2 e2d2|c6 z2",
        "C Am F G C Am G7 C",
        "a3f f2c2|g4 e4|a3f f2a2|g6 z2|e2a2 c'2a2|a4 f4|f2e2 d2f2|d6 z2",
        "F C F G Am F Dm G"},
    {TEXT("Tin Roof in October"),"FC",RadioBallad,6,.31,"AABA",
        "f3 a2f|d3 B3|B3 d2g|e6|f3 a2d'|b3 f3|e2g e2c|d6",
        "D Bm G A D Bm A7 D",
        "b3 g2d|a3 f3|b3 g2b|a6|f3 b2f|g3 d3|e2g b2g|e4 z2",
        "G D G A Bm G Em A"},
    {TEXT("Empty Trailer Home"),"FCG",RadioBallad,8,.385,"AABA",
        "c3e e2c2|A4 c4|d3f f2d2|e6 z2|c3e e2a2|f4 c4|B2d2 c2B2|A6 z2",
        "A F#m D E A F#m E7 A",
        "f3a a2f2|e4 c4|f3a a2f2|g4 b4|a3f f2c2|d4 f4|B2d2 f2d2|e6 z2",
        "D A D E F#m D Bm E"},
};
static constexpr int32 RadioFmTuneCount=UE_ARRAY_COUNT(RadioFmTunes);

// ---------------------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------------------
struct FRadioSeq
{
    int32 Tune=0, FormPos=0, Unit=0, NoteLeft=0, GapUnits=0;
    const char* Cur=nullptr;
    double ToTick=0;
    int32 Root=0;
    bool bMinor=false, bSeventh=false;
};

struct FRadioTick
{
    bool bNote=false, bBar=false, bGap=false;
    int32 Midi=-1, UnitInBar=0;
};

// Plucked or struck voice: short linear attack, exponential decay, optional strum delay.
struct FRadioVoice
{
    double Phase=0, Inc=0, Amp=0, Decay=1, AtkStep=0;
    double PendInc=0, PendPeak=0, PendDecay=1;
    int32 Atk=0, Delay=0;
};

// Sustained voice (fiddle, lead line) with glide and delayed vibrato.
struct FRadioLead
{
    double Phase=0, Freq=220, Target=220, Env=0, EnvTarget=0, Vib=0, Sus=1;
    int32 Age=0;
};

struct FRadioBlock
{
    double Hiss=0, CrackleGate=1, Fade=1;
};

struct FHaulRadioState
{
    ERadioStation Wanted=ERadioStation::Off;
    ERadioStation Playing=ERadioStation::Off;
    uint32 Seed=0x2545F491u;
    double Gain=0, Muffle=1, MuffleZ=0, TuneMix=0, StaticZ=0, WhistlePhase=0, Bridge=0;
    int32 TuneLeft=0;

    // WNCR 1240 AM
    FRadioSeq AmSeq;
    FRadioLead Fiddle;
    FRadioVoice Gtr[4];
    double AmHpZ=0, AmLp1=0, AmLp2=0, AmHum=0, AmCrackle=0, AmFade=0;

    // WVLY 98.3 FM
    FRadioSeq FmSeq;
    FRadioLead Lead;
    FRadioVoice Ep[4];
    FRadioVoice Bass;
    double BrushEnv=0, BrushDecay=.9996, BrushLpA=0, BrushLpB=0, Trem=0;
    float Echo[RadioEchoSize]={};
    int32 EchoPos=0;

    // NOAA weather band
    double WxPhase=0, WxPitch=108, WxEnv=0, WxEnvTarget=0, WxFric=0, WxPrevNoise=0;
    double WxF[3]={500,1500,2500}, WxFT[3]={500,1500,2500};
    double WxA1[3]={}, WxB0[3]={}, WxR2[3]={}, WxY1[3]={}, WxY2[3]={};
    double WxHpZ=0, WxLp=0, WxHissZ=0, WxDuck=0, WxTonePhase=0;
    int32 WxSylLeft=0, WxSylsLeft=0, WxCtl=0, WxAlertIn=240000, WxAlertPos=-1;

    int16 Pcm[RadioMaxBlock]={};
};

// ---------------------------------------------------------------------------------------
// Small DSP helpers
// ---------------------------------------------------------------------------------------
static FORCEINLINE uint32 RadioRand(uint32& Seed)
{
    Seed=Seed*1664525u+1013904223u;
    return Seed>>8;
}
static FORCEINLINE double RadioNoise(uint32& Seed)
{
    Seed=Seed*1664525u+1013904223u;
    return (double)(int32)Seed*(1./2147483648.);
}
static FORCEINLINE double RadioWrap(double p)
{
    return p-FMath::FloorToDouble(p);
}
// sin(2*pi*p) for p in [0,1), parabolic approximation
static FORCEINLINE double RadioSin(double p)
{
    const double t=2.*p-1.;
    double y=4.*t*(1.-FMath::Abs(t));
    y=.225*(y*FMath::Abs(y)-y)+y;
    return -y;
}
// Band-limited sawtooth (polyBLEP)
static FORCEINLINE double RadioSaw(double p,double inc)
{
    double v=2.*p-1.;
    if(p<inc){ const double t=p/inc; v-=t+t-t*t-1.; }
    else if(p>1.-inc){ const double t=(p-1.)/inc; v-=t*t+t+t+1.; }
    return v;
}
static double RadioMidiHz(int32 Midi)
{
    return 440.*FMath::Pow(2.,(Midi-69)/12.);
}
static int32 RadioFold(int32 PitchClass,int32 Low)
{
    return Low+(((PitchClass-Low)%12)+12)%12;
}
static void RadioTrigger(FRadioVoice& v,int32 Midi,double Peak,double Decay,int32 DelaySamples)
{
    v.PendInc=RadioMidiHz(Midi)/RadioSR;
    v.PendPeak=Peak;
    v.PendDecay=Decay;
    v.Delay=DelaySamples+1;
}
static FORCEINLINE void RadioStepVoice(FRadioVoice& v)
{
    if(v.Delay>0 && --v.Delay==0){
        v.Inc=v.PendInc;
        v.Decay=v.PendDecay;
        v.Atk=96;
        v.AtkStep=(v.PendPeak-v.Amp)/96.;
    }
    if(v.Atk>0){ v.Amp+=v.AtkStep; --v.Atk; }
    else{
        v.Amp*=v.Decay;
        if(v.Amp<1e-6) v.Amp=0;
    }
    v.Phase+=v.Inc;
    if(v.Phase>=1.) v.Phase-=1.;
}

// ---------------------------------------------------------------------------------------
// Sequencer
// ---------------------------------------------------------------------------------------
static const char* RadioSection(const FRadioTune& T,const FRadioSeq& S,bool bChords)
{
    if(T.Form[S.FormPos]=='B') return bChords?T.BChords:T.B;
    return bChords?T.AChords:T.A;
}

static bool RadioParseNote(const FRadioTune& T,const char*& p,int32& Midi,int32& Dur)
{
    while(*p==' ' || *p=='|') ++p;
    if(!*p) return false;
    int32 acc=0;
    bool bExplicit=false;
    if(*p=='^'){ acc=1; bExplicit=true; ++p; }
    else if(*p=='_'){ acc=-1; bExplicit=true; ++p; }
    else if(*p=='='){ bExplicit=true; ++p; }
    const char c=*p;
    if(c) ++p;
    Midi=-1;
    const bool bLower=c>='a' && c<='g';
    const char up=bLower?(char)(c-32):c;
    if(up>='A' && up<='G'){
        static const int32 Semis[7]={9,11,0,2,4,5,7};
        Midi=(bLower?72:60)+Semis[up-'A']+acc;
        if(!bExplicit){
            for(const char* k=T.Sharps;*k;++k){ if(*k==up){ ++Midi; break; } }
        }
        while(*p=='\''){ Midi+=12; ++p; }
        while(*p==','){ Midi-=12; ++p; }
    }
    Dur=0;
    while(*p>='0' && *p<='9'){ Dur=Dur*10+(*p-'0'); ++p; }
    if(Dur<=0) Dur=1;
    return true;
}

static void RadioParseChord(const char* p,int32 Bar,FRadioSeq& S)
{
    const char* token=p;
    for(int32 i=0;;){
        while(*p==' ') ++p;
        if(!*p) break;
        token=p;
        if(i==Bar) break;
        while(*p && *p!=' ') ++p;
        ++i;
    }
    static const int32 Semis[7]={9,11,0,2,4,5,7};
    const char c=*token;
    if(c<'A' || c>'G') return;
    int32 root=Semis[c-'A'];
    ++token;
    if(*token=='#'){ ++root; ++token; }
    else if(*token=='b'){ --root; ++token; }
    S.Root=(root+12)%12;
    S.bMinor=false;
    S.bSeventh=false;
    for(;*token && *token!=' ';++token){
        if(*token=='m') S.bMinor=true;
        else if(*token=='7') S.bSeventh=true;
    }
}

static FRadioTick RadioSeqTick(const FRadioTune* Tunes,int32 Count,FRadioSeq& S,uint32& Seed,double GapSec)
{
    FRadioTick R;
    if(S.GapUnits>0){
        R.bGap=true;
        if(--S.GapUnits==0){
            S.Tune=(S.Tune+1+(int32)(RadioRand(Seed)%(uint32)(Count-1)))%Count;
            S.FormPos=0;
            S.Cur=nullptr;
        }
        return R;
    }
    const FRadioTune& T=Tunes[S.Tune];
    if(!S.Cur){
        S.Cur=RadioSection(T,S,false);
        S.Unit=0;
        S.NoteLeft=0;
    }
    if(S.NoteLeft<=0){
        int32 midi=-1,dur=1;
        if(!RadioParseNote(T,S.Cur,midi,dur)){
            ++S.FormPos;
            if(!T.Form[S.FormPos]){
                S.FormPos=0;
                S.Cur=nullptr;
                S.GapUnits=FMath::Max(1,FMath::RoundToInt32(GapSec/T.UnitSec));
                R.bGap=true;
                R.bNote=true;
                R.Midi=-1;
                return R;
            }
            S.Cur=RadioSection(T,S,false);
            S.Unit=0;
            if(!RadioParseNote(T,S.Cur,midi,dur)){ midi=-1; dur=1; }
        }
        R.bNote=true;
        R.Midi=midi;
        S.NoteLeft=dur;
    }
    R.UnitInBar=S.Unit%T.UnitsPerBar;
    if(R.UnitInBar==0){
        R.bBar=true;
        RadioParseChord(RadioSection(T,S,true),S.Unit/T.UnitsPerBar,S);
    }
    --S.NoteLeft;
    ++S.Unit;
    return R;
}

// ---------------------------------------------------------------------------------------
// WNCR 1240 AM: fiddle over boom-chuck guitar, squeezed through a narrow AM channel
// ---------------------------------------------------------------------------------------
static void RadioAmTick(FHaulRadioState& St)
{
    FRadioSeq& S=St.AmSeq;
    const FRadioTick R=RadioSeqTick(RadioAmTunes,RadioAmTuneCount,S,St.Seed,1.8);
    const FRadioTune& T=RadioAmTunes[S.Tune];
    S.ToTick+=T.UnitSec*RadioSR;
    FRadioLead& F=St.Fiddle;
    if(R.bNote){
        if(R.Midi>=0){
            F.Target=RadioMidiHz(R.Midi);
            F.EnvTarget=1.;
            F.Env*=.4;      // bow change
            F.Age=0;
        }else F.EnvTarget=0.;
    }
    if(R.bGap) return;
    const int32 u=R.UnitInBar;
    bool bBass=false,bAlt=false,bChuck=false;
    if(T.Style==RadioJig){ bBass=u==0; bAlt=u==3; bChuck=u==2 || u==5; }
    else if(T.Style==RadioWaltz){ bBass=u==0; bChuck=u==2 || u==4; }
    else{ bBass=u==0; bAlt=u==4; bChuck=u==2 || u==6; }
    const int32 bass=RadioFold(S.Root,40);
    if(bBass) RadioTrigger(St.Gtr[0],bass,.9,.99975,0);
    if(bAlt) RadioTrigger(St.Gtr[0],bass+7<=52?bass+7:bass-5,.75,.99975,0);
    if(bChuck){
        const int32 third=S.Root+(S.bMinor?3:4);
        RadioTrigger(St.Gtr[1],RadioFold(third,52),.5,.9992,0);
        RadioTrigger(St.Gtr[2],RadioFold(S.Root+7,52),.5,.9992,250);
        RadioTrigger(St.Gtr[3],RadioFold(S.bSeventh?S.Root+10:S.Root,52),.5,.9992,500);
    }
}

static FORCEINLINE double RadioAmSample(FHaulRadioState& St,const FRadioBlock& B)
{
    St.AmSeq.ToTick-=1.;
    if(St.AmSeq.ToTick<=0.) RadioAmTick(St);

    FRadioLead& F=St.Fiddle;
    F.Freq+=(F.Target-F.Freq)*.02;
    ++F.Age;
    const double depth=.0045*FMath::Clamp((F.Age-3000)/3000.,0.,1.);
    F.Vib+=5.7/RadioSR;
    if(F.Vib>=1.) F.Vib-=1.;
    const double inc=F.Freq*(1.+depth*RadioSin(F.Vib))/RadioSR;
    F.Phase+=inc;
    if(F.Phase>=1.) F.Phase-=1.;
    F.Env+=(F.EnvTarget-F.Env)*.003;
    double x=RadioSaw(F.Phase,inc)*F.Env*.42;

    for(int32 i=0;i<4;i++){
        FRadioVoice& v=St.Gtr[i];
        RadioStepVoice(v);
        if(v.Amp<=0.) continue;
        const double p=v.Phase;
        const double g=v.Amp*(RadioSin(p)+.5*v.Amp*RadioSin(RadioWrap(2.*p))+.25*v.Amp*v.Amp*RadioSin(RadioWrap(3.*p)));
        x+=g*(i==0?.5:.3);
    }

    // slow skywave fading
    St.AmFade+=.07/RadioSR;
    if(St.AmFade>=1.) St.AmFade-=1.;
    x*=B.Fade*(1.-.06*(1.+RadioSin(St.AmFade)));

    const double n=RadioNoise(St.Seed);
    if(RadioNoise(St.Seed)>B.CrackleGate) St.AmCrackle=.25+.5*FMath::Abs(n);
    x+=n*B.Hiss+n*St.AmCrackle;
    St.AmCrackle*=.93;
    if(St.AmCrackle<1e-6) St.AmCrackle=0;

    // narrow channel: about 220 Hz to 2.6 kHz
    St.AmHpZ+=(x-St.AmHpZ)*.056;
    x-=St.AmHpZ;
    St.AmLp1+=(x-St.AmLp1)*.494;
    St.AmLp2+=(St.AmLp1-St.AmLp2)*.494;
    x=St.AmLp2;
    x=x/(1.+.6*FMath::Abs(x));

    St.AmHum+=60./RadioSR;
    if(St.AmHum>=1.) St.AmHum-=1.;
    x+=.016*RadioSin(St.AmHum)+.010*RadioSin(RadioWrap(2.*St.AmHum));
    return x;
}

// ---------------------------------------------------------------------------------------
// WVLY 98.3 FM: slow ballads with bass, electric piano, a singing lead and brushes
// ---------------------------------------------------------------------------------------
static void RadioFmTick(FHaulRadioState& St)
{
    FRadioSeq& S=St.FmSeq;
    const FRadioTick R=RadioSeqTick(RadioFmTunes,RadioFmTuneCount,S,St.Seed,2.6);
    const FRadioTune& T=RadioFmTunes[S.Tune];
    S.ToTick+=T.UnitSec*RadioSR;
    FRadioLead& L=St.Lead;
    if(R.bNote){
        if(R.Midi>=0){
            L.Target=RadioMidiHz(R.Midi);
            L.EnvTarget=1.;
            L.Sus=1.;
            L.Age=0;
        }else L.EnvTarget=0.;
    }
    if(R.bGap) return;
    const int32 u=R.UnitInBar;
    const int32 half=T.UnitsPerBar/2;
    const int32 bass=RadioFold(S.Root,33);
    const int32 third=S.Root+(S.bMinor?3:4);
    if(u==0){
        RadioTrigger(St.Bass,bass,.8,.9999,0);
        RadioTrigger(St.Ep[0],RadioFold(S.Root,55),.5,.99994,0);
        RadioTrigger(St.Ep[1],RadioFold(third,55),.5,.99994,120);
        RadioTrigger(St.Ep[2],RadioFold(S.Root+7,55),.5,.99994,240);
        RadioTrigger(St.Ep[3],S.bSeventh?RadioFold(S.Root+10,55):RadioFold(S.Root,43),.42,.99994,360);
    }else if(u==half){
        RadioTrigger(St.Bass,bass+7,.6,.9999,0);
        RadioTrigger(St.Ep[1],RadioFold(third,55),.3,.99994,0);
        RadioTrigger(St.Ep[2],RadioFold(S.Root+7,55),.3,.99994,140);
    }
    const bool bAccent=T.UnitsPerBar==8?(u==2 || u==6):(u==half);
    if(bAccent){ St.BrushEnv=.75; St.BrushDecay=.9992; }
    else if(St.BrushEnv<.22){ St.BrushEnv=.22; St.BrushDecay=.9996; }
}

static FORCEINLINE double RadioFmSample(FHaulRadioState& St,const FRadioBlock& B)
{
    St.FmSeq.ToTick-=1.;
    if(St.FmSeq.ToTick<=0.) RadioFmTick(St);

    FRadioLead& L=St.Lead;
    L.Freq+=(L.Target-L.Freq)*.004;
    ++L.Age;
    const double depth=.004*FMath::Clamp((L.Age-4000)/5000.,0.,1.);
    L.Vib+=5./RadioSR;
    if(L.Vib>=1.) L.Vib-=1.;
    L.Phase+=L.Freq*(1.+depth*RadioSin(L.Vib))/RadioSR;
    if(L.Phase>=1.) L.Phase-=1.;
    L.Sus+=(.6-L.Sus)*.00008;
    const double target=L.EnvTarget*L.Sus;
    L.Env+=(target-L.Env)*(target>L.Env?.002:.0003);
    const double lp=L.Phase;
    const double lead=L.Env*(RadioSin(lp)+.3*RadioSin(RadioWrap(2.*lp))+.1*RadioSin(RadioWrap(3.*lp)));

    double ep=0;
    for(int32 i=0;i<4;i++){
        FRadioVoice& v=St.Ep[i];
        RadioStepVoice(v);
        if(v.Amp<=0.) continue;
        ep+=v.Amp*RadioSin(RadioWrap(v.Phase+.45*v.Amp*RadioSin(v.Phase)));
    }
    St.Trem+=4.5/RadioSR;
    if(St.Trem>=1.) St.Trem-=1.;
    ep*=1.-.06*(1.+RadioSin(St.Trem));

    RadioStepVoice(St.Bass);
    const double bp=St.Bass.Phase;
    const double bass=St.Bass.Amp*(RadioSin(bp)+.25*RadioSin(RadioWrap(2.*bp)));

    const double n=RadioNoise(St.Seed);
    St.BrushLpA+=(n-St.BrushLpA)*.75;
    St.BrushLpB+=(St.BrushLpA-St.BrushLpB)*.35;
    const double brush=(St.BrushLpA-St.BrushLpB)*St.BrushEnv;
    St.BrushEnv*=St.BrushDecay;
    if(St.BrushEnv<1e-6) St.BrushEnv=0;

    const double dry=lead*.30+ep*.20;
    const double echo=St.Echo[(St.EchoPos-RadioEchoDelay)&(RadioEchoSize-1)];
    St.Echo[St.EchoPos]=(float)(dry+echo*.3);
    St.EchoPos=(St.EchoPos+1)&(RadioEchoSize-1);

    return (bass*.34+dry+echo*.25+brush*.22)*.8*B.Fade+n*B.Hiss;
}

// ---------------------------------------------------------------------------------------
// NOAA 162.475: carrier hiss, a flat formant murmur, and a two-note attention chime.
// The chime deliberately avoids the real 853/960 Hz and 1050 Hz emergency alert tones.
// ---------------------------------------------------------------------------------------
static void RadioWxSyllable(FHaulRadioState& St)
{
    static const double Vowels[8][3]={
        {730,1090,2440},{270,2290,3010},{300,870,2240},{530,1840,2480},
        {570,840,2410},{500,1500,2500},{660,1720,2410},{390,1990,2550}};
    if(St.WxSylsLeft<=0){
        // breath between sentences
        St.WxEnvTarget=0.;
        St.WxSylLeft=6000+(int32)(RadioRand(St.Seed)%7000u);
        St.WxSylsLeft=5+(int32)(RadioRand(St.Seed)%9u);
        St.WxPitch=110.+(double)(RadioRand(St.Seed)%7u);
        return;
    }
    --St.WxSylsLeft;
    const int32 v=(int32)(RadioRand(St.Seed)%8u);
    for(int32 i=0;i<3;i++) St.WxFT[i]=Vowels[v][i];
    St.WxEnvTarget=.7+.3*(double)(RadioRand(St.Seed)%100u)/100.;
    St.WxSylLeft=3000+(int32)(RadioRand(St.Seed)%3400u);
    St.WxEnv*=.55;
    if(RadioRand(St.Seed)%100u<40u){
        St.WxFric=.5;
        St.WxEnv*=.5;
    }
    St.WxPitch*=.991;
}

static FORCEINLINE double RadioWxSample(FHaulRadioState& St,const FRadioBlock& B)
{
    if(--St.WxSylLeft<=0) RadioWxSyllable(St);
    if(--St.WxCtl<=0){
        St.WxCtl=32;
        static const double Bandwidth[3]={90,120,180};
        for(int32 i=0;i<3;i++){
            St.WxF[i]+=(St.WxFT[i]-St.WxF[i])*.06;
            const double r=FMath::Exp(-PI*Bandwidth[i]/RadioSR);
            const double c=FMath::Cos(2.*PI*St.WxF[i]/RadioSR);
            St.WxR2[i]=r*r;
            St.WxA1[i]=2.*r*c;
            St.WxB0[i]=(1.-r*r)*FMath::Sqrt(FMath::Max(0.,1.-c*c));
        }
    }

    // attention chime
    double tone=0,duckTarget=0;
    if(St.WxAlertPos<0){
        if(--St.WxAlertIn<=0) St.WxAlertPos=0;
    }else{
        duckTarget=1.;
        const int32 q=St.WxAlertPos-4000;   // let the voice duck first
        double hz=0,env=0;
        if(q>=0 && q<9600){ hz=880.; env=FMath::Min3(1.,q/240.,(9600-q)/240.); }
        else if(q>=12000 && q<21600){ hz=660.; env=FMath::Min3(1.,(q-12000)/240.,(21600-q)/240.); }
        if(hz>0.){
            St.WxTonePhase+=hz/RadioSR;
            if(St.WxTonePhase>=1.) St.WxTonePhase-=1.;
            tone=.32*env*RadioSin(St.WxTonePhase);
        }
        if(++St.WxAlertPos>30000){
            St.WxAlertPos=-1;
            St.WxAlertIn=(int32)((50u+RadioRand(St.Seed)%35u)*24000u);
        }
    }
    St.WxDuck+=(duckTarget-St.WxDuck)*.0008;

    const double n=RadioNoise(St.Seed);
    St.WxEnv+=(St.WxEnvTarget-St.WxEnv)*.0025;
    const double inc=St.WxPitch/RadioSR;
    St.WxPhase+=inc;
    if(St.WxPhase>=1.) St.WxPhase-=1.;
    const double src=RadioSaw(St.WxPhase,inc)*St.WxEnv+n*1e-7;
    static const double Mix[3]={1.,.7,.35};
    double voice=0;
    for(int32 i=0;i<3;i++){
        const double y=St.WxB0[i]*src+St.WxA1[i]*St.WxY1[i]-St.WxR2[i]*St.WxY2[i];
        St.WxY2[i]=St.WxY1[i];
        St.WxY1[i]=y;
        voice+=y*Mix[i];
    }
    voice*=2.2;
    const double fric=(n-St.WxPrevNoise)*.5*St.WxFric;
    St.WxPrevNoise=n;
    St.WxFric*=.9988;
    if(St.WxFric<1e-6) St.WxFric=0;

    double x=(voice+fric*.25)*(1.-St.WxDuck)+tone;
    St.WxHpZ+=(x-St.WxHpZ)*.0755;
    x-=St.WxHpZ;
    St.WxLp+=(x-St.WxLp)*.544;
    x=St.WxLp;
    x=x/(1.+.5*FMath::Abs(x));
    St.WxHissZ+=(n-St.WxHissZ)*.6;
    return x*B.Fade+St.WxHissZ*B.Hiss;
}

// ---------------------------------------------------------------------------------------
// AHaulDriver
// ---------------------------------------------------------------------------------------
void AHaulDriver::MakeRadio()
{
    if(!RadioState.IsValid()){
        RadioState=MakeShared<FHaulRadioState>();
        FHaulRadioState& St=*RadioState;
        St.Seed^=FPlatformTime::Cycles();
        St.AmSeq.Tune=(int32)(RadioRand(St.Seed)%(uint32)RadioAmTuneCount);
        St.FmSeq.Tune=(int32)(RadioRand(St.Seed)%(uint32)RadioFmTuneCount);
    }
    if(RadioAudio || !RootComponent) return;
    RadioWave=NewObject<USoundWaveProcedural>(this);
    RadioWave->SetSampleRate(24000);
    RadioWave->NumChannels=1;
    RadioWave->Duration=INDEFINITELY_LOOPING_DURATION;
    RadioWave->bLooping=false;
    RadioAudio=NewObject<UAudioComponent>(this,TEXT("CabRadio"));
    RadioAudio->bAutoActivate=false;
    RadioAudio->bAutoDestroy=false;
    RadioAudio->bAllowSpatialization=false;
    RadioAudio->SetupAttachment(RootComponent);
    RadioAudio->RegisterComponent();
    RadioAudio->SetSound(RadioWave);
    UpdateRadio(0);
    UWorld* world=GetWorld();
    if(GEngine && GEngine->UseSound() && world && world->GetAudioDeviceRaw()) RadioAudio->Play();
}

void AHaulDriver::UpdateRadio(double dt)
{
    if(!RadioWave || !RadioState.IsValid()) return;
    FHaulRadioState& St=*RadioState;

    if(Career.Radio!=St.Wanted){
        St.Wanted=Career.Radio;
        if(St.Wanted!=ERadioStation::Off){
            St.Playing=St.Wanted;
            St.TuneLeft=RadioTuneSamples;
        }
    }
    const bool onBridge=OnCutoffBridge(Rear) || (FMath::Abs(Rear.Y+2*Radius)<=460 && Rear.X>68200 && Rear.X<73200);
    St.Bridge+=((onBridge?1.:0.)-St.Bridge)*FMath::Clamp(dt*3.,0.,1.);

    const int32 count=FMath::Min((RadioBufferBytes-RadioWave->GetAvailableAudioByteCount())/2,RadioMaxBlock);
    if(count<128) return;

    static const double VolumeSteps[MaxRadioVolume+1]={0.,.30,.50,.74,1.};
    const bool silent=St.Wanted==ERadioStation::Off || St.Playing==ERadioStation::Off || Testing || ShowHelp;
    const double gainTarget=silent?0.:RadioMasterGain*VolumeSteps[FMath::Clamp(Career.RadioVolume,0,MaxRadioVolume)]*(Outside?.45:1.);
    const double muffleTarget=Outside?.19:1.;

    if(gainTarget<=0. && St.Gain<1e-5){
        // Nothing audible: feed silence and leave the programme where it was.
        St.Gain=0;
        St.MuffleZ=0;
        FMemory::Memzero(St.Pcm,count*sizeof(int16));
        RadioWave->QueueAudio(reinterpret_cast<uint8*>(St.Pcm),count*2);
        return;
    }

    const bool rain=Career.Weather==EWeatherType::Rain;
    const ERadioStation station=St.Playing;
    FRadioBlock B;
    if(station==ERadioStation::NorthCountryAM){
        B.Hiss=.02+(rain?.035:0.)+.06*St.Bridge;
        B.CrackleGate=1.-(rain?1.5e-3:3.3e-4)-2.e-3*St.Bridge;
        B.Fade=1.-.4*St.Bridge;
    }else if(station==ERadioStation::ValleyClassics){
        B.Hiss=.003+.03*St.Bridge;
        B.Fade=1.-.15*St.Bridge;
    }else{
        B.Hiss=.07+.03*St.Bridge;
        B.Fade=1.-.15*St.Bridge;
    }

    for(int32 i=0;i<count;i++){
        double s;
        if(station==ERadioStation::NorthCountryAM) s=RadioAmSample(St,B);
        else if(station==ERadioStation::ValleyClassics) s=RadioFmSample(St,B);
        else s=RadioWxSample(St,B);

        double tuneTarget=0;
        if(St.TuneLeft>0){
            --St.TuneLeft;
            tuneTarget=St.TuneLeft>3000?1.:St.TuneLeft/3000.;
        }
        St.TuneMix+=(tuneTarget-St.TuneMix)*.01;
        if(St.TuneMix>1e-4){
            St.StaticZ+=(RadioNoise(St.Seed)-St.StaticZ)*.5;
            St.WhistlePhase+=(400.+2100.*St.TuneLeft/(double)RadioTuneSamples)/RadioSR;
            if(St.WhistlePhase>=1.) St.WhistlePhase-=1.;
            const double burst=St.StaticZ*.55+.1*RadioSin(St.WhistlePhase);
            s=s*(1.-St.TuneMix)+burst*St.TuneMix;
        }

        St.Muffle+=(muffleTarget-St.Muffle)*.0008;
        St.MuffleZ+=(s-St.MuffleZ)*St.Muffle;
        St.Gain+=(gainTarget-St.Gain)*.0012;
        St.Pcm[i]=(int16)(FMath::Clamp(St.MuffleZ*St.Gain,-.5,.5)*32767.);
    }
    RadioWave->QueueAudio(reinterpret_cast<uint8*>(St.Pcm),count*2);
}

FString AHaulDriver::RadioNowPlaying() const
{
    FString line;
    switch(Career.Radio){
    case ERadioStation::NorthCountryAM:
        line=RadioAmTunes[RadioState.IsValid()?FMath::Clamp(RadioState->AmSeq.Tune,0,RadioAmTuneCount-1):0].Title;
        break;
    case ERadioStation::ValleyClassics:
        line=RadioFmTunes[RadioState.IsValid()?FMath::Clamp(RadioState->FmSeq.Tune,0,RadioFmTuneCount-1):0].Title;
        break;
    case ERadioStation::WeatherBand:
    {
        double h=FMath::Fmod(Career.TimeOfDayHours,24.);
        if(h<0) h+=24.;
        const int32 part=h<5.?4:(h<8.?0:(h<12.?1:(h<17.?2:(h<20.?3:4))));   // dawn, morning, afternoon, evening, night
        static const TCHAR* Clear[5]={
            TEXT("CLEAR / COLD START / SUN GLARE EAST"),
            TEXT("CLEAR / CRISP AUTUMN MORNING"),
            TEXT("CLEAR / COOL AUTUMN AFTERNOON"),
            TEXT("CLEAR / COOL EVENING / EARLY DUSK"),
            TEXT("CLEAR / COLD NIGHT / PATCHY FROST")};
        static const TCHAR* Fog[5]={
            TEXT("DAWN VALLEY FOG / USE LOW BEAMS"),
            TEXT("DENSE RIVER FOG / USE LOW BEAMS"),
            TEXT("PATCHY FOG LINGERS / USE LOW BEAMS"),
            TEXT("EVENING FOG BUILDING / USE LOW BEAMS"),
            TEXT("DENSE NIGHT FOG / SLOW ON THE BRIDGES")};
        static const TCHAR* Rain[5]={
            TEXT("RAIN AT DAWN / WET ROADS / GO EASY"),
            TEXT("RAIN / WET ROADS / ALLOW ROOM TO STOP"),
            TEXT("RAIN / WET ROADS / ALLOW ROOM TO STOP"),
            TEXT("EVENING RAIN / WET ROADS / LOW BEAMS"),
            TEXT("RAIN OVERNIGHT / SLICK ON THE GRADES")};
        line=Career.Weather==EWeatherType::Rain?Rain[part]:(Career.Weather==EWeatherType::Fog?Fog[part]:Clear[part]);
        break;
    }
    default:
        break;
    }
    return line.Left(40);
}
