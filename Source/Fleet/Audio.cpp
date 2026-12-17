#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Camera/CameraTypes.h"

namespace FleetSound {
constexpr int Hz=48000;
constexpr float Dt=1.f/Hz;
struct Filter {
 float v=0;
 float lp(float x,float k){return v+=k*(x-v);}
};
struct Osc {
 float p=0;
 float tick(float f){p+=f*Dt;p-=floorf(p);return p;}
};
inline float tone(float phase){return sinf(6.2831853f*phase);}
inline float gate(float t,float end){
 return FMath::Clamp(t*80.f,0.f,1.f)*FMath::Clamp((end-t)*16.f,0.f,1.f);
}
struct Inputs {
 float portLoad=0,starboardLoad=0,drive=0,storm=0,fire=0,water=0,alarm=0,pump=0,sink=0;
 float cabin=0,door=0,doorGain=1;
 float slap=0,other=0,pan=0,otherDrive=0,shore=0;
};
struct Side {
 uint32 seed=1;
 float noise(){
  seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
  return float(int32(seed))*(1.f/2147483648.f);
 }
 Filter outside;
 Filter swell,spray,foam,seaBass,wind,air,gale,drip,ember,fireLow,fireHigh,bed,squall;
 Osc drop,crack;
 float rainLife=0,rainHz=0,pop=0,popHz=0;
 float render(const Inputs& a,float t,float gust,float wash,float rain){
  float n=noise(),b=noise();
  float low=seaBass.lp(n,.006f);
  float surge=swell.lp(n,.049f)-low;
  float hiss=spray.lp(n,.48f)-foam.lp(n,.10f);
  float surf=(.43f*surge+.11f*hiss)*wash*(.54f+a.shore*.66f+.56f*a.storm);
  surf+=low*.49f+(surge*.51f+hiss*.16f)*(a.drive*.73f+a.slap);
  float breeze=wind.lp(b,.026f)-air.lp(b,.0038f);
  float roar=gale.lp(b,.099f)-wind.v;
  float windLevel=.11f+a.drive*.17f+a.storm*.68f;
  float out=surf*.23f+gust*windLevel*(breeze*.77f+roar*.16f);
  // Individual drops over a filtered, continuous bed of rain.
  if(noise()> .99905f){rainLife=.05f+.10f*fabsf(b);rainHz=790+2820*fabsf(n);}
  rainLife*=.9963f;
  out+=rain*(.094f*(drip.lp(b,.74f)-bed.lp(b,.16f))+
             rainLife*tone(drop.tick(rainHz*(1+rainLife*1.6f))));
  out=FMath::Lerp(out,.24f*outside.lp(out,.095f),a.cabin);
  float grit=noise();
  if(noise()>.99961f){pop=.07f+fabsf(n)*.21f;popHz=390+fabsf(grit)*2140;}
  pop*=.994f;
  float rumble=fireLow.lp(grit,.018f);
  out+=a.fire*(rumble*.83f+.16f*(fireHigh.lp(grit,.27f)-rumble)+
    pop*(.67f*grit+.8f*tone(crack.tick(popHz))));
  out+=a.water*.18f*low+a.pump*(.31f*ember.lp(n,.045f)+.088f*grit);
  return out;
 }
};
// Headerless stereo PCM, 48 kHz, little-endian. Each loop has a baked crossfade.
struct FieldLoop {
 TArray<int16> Samples;
 double position=0;
 void load(const TCHAR* name){
  TArray<uint8> data;
  FString path=FPaths::ProjectContentDir()/TEXT("FieldAudio")/(FString(name)+TEXT(".pcm"));
  if(!FFileHelper::LoadFileToArray(data,*path)||data.Num()<8||data.Num()%4){
   UE_LOG(LogTemp,Error,TEXT("FieldAudio missing or invalid: %s"),*path);return;
  }
  Samples.SetNumUninitialized(data.Num()/2);
  FMemory::Memcpy(Samples.GetData(),data.GetData(),data.Num());
  UE_LOG(LogTemp,Display,TEXT("FieldAudio %s: %d frames"),name,Samples.Num()/2);
 }
 float read(double at,int channel)const{
  if(Samples.IsEmpty())return 0;
  int i=int(at),next=(i+1==Samples.Num()/2)?0:i+1;
  return FMath::Lerp(float(Samples[2*i+channel]),float(Samples[2*next+channel]),float(at-i))*(1.f/32768.f);
 }
 void step(double& at,float scale)const{
  at+=scale;
  if(at>=Samples.Num()/2)at=Samples.IsEmpty()?0:at-Samples.Num()/2;
 }
 void tick(float scale){step(position,scale);}
};
struct Motor {
 Osc shaft;
 Filter jitter,intake,exhaust;
 float render(float power,float noise){
  float rpm=12.3f+power*26.6f;
  float p=shaft.tick(rpm*(1+.064f*jitter.lp(noise,.002f)));
  float f=p*3+.031f*tone(p);
  float pulse=.5f+.5f*tone(f);
  float exhaustPulse=pulse*pulse*pulse;
  float rasp=exhaust.lp(noise,.16f)-intake.lp(noise,.027f);
  float engine=tone(f)+.53f*tone(f*2+.13f)+.32f*tone(2*p)+.19f*tone(f*4)+.11f*tone(f*7);
  return (.048f+.047f*power)*engine+(.23f+.29f*power)*rasp*(.16f+.84f*exhaustPulse);
 }
};
} // FleetSound

struct FVegaAudio {
 FleetSound::Inputs smooth;
 FleetSound::FieldLoop splashBank,hullBank;
 static constexpr int HullFrames=96000;
 int impactTake[int(EImpactTone::Count)]={};
 static constexpr int SplashFrames=115200;
 struct SpatialVoice {
  FVector point;
  int clip=0,frame=0;
  bool hull=false,ownShip=false;
  FVector local=FVector::ZeroVector;
  TWeakObjectPtr<ABoat> vessel;
  float gain=0,pan=0,filter=0;
  float level=0,balance=0,cutoff=0;
  FleetSound::Filter wall[2];
 };
 TArray<SpatialVoice> spatial;
 int nextSplash=0;
 void addSplash(FVector point,float age){
  if(age>=2.4f||splashBank.Samples.Num()!=SplashFrames*6)return;
  if(spatial.Num()>=12)spatial.RemoveAt(0);
  auto& v=spatial.AddDefaulted_GetRef();
  v.point=point;v.clip=nextSplash*SplashFrames;
  nextSplash=(nextSplash+1)%3;
  v.frame=int(FMath::Max(0.f,age)*FleetSound::Hz);
 }
 void addHull(EImpactTone tone,FVector point,float age,ABoat* vessel=nullptr,bool ownShip=false,FVector local=FVector::ZeroVector){
  if(age>=2.f||hullBank.Samples.Num()!=HullFrames*6*int(EImpactTone::Count))return;
  if(spatial.Num()>=16)spatial.RemoveAt(0);
  auto& v=spatial.AddDefaulted_GetRef();
  const int zone=int(tone);
  v.hull=true;v.ownShip=ownShip;v.vessel=vessel;v.local=local;
  v.point=point;v.clip=(zone*3+impactTake[zone])*HullFrames;
  impactTake[zone]=(impactTake[zone]+1)%3;
  v.frame=age<.15f?0:int(age*FleetSound::Hz);
 }
 void listen(const FMinimalViewInfo& camera,float cabin){
  const FVector right=FRotationMatrix(camera.Rotation).GetUnitAxis(EAxis::Y);
  for(auto& v:spatial){
   if(auto* ship=v.vessel.Get())v.point=ship->Hull->GetComponentTransform().TransformPosition(v.local);
   const FVector delta=v.point-camera.Location;
   const float meters=delta.Size()*.01f;
   const float nearGain=1.f/FMath::Sqrt(1.f+FMath::Square(meters/23.f));
   v.level=1.48f*nearGain*(1.f-.65f*cabin);
   if(v.hull)v.level=1.38f*nearGain*(1.f-(v.ownShip?.16f:.62f)*cabin);
   v.balance=delta.GetSafeNormal().Dot(right)*.66f;
   v.cutoff=(.13f+.79f*nearGain)*(1.f-(v.ownShip?.69f:.84f)*cabin);
   if(v.filter==0){v.filter=v.cutoff;v.pan=v.balance;v.gain=v.level;}
  }
 }
 void spatialFrame(float* stereo){
  for(int i=spatial.Num()-1;i>=0;--i){
   auto& v=spatial[i];
   v.gain+=.0012f*(v.level-v.gain);
   v.pan+=.0012f*(v.balance-v.pan);
   v.filter+=.0012f*(v.cutoff-v.filter);
   for(int c=0;c<2;++c){
    const float raw=(v.hull?hullBank:splashBank).Samples[2*(v.clip+v.frame)+c]*(1.f/32768.f);
    stereo[c]+=v.wall[c].lp(raw,v.filter)*v.gain*(1+(c?v.pan:-v.pan));
   }
   if(++v.frame>=(v.hull?HullFrames:SplashFrames))spatial.RemoveAtSwap(i,1,EAllowShrinking::No);
  }
 }
 FleetSound::FieldLoop steps;
 static constexpr int StepFrames=28800,Variations=6;
 struct FootVoice {int start=0;float at=StepFrames,rate=1,gain=0,pan=0;};
 FootVoice feet[4];
 int nextFoot=0,lastTake=-1;
 FRandomStream gait{9137};
 void step(EStepFloor floor,bool quick,bool left){
  int take=gait.RandRange(0,Variations-1);
  if(take==lastTake)take=(take+1)%Variations;
  lastTake=take;
  const int offset=(int(floor)*Variations+take)*StepFrames;
  if(steps.Samples.Num()/2<offset+StepFrames)return;
  auto& v=feet[nextFoot++%4];
  v.start=offset;v.at=0;
  v.pan=left?-.13f:.13f;
  v.rate=gait.FRandRange(.955f,1.045f)*(quick?1.09f:1.f);
  const bool cabin=floor==EStepFloor::Liner||floor==EStepFloor::CabinWood;
  v.gain=gait.FRandRange(.92f,1.06f)*(quick?1.16f:1.f)*(cabin?.395f:.71f);
 }
 FleetSound::FieldLoop track,latch,stop,seal;
 FleetSound::Filter engineWall[2],seaWall[2];
 double latchAt=48000,stopAt=48000,sealAt=48000;
 float previousDoor=0,rollGain=0,catchGain=1;
 void doorMotion(float progress){
  if(progress>0&&previousDoor==0){latchAt=0;catchGain=1.5f;}
  if(progress<1&&previousDoor==1){latchAt=0;catchGain=.64f;}
  if(progress>=1&&previousDoor<1)stopAt=0;
  if(progress<=0&&previousDoor>0)sealAt=0;
  previousDoor=progress;
 }
 FleetSound::FieldLoop report[3];
 struct Voice {int id=0;double at=0,rate=1;float gain=0,pan=0;};
 TArray<Voice> voices;
 float lastLocal=-10,lastOther=-10;
 int sequence=0;
 void play(int id,float gain,float pan){
  if(voices.Num()>=16)voices.RemoveAt(0);
  voices.Add(Voice{FMath::Clamp(id,0,2),0.,1.+.014*((sequence++%5)-2),gain,pan});
 }
 FleetSound::Motor own,nearby;
 FleetSound::FieldLoop ferry,boat,pacific,wharf,gulls;
 double distant=0,rightDiesel=0,rightBoat=0;
 bool port=false;
 FleetSound::Filter distantLow;
 FleetSound::Side sides[2];
 FleetSound::Osc bell,whine,pump,metal;
 FleetSound::Filter boom;
 int clock=0;
 float alertTime=99,thunderTime=99;
 bool warning=false,storming=false;
 int64 queued=0;
 FVegaAudio(){sides[0].seed=327191;sides[1].seed=9421881;
  for(int n=0;n<3;n++)report[n].load(*FString::Printf(TEXT("Corsair%d"),n));
  hullBank.load(TEXT("HullSounds"));
  splashBank.load(TEXT("Splash"));
  steps.load(TEXT("Steps"));
  track.load(TEXT("DoorTrack"));latch.load(TEXT("Latch"));
  stop.load(TEXT("DoorStop"));seal.load(TEXT("DoorSeal"));
  ferry.load(TEXT("Ferry"));boat.load(TEXT("Boat"));pacific.load(TEXT("Pacific"));wharf.load(TEXT("Wharf"));
  distant=boat.Samples.Num()*.31;
 }
 void render(int16* output,int frames,FleetSound::Inputs target){
  using namespace FleetSound;
  doorMotion(target.door);
  if(target.alarm&&!warning)alertTime=0;
  warning=target.alarm>0;
  if(target.storm>.78f&&(!storming||thunderTime>17)){thunderTime=0;storming=true;}
  if(target.storm<.5f)storming=false;
  for(int j=0;j<frames;j++){
   auto& a=smooth;
   auto follow=[](float& v,float x,float k=.00035f){v+=k*(x-v);};
   follow(a.portLoad,target.portLoad,.00014f);follow(a.starboardLoad,target.starboardLoad,.00014f);
   follow(a.cabin,target.cabin,.00032f);
   follow(a.doorGain,target.doorGain);
   follow(a.door,target.door,.0008f);
   const float travel=4*a.door*(1-a.door);
   follow(rollGain,target.door>0&&target.door<1?.22f+.78f*travel:0.f,.0014f);
   track.tick(.60f+.56f*travel);
   follow(a.drive,target.drive,.00014f);follow(a.storm,target.storm);
   follow(a.fire,target.fire);follow(a.water,target.water);follow(a.pump,target.pump);
   follow(a.sink,target.sink);follow(a.slap,target.slap,.00025f);
   follow(a.other,target.other);follow(a.pan,target.pan);follow(a.otherDrive,target.otherDrive);
   follow(a.shore,target.shore);follow(a.alarm,target.alarm);
   float t=clock*Dt;clock=(clock+1)%(Hz*1000);
   if(warning){alertTime+=Dt;if(alertTime>=5.25f)alertTime-=5.25f;}
   if(thunderTime<90)thunderTime+=Dt;
   float gust=.83f+.23f*tone(t*.117f)+.12f*tone(t*.32f+.3f)+.06f*tone(t*1.3f);
   float rain=FMath::SmoothStep(.25f,.93f,a.storm);
   float deck=FMath::Max(0.f,1-3*a.sink);
   const float portRPM=.72f*a.portLoad+.28f*a.drive;
   const float starRPM=.72f*a.starboardLoad+.28f*a.drive;
   const float portMix=FMath::SmoothStep(.04f,.93f,portRPM),starMix=FMath::SmoothStep(.04f,.93f,starRPM);
   float mot=ferry.Samples.IsEmpty()?own.render(.5f*(portRPM+starRPM),sides[0].noise())*deck:0;
   float farSample=boat.Samples.IsEmpty()?nearby.render(a.otherDrive,sides[1].noise()):boat.read(distant,0);
   float far=distantLow.lp(farSample,.12f)*a.other*.67f;
   ferry.tick(.86f+.36f*portRPM);ferry.step(rightDiesel,.86f+.36f*starRPM);
   boat.tick(.73f+.44f*portRPM);boat.step(rightBoat,.73f+.44f*starRPM);
   boat.step(distant,.77f+.37f*a.otherDrive);
   wharf.tick(.94f+.07f*a.storm);
   pacific.tick(.95f+.09f*a.storm);
   float cycle=alertTime;
   float chime=gate(cycle,.26f)+gate(cycle-.38f,.28f);
   float phase=bell.tick(596+7*tone(4*t));
   float alert=a.alarm*chime*(.089f*tone(phase)+.026f*tone(phase*2));
   float machinery=a.pump*.038f*tone(pump.tick(146+6*tone(t*2.7f)));
   float cable=.006f*a.storm*gust*tone(whine.tick(332+gust*47+tone(t*.53f)*24));
   float deep=boom.lp(sides[1].noise(),.009f);
   float roll=thunderTime<6?gate(thunderTime,5.5f)*expf(-.66f*thunderTime):0;
   float groan=tone(metal.tick(108-48*a.sink+tone(t*3)*2));
   float loss=gate(a.sink,.94f)*FMath::Min(1.f,a.sink*7);
   float events=(deep*3.4f+.053f*groan)*roll+loss*(deep*2+.051f*groan);
   float call=0;
   if(port&&!gulls.Samples.IsEmpty()){
    float seconds=fmodf(t,22.f)-2;
    if(seconds>0&&seconds*Hz<gulls.Samples.Num()/2)call=.205f*gulls.read(seconds*Hz,0);
   }
   float spray[2]={};spatialFrame(spray);
   float foot[2]={};
   for(auto& v:feet){
    if(v.at>=StepFrames-1)continue;
    for(int c=0;c<2;c++)foot[c]+=steps.read(v.start+double(v.at),c)*v.gain*(1+(c?v.pan:-v.pan));
    v.at+=v.rate;
   }
   float reports[2]={};
   for(int n=voices.Num()-1;n>=0;--n){
    auto& voice=voices[n];const auto& clip=report[voice.id];
    if(voice.at>=clip.Samples.Num()/2){voices.RemoveAtSwap(n,1,EAllowShrinking::No);continue;}
    reports[0]+=clip.read(voice.at,0)*voice.gain*(1-voice.pan*.66f);
    reports[1]+=clip.read(voice.at,1)*voice.gain*(1+voice.pan*.66f);
    voice.at+=voice.rate;
   }
   float common=alert+machinery+events;
   auto transient=[](const FieldLoop& clip,double at,int c){
    return at<clip.Samples.Num()/2?clip.read(at,c):0.f;
   };
   for(int c=0;c<2;c++){
    float s=c?1.f:-1.f;
    float wave=.5f+.5f*tone(.215f*t+s*.052f+.12f*tone(.084f*t));
    float wash=.24f+.76f*wave*wave+.15f*tone(.39f*t+s*.17f);
    const float l=c?.21f:.79f,r=1.f-l;
    float diesel=l*ferry.read(ferry.position,c)*(.34f+.15f*portRPM-.25f*portMix)
                +r*ferry.read(rightDiesel,c)*(.34f+.15f*starRPM-.25f*starMix);
    float underWay=l*boat.read(boat.position,c)*(.06f+.66f*portMix)+r*boat.read(rightBoat,c)*(.06f+.66f*starMix);
    float water=wharf.read(wharf.position,c)*(.53f+.36f*a.slap+.13f*a.drive);
    float beach=pacific.read(pacific.position,c)*(.17f+.31f*a.shore+.25f*a.storm);
    const float motors=(diesel+underWay)*deck+mot+far*(1+s*a.pan*.81f);
    const float sea=water+beach+call+cable;
    const float recordings=FMath::Lerp(motors,.38f*engineWall[c].lp(motors,.07f),a.cabin)
                          +FMath::Lerp(sea,.24f*seaWall[c].lp(sea,.095f),a.cabin);
    const float doors=a.doorGain*(track.read(track.position,c)*rollGain*1.95f+
        catchGain*transient(latch,latchAt,c)+1.4f*transient(stop,stopAt,c)+transient(seal,sealAt,c));
    float v=spray[c]+foot[c]+doors+reports[c]+common+recordings+sides[c].render(a,t,gust,wash,rain);
    output[2*j+c]=int16(FMath::Clamp(30600.f*v/(1.f+.73f*fabsf(v)),-32760.f,32760.f));
   }
   latchAt+=1;stopAt+=1;sealAt+=1;
  }
 }
};

// Identical source positions for the exposed and enclosed reference passes.
static void DoorSoundCheck(){
 constexpr int Block=480;
 TArray<int16> pcm;
 for(int pass=0;pass<3;pass++){
  FVegaAudio mix;
  const int blocks=pass==0?1000:350;
  pcm.SetNumUninitialized(blocks*2*Block);
  for(int i=0;i<blocks;i++){
   FleetSound::Inputs p;
   p.drive=p.portLoad=p.starboardLoad=.47f;
   p.shore=.52f;p.storm=.24f;
   if(pass==0){
    const float t=.01f*i;
    p.door=FMath::Clamp((t-.97f)*1.55f,0.f,1.f)-FMath::Clamp((t-4.97f)*1.55f,0.f,1.f);
    p.cabin=t>2.7f?1-FMath::SmoothStep(0.f,1.f,p.door):0.f;
    p.doorGain=.88f;
   }else p.cabin=pass==2?1.f:0.f;
   mix.render(pcm.GetData()+i*2*Block,Block,p);
  }
  FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(pcm.GetData()),pcm.Num()*2),
   *(FPaths::ProjectSavedDir()/FString::Printf(TEXT("DoorCheck%d.pcm"),pass)));
 }
}

// Render a short isolated audition with the exact same mixer as live gameplay.
static void SoundCheck(){
 FVegaAudio mix;
 TArray<int16> pcm;
 constexpr int Block=480,Seconds=27;
 pcm.SetNumUninitialized(FleetSound::Hz*Seconds*2);
 for(int i=0;i<100*Seconds;i++){
  float t=i*.01f;
  FleetSound::Inputs p;
  p.drive=FMath::SmoothStep(2.f,6.f,t)*(1-FMath::SmoothStep(10.f,14.f,t));
  p.storm=FMath::SmoothStep(7.f,11.f,t)*(1-FMath::SmoothStep(12.f,16.f,t));
  p.shore=1-FMath::SmoothStep(0.f,8.f,t);
  p.other=FleetSound::gate(t-5,4)*.53f;
  p.portLoad=p.starboardLoad=p.drive;
  p.otherDrive=.8f;p.pan=FMath::Clamp((t-7)*.5f,-1.f,1.f);
  if(i==1510){mix.addHull(EImpactTone::Side,FVector(900,0,0),0);FMinimalViewInfo view;mix.listen(view,0);}
  p.fire=t>15.1f&&t<19.5f?.9f:0;
  p.alarm=p.fire>0;
  p.pump=t>=19.5f&&t<24.5f;
  p.sink=FMath::SmoothStep(24.f,26.8f,t);
  if(i==65||i==340||i==645)mix.play(i==65?0:i==340?1:2,.98f,0);
  if(i==475)mix.play(2,.38f,.8f);
  mix.render(pcm.GetData()+2*i*Block,Block,p);
  for(int j=0;j<Block*2;j++){
   auto& v=pcm[i*Block*2+j];
   v=int16(v*FMath::Min(1.f,FMath::Min(t*5,(Seconds-t)*1.5f)));
  }
 }
 bool ok=FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(pcm.GetData()),pcm.Num()*2),*(FPaths::ProjectSavedDir()/TEXT("VegaMix.pcm")));
 UE_LOG(LogTemp,Display,TEXT("SeaAudio preview=%d frames=%d"),int(ok),pcm.Num()/2);
}
void ABoat::PlayHullSound(ABoat* Vessel,const FDeckFlight& Shot,float Age){
 if(!Mixer||Age>=2)return;
 const auto tone=Vessel->ToneAt(Shot.Mark);
 Mixer->addHull(tone,Vessel->WorldMark(Shot),Age,Vessel,Vessel==this,Shot.Mark);
 if(FParse::Param(FCommandLine::Get(),TEXT("HullCheck")))
  UE_LOG(LogTemp,Display,TEXT("HullSound %s zone=%d born=%.3f mark=%s"),Vessel->Model().Asset,int(tone),Shot.Born,*Shot.Mark.ToString());
}
void ABoat::PlayStep(EStepFloor Floor,bool Quick,bool Left){
 if(Mixer)Mixer->step(Floor,Quick,Left);
 if(FParse::Param(FCommandLine::Get(),TEXT("StepCheck")))
  UE_LOG(LogTemp,Display,TEXT("StepCheck t=%.2f surface=%d fast=%d x=%.1f"),GetWorld()->TimeSeconds,int(Floor),int(Quick),DeckPoint.X);
}
// Same take and bearing for all three distances in the listening test.
static void CheckSplashDistance(){
 FVegaAudio test;
 FMinimalViewInfo eye;eye.Location=FVector::ZeroVector;eye.Rotation=FRotator::ZeroRotator;
 TArray<int16> pcm;
 for(int meters:{10,50,150}){
  test.nextSplash=0;
  test.addSplash(FVector(meters*100,0,0),0);
  test.listen(eye,0);
  double energy=0;
  for(int j=0;j<FVegaAudio::SplashFrames;j++){
   float lr[2]={};test.spatialFrame(lr);
   for(float x:lr){
    const float out=.934f*x/(1+.73f*FMath::Abs(x));
    pcm.Add(int16(out*32767));energy+=out*out;
   }
  }
  UE_LOG(LogTemp,Display,TEXT("SplashDistance %d m RMS %.2f dB"),meters,10*FMath::LogX(10.,energy/(2*FVegaAudio::SplashFrames)));
 }
 FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(pcm.GetData()),pcm.Num()*2),
  *(FPaths::ProjectSavedDir()/TEXT("SplashRange.pcm")));
}
static void HullSoundCheck(){
 FVegaAudio test;
 FMinimalViewInfo eye;eye.Location=FVector::ZeroVector;eye.Rotation=FRotator::ZeroRotator;
 TArray<int16> pcm;
 for(int zone=0;zone<int(EImpactTone::Count);zone++){
  test.addHull(EImpactTone(zone),FVector(1000,0,0),0);
  test.listen(eye,0);
  for(int j=0;j<FVegaAudio::HullFrames;j++){
   float lr[2]={};test.spatialFrame(lr);
   for(float x:lr)pcm.Add(int16(30600.f*x/(1.f+.73f*FMath::Abs(x))));
  }
 }
 FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(pcm.GetData()),pcm.Num()*2),
  *(FPaths::ProjectSavedDir()/TEXT("HullCheck.pcm")));
}
void ABoat::MixSound(float T,float Storm,ABoat* Other){
 if(!Mixer){
  Mixer=MakeShared<FVegaAudio>();
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("HullCheck")))HullSoundCheck();
  if(FParse::Param(FCommandLine::Get(),TEXT("SoundCheck")))SoundCheck();
  if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("DoorSoundCheck")))DoorSoundCheck();
  Mixer->port=InPort;
  if(InPort)Mixer->gulls.load(TEXT("Gulls"));
  Stream=NewObject<USoundWaveProcedural>(this);
  Stream->SetSampleRate(FleetSound::Hz);Stream->NumChannels=2;
  Stream->Duration=INDEFINITELY_LOOPING_DURATION;
  Stream->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
  Speakers->SetSound(Stream);
 }
 Speakers->SetVolumeMultiplier(FMath::Clamp(Volume*.01f,0.f,1.f));
 auto& mix=*Mixer;
 constexpr int Packet=960;
 int buffered=Stream->GetAvailableAudioByteCount()/4;
 const bool StepCheck=GetNetMode()==NM_Standalone&&!InPort&&FParse::Param(FCommandLine::Get(),TEXT("StepCheck"));
 const bool SplashCheck=GetNetMode()==NM_Standalone&&!InPort&&FParse::Param(FCommandLine::Get(),TEXT("SplashCheck"));
 if(buffered>=5760&&!StepCheck&&!SplashCheck)return;
 FleetSound::Inputs input;
 input.door=DoorProgress;
 const bool inside=!FreeView&&HP>0&&(BridgeView||InsideCabin());
 input.cabin=inside?1.f-FMath::SmoothStep(0.f,1.f,DoorProgress):0.f;
 input.doorGain=FreeView?.12f:Walking?FMath::Clamp(150.f/(100.f+float(FMath::Abs(DeckPoint.X-DoorX()))),.22f,1.f):BridgeView?.62f:.18f;
 for(auto& burst:Ripples){
  if(burst.Heard)continue;
  burst.Heard=true;
  const float lag=T-burst.Born;
  mix.addSplash(burst.Center,lag<.15f?0.f:lag);
 }
 FMinimalViewInfo listener;
 CalcCamera(0,listener);
 mix.listen(listener,input.cabin);
 input.portLoad=FMath::Abs(PortPower);input.starboardLoad=FMath::Abs(StarboardPower);
 input.drive=FMath::Clamp(FMath::Abs(Speed)/(Model().Knots()*51.444f),0.f,1.f);
 input.storm=Storm;
 input.fire=Heat;input.water=Flood;
 input.pump=HP&&Pumping(T);
 input.alarm=HP&&!input.pump&&(Heat>.05f||Flood>.64f);
 input.sink=SinkProgress(T);
 input.slap=FMath::Clamp(float(-Response.X/360.),0.f,.67f)*(.42f+input.drive);
 input.shore=1-FMath::Clamp(float(Clearance(GetActorLocation(),GetActorForwardVector())/6000),0.f,1.f);
 if(InPort)input.shore=.75f;
 if(Other){
  FVector offset=Other->GetActorLocation()-GetActorLocation();
  float d=offset.Size()/3200.f;
  input.other=(1-Other->SinkProgress(T))/(1+d*d);
  input.otherDrive=FMath::Min(1.f,FMath::Abs(Other->Speed)/(Other->Model().Knots()*51.444f));
  input.pan=offset.GetSafeNormal().Dot(FRotationMatrix(FRotator(0,GetActorRotation().Yaw+Orbit,0)).GetUnitAxis(EAxis::Y));
 }
 if(!InPort&&Flash>mix.lastLocal){
  mix.lastLocal=Flash;
  if(T-Flash<.5f)mix.play(Variant,BridgeView?.72f:.98f,0);
 }
 if(Other&&Other->Flash>mix.lastOther){
  mix.lastOther=Other->Flash;
  if(T-Other->Flash<.5f)mix.play(Other->Variant,.78f/(1+FVector::Dist(GetActorLocation(),Other->GetActorLocation())/12500.f),input.pan);
 }
 if(SplashCheck){
  // Match SprayFilm at 24 fps without depending on an audio output device.
  static TArray<int16> Capture;
  if(Capture.IsEmpty())CheckSplashDistance();
  if(Capture.Num()<6*48000*2){
   const int offset=Capture.AddUninitialized(4000);
   mix.render(Capture.GetData()+offset,2000,input);
   if(Capture.Num()==6*48000*2)
    FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Capture.GetData()),Capture.Num()*2),
     *(FPaths::ProjectSavedDir()/TEXT("SprayMix.pcm")));
  }
  return;
 }
 if(StepCheck){
  // Isolate walking from unrelated combat events in the audition only.
  mix.voices.Reset();
  input.fire=input.alarm=input.other=input.water=0;
  // Capture the route at a fixed 30 Hz, independent of the audio device.
  static TArray<int16> Capture;
  if(Capture.Num()<17*48000*2){
   const int offset=Capture.AddUninitialized(3200);
   mix.render(Capture.GetData()+offset,1600,input);
   if(Capture.Num()==17*48000*2)
    FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(Capture.GetData()),Capture.Num()*2),
     *(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Steps%d.pcm"),Variant)));
  }
  return;
 }
 int16 pcm[Packet*2];
 while(buffered<5760){
  mix.render(pcm,Packet,input);
  Stream->QueueAudio(reinterpret_cast<const uint8*>(pcm),sizeof(pcm));
  buffered+=Packet;mix.queued+=Packet;
 }
 if(!Speakers->IsPlaying())Speakers->Play();
 if(FParse::Param(FCommandLine::Get(),TEXT("SoundCheck"))&&mix.queued>ReportAt){
  UE_LOG(LogTemp,Display,TEXT("SeaAudio played=%d queued=%lld speed=%.1f storm=%.2f"),int(Speakers->IsPlaying()),mix.queued,Speed,Storm);
  ReportAt+=FleetSound::Hz*2;
 }
}
