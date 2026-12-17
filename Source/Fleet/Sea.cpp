#include "Sea.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "EngineUtils.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "GameFramework/GameStateBase.h"
#include "Camera/CameraTypes.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UnrealClient.h"
#include "Engine/Texture2D.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,Fleet,"Fleet");
void ABoat::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps)const{
 Super::GetLifetimeReplicatedProps(OutLifetimeProps);
 #define ADD(P) DOREPLIFETIME(ABoat,P)
 ADD(Variant);ADD(DoorOpen);ADD(PortPower);ADD(StarboardPower);ADD(Turn);ADD(Flood);ADD(Heat);ADD(SunkAt);ADD(PumpReady);ADD(DamageSide);ADD(Scars);ADD(HP);ADD(Slot);ADD(Speed);ADD(RudderRate);ADD(Flash);ADD(FlightA);ADD(FlightB);
 DOREPLIFETIME_CONDITION(ABoat,OwnerPose,COND_OwnerOnly);
 #undef ADD
}
ABoat::ABoat(){
 PrimaryActorTick.bCanEverTick=true;bReplicates=true;bAlwaysRelevant=true;SetReplicateMovement(true);SetNetUpdateFrequency(60);
 RootComponent=CreateDefaultSubobject<USceneComponent>("Pivot");
 Speakers=CreateDefaultSubobject<UAudioComponent>("Ambience");
 Speakers->SetupAttachment(RootComponent);Speakers->bAutoActivate=false;
 Speakers->bAllowSpatialization=false;Speakers->bStopWhenOwnerDestroyed=true;
 Hull=CreateDefaultSubobject<UProceduralMeshComponent>("Vega");Hull->SetupAttachment(RootComponent);
 Steering=CreateDefaultSubobject<UProceduralMeshComponent>("Steering");Steering->SetupAttachment(Hull);
 PortLever=CreateDefaultSubobject<UProceduralMeshComponent>("PortLever");PortLever->SetupAttachment(Hull);
 StarboardLever=CreateDefaultSubobject<UProceduralMeshComponent>("StarboardLever");StarboardLever->SetupAttachment(Hull);
 PortDoor=CreateDefaultSubobject<UProceduralMeshComponent>("PortDoor");PortDoor->SetupAttachment(Hull);
 StarboardDoor=CreateDefaultSubobject<UProceduralMeshComponent>("StarboardDoor");StarboardDoor->SetupAttachment(Hull);
 for(auto* Part:{Steering,PortLever,StarboardLever,PortDoor,StarboardDoor})Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CabinLamp=CreateDefaultSubobject<UPointLightComponent>("CabinLamp");CabinLamp->SetupAttachment(Hull);
 CabinLamp->SetLightColor(FLinearColor(1,.79f,.58f));CabinLamp->SetCastShadows(false);CabinLamp->SetIntensity(145.f);CabinLamp->SetAttenuationRadius(174.f);
 RoundFX=CreateDefaultSubobject<UProceduralMeshComponent>("RoundFX");
 SecondFX=CreateDefaultSubobject<UProceduralMeshComponent>("SecondFX");
 SecondFX->SetupAttachment(RootComponent);SecondFX->SetAbsolute(true,true,true);
 SecondFX->SetCollisionEnabled(ECollisionEnabled::NoCollision);SecondFX->SetVisibility(false);
 RoundFX->SetupAttachment(RootComponent);RoundFX->SetAbsolute(true,true,true);
 RoundFX->SetCollisionEnabled(ECollisionEnabled::NoCollision);RoundFX->SetVisibility(false);
 PulseFX=CreateDefaultSubobject<UProceduralMeshComponent>("PulseFX");
 PulseFX->SetupAttachment(RootComponent);PulseFX->SetAbsolute(true,true,true);PulseFX->SetCastShadow(false);
 PulseLight=CreateDefaultSubobject<UPointLightComponent>("PulseLight");PulseLight->SetupAttachment(Hull);
 PulseLight->SetCastShadows(false);PulseLight->SetIntensity(0);PulseLight->SetAttenuationRadius(530);
 Glow=CreateDefaultSubobject<UPointLightComponent>("Firelight");Glow->SetupAttachment(Hull);
 Glow->SetRelativeLocation(FVector(-329,0,290));Glow->SetLightColor(FLinearColor(1,.17f,.024f));Glow->SetCastShadows(false);Glow->SetIntensity(0);Glow->SetAttenuationRadius(560);
 Plume=CreateDefaultSubobject<UProceduralMeshComponent>("Plume");
 Ocean=CreateDefaultSubobject<UProceduralMeshComponent>("Water");Ocean->SetupAttachment(RootComponent);Ocean->SetAbsolute(true,true,true);Ocean->SetCastShadow(false);
 Sky=CreateDefaultSubobject<UProceduralMeshComponent>("Clouds");
 Drops=CreateDefaultSubobject<UProceduralMeshComponent>("Precipitation");
 Coast=CreateDefaultSubobject<UProceduralMeshComponent>("Archipelago");
 for(auto* M:{Sky,Drops,Coast,Plume}){
  M->SetupAttachment(RootComponent);M->SetAbsolute(true,true,true);M->SetCastShadow(false);
 }
}
ASeaMode::ASeaMode(){DefaultPawnClass=nullptr;HUDClass=ASeaHUD::StaticClass();}
const FVesselSpec& ABoat::Spec(int idx){
 static const FVesselSpec Ships[]={
  {TEXT("Вега"),TEXT("Универсальный катер"),TEXT("Vega"),100,24,385,1,1},
  {TEXT("Стриж"),TEXT("Скоростной катер"),TEXT("Strizh"),70,34,626,1.22f,.86f},
  {TEXT("Норд"),TEXT("Морской буксир"),TEXT("Nord"),140,16,230,.68f,1.04f}
 };
 return Ships[FMath::Clamp(idx,0,2)];
}
FString ASeaMode::InitNewPlayer(APlayerController* P,const FUniqueNetIdRepl& Id,const FString& Options,const FString& Portal){
 FString Result=Super::InitNewPlayer(P,Id,Options,Portal);
 if(Result.IsEmpty())Requests.Add(P,FMath::Clamp(UGameplayStatics::GetIntOption(Options,TEXT("Vessel"),0),0,2));
 return Result;
}
void ASeaMode::RestartPlayer(AController* P){
 if(P->GetPawn())return;
 int S=0;for(TActorIterator<ABoat>I(GetWorld());I;++I)if(I->Slot==0)S=1;
 auto Spawn=[&](int Id){
 auto* B=GetWorld()->SpawnActor<ABoat>(FVector(Id?7500:-7500,0,0),FRotator(0,Id?180:0,0));B->Slot=Id;return B;};
 auto* Ship=Spawn(S);
 int chosen=Requests.FindRef(P);
 Requests.Remove(P);
 P->Possess(Ship);
 if(GetNetMode()==NM_Standalone){
  bool Test=false;
  for(const TCHAR* Flag:{TEXT("WeatherPreview"),TEXT("OceanPreview"),TEXT("ShorePreview"),TEXT("SeaTrial"),TEXT("SoundCheck"),TEXT("FloodTrial")})Test|=FParse::Param(FCommandLine::Get(),Flag);
  const bool Solo=UGameplayStatics::HasOption(OptionsString,TEXT("Solo"));
  Ship->SoloMatch=Solo&&!Test;
  Ship->InPort=!Test&&!Solo&&!UGameplayStatics::HasOption(OptionsString,TEXT("listen"));
  if(Ship->InPort)Ship->SetActorLocationAndRotation(FVector::ZeroVector,FRotator(0,-84,0));
  else{
   ABoat* CPU=Spawn(1);CPU->Bot=true;CPU->Choose((chosen+1)%3);
   if(FParse::Param(FCommandLine::Get(),TEXT("WashTrial")))CPU->SetActorLocation(FVector(29500,-26500,0));
  }
 }
 if(Ship->InPort)GConfig->GetInt(TEXT("SteelTide"),TEXT("Vessel"),chosen,GGameUserSettingsIni);
 Ship->Choose(chosen);
 UE_LOG(LogTemp,Display,TEXT("SteelTide port=%d net=%d"),int(Ship->InPort),int(GetNetMode()));
}
ABoat* ABoat::Rival(){for(TActorIterator<ABoat>I(GetWorld());I;++I)if(*I!=this)return *I;return nullptr;}
bool ABoat::CanReplaySolo(const ABoat* Opponent)const{
 return SoloMatch&&!InPort&&!FreeView&&Opponent&&Opponent->Bot&&(HP<=0||Opponent->HP<=0);
}
bool ABoat::CanShowSoloGuide(const ABoat* Opponent)const{
 return SoloMatch&&!InPort&&!FreeView&&!BridgeView&&!Walking&&!ShowChart&&HP>0&&Opponent&&Opponent->Bot&&Opponent->HP>0;
}
void ABoat::BeginPlay(){
 Super::BeginPlay();
 RebuildVessel();
}
void ABoat::Choose(int Index){
 if(!HasAuthority())return;
 Scars.Reset();Flood=Heat=PumpReady=0;DamageSide=1;SunkAt=-1;
 Variant=FMath::Clamp(Index,0,2);HP=Model().Health;RebuildVessel();ForceNetUpdate();
}
void ABoat::RebuildVessel(){
 TArray<uint8> Bytes;
 FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/FString::Printf(TEXT("Models/%s.bin"),Model().Asset)));
 struct V{FVector3f P,N;int C;};
 TArray<FVector>P,N;TArray<int32>I;TArray<FLinearColor>C;
 const char* Palette[]={"233549","e6e9df","cc4423","162735","57b6ca","efab47","617880","ad8457","c7a576","10161a","bdc9cb","485457","ea5325","0b684e","8d5b39","d4c695","344149","79c0cc","6f4535","895031","105673","153c4c"};
 if(Variant==1){Palette[0]="f1f3ea";Palette[1]="112f44";Palette[2]="10b4a1";}
 if(Variant==2){Palette[0]="1d3841";Palette[1]="f1d799";Palette[2]="d96c23";}
 FLinearColor Paint[UE_ARRAY_COUNT(Palette)];
 for(int c=0;c<UE_ARRAY_COUNT(Palette);++c){
  Paint[c]=FLinearColor(FColor::FromHex(ANSI_TO_TCHAR(Palette[c])));
  Paint[c].A=c/255.f;
 }
 Hull->SetRelativeScale3D(FVector(Model().Scale));
 UE_LOG(LogTemp,Display,TEXT("FleetModel %s slot=%d hp=%d role=%d bytes=%d"),Model().Asset,Slot,HP,int(GetLocalRole()),Bytes.Num());
 TArray<FVector> Window,Normals;TArray<int32> PaneIndices;TArray<FVector2D> UV;
 const FVector Origin=HelmOrigin();
 struct FPartBuffers{
  TArray<FVector> Pos,Norm;TArray<int32> Index;TArray<FLinearColor> Color;TArray<FVector2D> Tex;
 } Moving[5],DoorGlass[2],Screen;
 const FVector Pivots[]={Origin+FVector(0,0,1),Origin+FVector(-8,36,-8),Origin+FVector(-8,42,-8),FVector::ZeroVector,FVector::ZeroVector};
 CabinLamp->SetRelativeLocation(Origin+FVector(-56,0,61));
 for(int j=0;j<int(Bytes.Num()/sizeof(V));j++){
 V A;FMemory::Memcpy(&A,Bytes.GetData()+j*sizeof(V),sizeof(V));
 const int Part=A.C>>8;A.C&=255;
 if(Part>=4&&Part<=5&&A.C==17){
  auto& Pane=DoorGlass[Part-4];
  Pane.Index.Add(Pane.Pos.Num());Pane.Pos.Add(FVector(A.P));Pane.Norm.Add(FVector(A.N));continue;
 }
 if(Part>=1&&Part<=5){
  auto& Piece=Moving[Part-1];Piece.Index.Add(Piece.Pos.Num());
  Piece.Pos.Add(FVector(A.P)-Pivots[Part-1]);Piece.Norm.Add(FVector(A.N));Piece.Color.Add(Paint[FMath::Clamp(A.C,0,int32(UE_ARRAY_COUNT(Paint))-1)]);continue;
 }
 if(A.C==20){
  Screen.Index.Add(Screen.Pos.Num());Screen.Pos.Add(FVector(A.P));Screen.Norm.Add(FVector(A.N));
  Screen.Tex.Add(FVector2D((A.P.Y+63.)/36.,(Origin.Z+21.-A.P.Z)/22.));continue;
 }
 if(A.C==17){PaneIndices.Add(Window.Num());Window.Add(FVector(A.P));Normals.Add(FVector(A.N));continue;}
 UV.Add(FVector2D((A.P.Y-(A.C==20?-45:45))/18.,(A.P.Z-Origin.Z-10)/11.));
 I.Add(P.Num());P.Add(FVector(A.P));N.Add(FVector(A.N));C.Add(Paint[FMath::Clamp(A.C,0,int32(UE_ARRAY_COUNT(Paint))-1)]);}
 Hull->CreateMeshSection_LinearColor(0,P,I,N,UV,C,{},false);
 RoundFX->SetMaterial(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Steel.Steel")));
 SecondFX->SetMaterial(0,RoundFX->GetMaterial(0));
 PulseFX->SetMaterial(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Steel.Steel")));
 Finish=Hull->CreateDynamicMaterialInstance(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Steel.Steel")));
 Hull->CreateMeshSection_LinearColor(1,Window,PaneIndices,Normals,{},{},{},false);
 UProceduralMeshComponent* Parts[]={Steering,PortLever,StarboardLever,PortDoor,StarboardDoor};
 for(int i=0;i<5;++i){
  auto* Mesh=Parts[i];auto& Piece=Moving[i];
  Mesh->SetRelativeLocation(Pivots[i]);
  Mesh->CreateMeshSection_LinearColor(0,Piece.Pos,Piece.Index,Piece.Norm,{},Piece.Color,{},false);
  Mesh->SetMaterial(0,Finish);
  if(i>=3){
   auto& Pane=DoorGlass[i-3];
   Mesh->CreateMeshSection_LinearColor(1,Pane.Pos,Pane.Index,Pane.Norm,{},{},{},false);
   Mesh->SetMaterial(1,LoadObject<UMaterial>(nullptr,TEXT("/Game/WheelGlass.WheelGlass")));
  }
 }
 Hull->CreateMeshSection_LinearColor(2,Screen.Pos,Screen.Index,Screen.Norm,Screen.Tex,{},{},false);
 Plotter=Hull->CreateDynamicMaterialInstance(2,LoadObject<UMaterial>(nullptr,TEXT("/Game/Plotter.Plotter")));
 if(Plotter&&PlotImage)Plotter->SetTextureParameterValue(TEXT("Navigation"),PlotImage);
 PlotDelay=0;
 Hull->SetMaterial(1,LoadObject<UMaterial>(nullptr,TEXT("/Game/WheelGlass.WheelGlass")));
 for(int i=3;i<Hull->GetNumSections();i++)Hull->ClearMeshSection(i);
 RefreshScars();
}
namespace {
struct FSeaTrain {float Kx,Ky,Omega,Height,Offset;};
// k in radians/cm, deep-water angular frequency sqrt(981 * |k|).
constexpr FSeaTrain Swell[]={
 {.00136f,.00071f,1.227f,47,0},{.00211f,-.00165f,1.621f,30,1.7f},
 {-.00093f,.00343f,1.867f,19,3.8f},{.00497f,.00218f,2.307f,12,1.1f},
 {.00791f,-.0031f,2.887f,6,2.4f},{-.0053f,.0112f,3.486f,3.7f,.5f}};
static float Wave(double x,double y,float t){
 float h=0;
 for(auto& K:Swell){
  float s=FMath::Sin(float(K.Kx*x+K.Ky*y)-K.Omega*t+K.Offset);
  h+=K.Height*(s+.14f*(s*s-.5f));
 }
 return h;
}
constexpr int Grid=241;
struct FPhase {float S,C;};
struct FStrip {float X,Y,Stride;FPhase U[UE_ARRAY_COUNT(Swell)],V[UE_ARRAY_COUNT(Swell)];};
static float Offset(int i){
 float k=i-Grid/2;
 float r=FMath::Max(0.f,FMath::Abs(k)-49.f);
 float rim=FMath::Max(0.f,r-59.f);
 return 32*k+FMath::Sign(k)*(r*r*(.4f+.00083f*r*r)+rim*rim*rim*rim*21.f);
}
}

float ABoat::SurfaceZ(const FVector& Point,float Time)const{
 return WaterScale*Wave(Point.X,Point.Y,Time);
}
void ABoat::ToggleFreeView(){
 Send=0;
 if(FreeView){FreeView=false;return;}
 FMinimalViewInfo Initial;
 CalcCamera(0,Initial);
 EyePosition=Initial.Location;EyeAngles=Initial.Rotation;EyeAngles.Roll=0;
 EyeFOV=Initial.FOV;HideGuide=false;FreeView=true;
}
void ABoat::FlyCamera(APlayerController* PC,float D,float T){
 if(PC->WasInputKeyJustPressed(EKeys::H))HideGuide=!HideGuide;
 float dx,dy;PC->GetInputMouseDelta(dx,dy);
 EyeFOV=FMath::Clamp(EyeFOV-5*PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis),22.f,105.f);
 EyeAngles.Yaw=FRotator::NormalizeAxis(EyeAngles.Yaw+dx*.0026*EyeFOV);
 EyeAngles.Pitch=FMath::Clamp(EyeAngles.Pitch+dy*.0026*EyeFOV,-89.,89.);
 auto Key=[&](FKey K){return int(PC->IsInputKeyDown(K));};
 const FVector Delta=EyeAngles.Vector()*(Key(EKeys::W)-Key(EKeys::S))
  +FRotationMatrix(EyeAngles).GetUnitAxis(EAxis::Y)*(Key(EKeys::D)-Key(EKeys::A))
  +FVector::UpVector*(Key(EKeys::E)-Key(EKeys::Q));
 EyePosition+=Delta.GetSafeNormal()*(FMath::Min(D,.1f)*(Key(EKeys::LeftShift)?6600.:Key(EKeys::LeftControl)?240.:1550.));
 const double Border=EyePosition.Size2D();
 if(Border>Limit){EyePosition.X*=Limit/Border;EyePosition.Y*=Limit/Border;}
 EyePosition.Z=FMath::Clamp(EyePosition.Z,SurfaceZ(EyePosition,T)+38.,32000.);
}

// Planar dynamics are server-owned. Substeps keep the shoreline sweep below 25 cm.
void ABoat::MoveVessel(float Delta,float Time,float Storm,ABoat* Other){
 FVector P=GetActorLocation();
 double yaw=GetActorRotation().Yaw;
 int count=FMath::Clamp(FMath::CeilToInt(Delta*60),1,16);
 float dt=FMath::Min(Delta,.25f)/count;
 auto Safe=[&](FVector Q,FVector axis){
  const double size=Model().Scale;
  if(Clearance(Q,axis*size)<0)return false;
  if(Other&&FVector::DistSquared2D(Q,Other->GetActorLocation())<1800*1800){
   auto E=Other->GetActorLocation(),G=Other->GetActorForwardVector();
   const double extent=636.*Other->Model().Scale, gap=206.*(size+Other->Model().Scale);
   for(int i=-3;i<=3;i++){
    FVector rel=Q+axis*(i*212.*size)-E;
    if((rel-G*FMath::Clamp(rel.Dot(G),-extent,extent)).SizeSquared2D()<gap*gap)return false;
   }
  }
  return true;
 };
 for(int i=0;i<count;i++){
  FVector F=FRotator(0,yaw,0).Vector(),Y(-F.Y,F.X,0);
  float surge=Momentum.Dot(F),sway=Momentum.Dot(Y);
  float t=Time-Delta+(i+1)*dt;
  float slope=(Wave(P.X+F.X*610,P.Y+F.Y*610,t)-Wave(P.X-F.X*610,P.Y-F.Y*610,t))*(1+.65f*Storm)/1220;
  // Common thrust translates the hull. Opposing commands produce yaw without extra surge.
  auto Spool=[&](float& value,float target){
   value+=(target-value)*(1-FMath::Exp(-dt*(target*surge<0?4.f:2.1f)));
  };
  Spool(PortPower,PortThrottle);Spool(StarboardPower,StarboardThrottle);
  const float common=.5f*(PortPower+StarboardPower);
  const float split=.5f*(PortPower-StarboardPower);
  float thrust=common*(1-.54f*Flood)*(common<0?220.f:Model().Thrust);
  float drag=.087f+.000123f*FMath::Abs(surge)+.065f*Storm+.39f*FMath::Max(0.f,slope*FMath::Sign(surge));
  if(surge<0)drag+=.29f;
  surge+=(thrust-drag*surge)*dt;
  sway*=FMath::Exp(-dt*2.35f);
  Momentum=F*surge+Y*sway;
  float rate=Turn*Model().Helm*(.208333f+.791667f*FMath::Min(1.f,FMath::Abs(surge)/(Model().Knots()*44.f)));
  const float flow=FMath::Clamp(float(FMath::Abs(surge)/(Model().Knots()*51.444f)),0.f,1.f);
  rate+=split*Model().Helm*(.85f-.42f*flow)*(1-.54f*Flood);
  rate=FMath::Clamp(rate,-float(Model().Helm),float(Model().Helm));
  RudderRate+=(rate-RudderRate)*(1-FMath::Exp(-2.2f*dt));
  FVector axis=FRotator(0,yaw+RudderRate*dt,0).Vector();
  if(Safe(P,axis))yaw+=RudderRate*dt;
  else {RudderRate=0;axis=F;}
  FVector next=P+Momentum*dt;
  if(!Safe(next,axis)){
   FVector normal(Clearance(P+FVector(100,0,0),axis)-Clearance(P-FVector(100,0,0),axis),
                  Clearance(P+FVector(0,100,0),axis)-Clearance(P-FVector(0,100,0),axis),0);
   normal.Normalize();
   Momentum-=normal*(1.12*FMath::Min(0.,Momentum.Dot(normal)));
   Momentum*=.64;
   next=P+Momentum*dt;
   if(!Safe(next,axis)){Momentum=FVector::ZeroVector;next=P;}
  }
  P=next;
 }
 SetActorLocationAndRotation(P,FRotator(0,yaw,0));
 Speed=Momentum.Dot(GetActorForwardVector());
}

// Five stations on each side. Fit water height and gradients, then damp the response.
void ABoat::FloatVessel(float Delta,float Time,float Scale){
 FVector F=GetActorForwardVector(),Y=GetActorRightVector(),P=GetActorLocation();
 int n=FMath::Clamp(FMath::CeilToInt(Delta*90),1,24);
 float dt=FMath::Min(Delta,.25f)/n;
 for(int k=0;k<n;k++){
  float t=Time-(n-1-k)*dt;
  double z=0,longitudinal=0,cross=0,area=0;
  for(int j=-2;j<=2;j++){
   double beam=(j==2?94:153)*Model().Scale, arm=j*300.*Model().Scale;
   for(int s:{-1,1}){
    FVector pt=P+F*arm+Y*(s*beam);
    double h=Scale*Wave(pt.X,pt.Y,t);
    z+=h;longitudinal+=h*arm;cross-=h*s*beam;area+=beam*beam;
   }
  }
  FVector goal(z*.1, FMath::RadiansToDegrees(atan(longitudinal/(1800000.*Model().Scale*Model().Scale)))+Speed*.0012,
    FMath::RadiansToDegrees(atan(cross/area))+RudderRate*Speed*.00031);
  goal.Z*=Model().Roll;
  FVector freq(6.6,6.1,4.7);
  Response+=((goal-Attitude)*freq*freq-Response*freq*1.35)*dt;
  Attitude+=Response*dt;
 }
 float sink=SinkProgress(Time);
 float fall=FMath::SmoothStep(.04f,1.f,sink);
 float roll=FMath::SmoothStep(0.f,.85f,sink);
 float list=FMath::Lerp(Flood*16.f,78.f,roll)*DamageSide;
 Hull->SetRelativeLocationAndRotation(FVector(0,0,Attitude.X-Flood*72-1050*fall),
  FRotator(Attitude.Y+Flood*3+fall*18,0,Attitude.Z+list));
 PortDoor->SetVisibility(sink<1.f);StarboardDoor->SetVisibility(sink<1.f);Hull->SetVisibility(sink<1.f);Steering->SetVisibility(sink<1.f);PortLever->SetVisibility(sink<1.f);StarboardLever->SetVisibility(sink<1.f);CabinLamp->SetVisibility(sink<.2f);
}
void ABoat::CheckMotion(){
 const auto Start=GetActorTransform();
 int failures=0;
 auto Check=[&](bool ok,const TCHAR* name,float v){
  UE_LOG(LogTemp,Display,TEXT("SeaTrial %s %s %.3f"),name,ok?TEXT("PASS"):TEXT("FAIL"),v);
  if(!ok)++failures;
 };
 auto Reset=[&](FVector pos,double yaw){
  SetActorLocationAndRotation(pos,FRotator(0,yaw,0));
  Momentum=Attitude=Response=FVector::ZeroVector;
  PortPower=StarboardPower=RudderRate=Speed=Turn=0;PortThrottle=StarboardThrottle=1;
 };
 auto Run=[&](int seconds,float storm,int fps=60){
  for(int j=0;j<seconds*fps;j++){
   MoveVessel(1.f/fps,j/float(fps),storm,nullptr);
   FloatVessel(1.f/fps,j/float(fps),1+.65f*storm);
  }
  return Speed;
 };
 Reset(FVector::ZeroVector,0);
 float initial=Run(1,0),cruise=Run(12,0);
 Check(initial>0&&initial<cruise*.4f,TEXT("acceleration"),initial);
 Check(cruise>1150&&cruise<1500,TEXT("cruise"),cruise);
 PortThrottle=StarboardThrottle=0;float coast=Run(3,0);
 Check(coast>300&&coast<cruise,TEXT("coast"),coast);
 PortThrottle=StarboardThrottle=-1;Run(6,0);Check(Speed<0,TEXT("reverse"),Speed);
 Reset(FVector::ZeroVector,0);Run(1,0,30);
 Run(12,0,30);Check(FMath::Abs(Speed-cruise)<12,TEXT("30vs60"),Speed-cruise);
 Reset(FVector::ZeroVector,0);
 Run(13,1);Check(Speed>0&&Speed<cruise,TEXT("storm"),Speed);
 Turn=1;Run(2,0);
 Check(RudderRate>12&&FMath::Abs(Attitude.Z)>1,TEXT("heel"),Attitude.Z);
 Turn=0;Run(3,0);Check(FMath::Abs(RudderRate)<1,TEXT("rudder"),RudderRate);
 Reset(FVector::ZeroVector,24);
 Run(52,0);
 double range=GetActorLocation().Size2D();
 Check(range>36500&&range<54500&&Clearance(GetActorLocation(),GetActorForwardVector())>=0,TEXT("island"),range);
 PortThrottle=StarboardThrottle=-1;Run(6,0);
 Check(GetActorLocation().Size2D()<range-500,TEXT("backaway"),GetActorLocation().Size2D());
 Reset(FVector::ZeroVector,0);Run(61,0);
 Check(GetActorLocation().X>65000,TEXT("channel"),GetActorLocation().X);
 Reset(FVector(188000,0,0),0);Run(6,0);
 Check(GetActorLocation().X<=Limit&&GetActorLocation().X>189800,TEXT("limit"),GetActorLocation().X);
 Reset(Start.GetLocation(),Start.Rotator().Yaw);PortThrottle=StarboardThrottle=0;
 UE_LOG(LogTemp,Display,TEXT("SeaTrial complete failures=%d"),failures);
}
void ABoat::CalcCamera(float D,FMinimalViewInfo& Out){
 if(FreeView){Out.Location=EyePosition;Out.Rotation=EyeAngles;Out.FOV=EyeFOV;return;}
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("FlightTrial"))){
  FVector target=PulseOrigin()+GetActorForwardVector()*108;
  Out.Location=target+GetActorRightVector()*465+FVector(105,0,81);
  Out.Rotation=(target-Out.Location).Rotation();Out.FOV=62;return;
 }
 if(Walking&&HP>0){DeckCamera(Out);return;}
 if(BridgeView&&HP>0){
  const auto& Pose=Hull->GetComponentTransform();
  Out.Location=Pose.TransformPosition(HelmOrigin()+FMath::Lerp(FVector(-91,0,50),FVector(-44,-45,15),double(PlotFocus)));
  Out.Rotation=(Pose.GetRotation()*FRotator(FMath::Lerp(LookPitch,-4.6f,PlotFocus),LookYaw*(1-PlotFocus),0).Quaternion()).Rotator();
  Out.FOV=94-50*PlotFocus;return;
 }
 if(InPort){
  float t=OrbitPort?GetWorld()->GetTimeSeconds():0;
  Out.Rotation=FRotator(-9.5f+1.6f*FMath::Sin(t*.085f),-26+13*FMath::Sin(t*.064f),0);
  Out.FOV=63;
  FVector right=FRotationMatrix(Out.Rotation).GetUnitAxis(EAxis::Y);
  Out.Location=FVector(0,0,205)-Out.Rotation.Vector()*(1960+100*FMath::Cos(.081f*t))-right*405;
  return;
 }
 Out.Rotation=FRotator(Pitch,GetActorRotation().Yaw+Orbit,0);
 Out.Location=GetActorLocation()+FVector(0,0,245)-Out.Rotation.Vector()*Zoom;Out.FOV=77;
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("WashTrial")))Out.Location-=GetActorForwardVector()*840;
 if(GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("ShorePreview"))){
  FVector Island(50976,22696,3770);
  bool close=GetWorld()->TimeSeconds>4;
  Out.Location=close?FVector(30700,13500,2530):FVector(26000,3500,3500);
  Out.Rotation=(Island-Out.Location).Rotation();Out.FOV=close?65:70;
 }
}
void ABoat::ReceivePose(){
 SetActorLocationAndRotation(FVector(OwnerPose.X,OwnerPose.Y,0),FRotator(0,OwnerPose.Z,0));
}
void ABoat::Drive_Implementation(float LeftGas,float RightGas,float H,bool F){PortThrottle=FMath::Clamp(LeftGas,-1.f,1.f);StarboardThrottle=FMath::Clamp(RightGas,-1.f,1.f);Turn=FMath::Clamp(H,-1.f,1.f);Fire=F;}
void ABoat::Tick(float D){
 Super::Tick(D);
 auto* W=GetWorld();float T=W->GetGameState()?W->GetGameState()->GetServerWorldTimeSeconds():W->TimeSeconds;
 auto* R=Rival();FVector A=GetActorLocation(),F=GetActorForwardVector(),Y=GetActorRightVector();
 FVector Delta=R?R->GetActorLocation()-A:F;float Range=Delta.Size();float Angle=FRotator::NormalizeAxis(Delta.Rotation().Yaw-GetActorRotation().Yaw);
 auto* PC=Cast<APlayerController>(GetController());
 bool Local=PC&&PC->IsLocalController();
 const bool Preview=Local&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("OceanPreview"));
 const bool Forecast=Local&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("WeatherPreview"));
 float phase=FMath::Fmod(T*(Forecast?12.f:1.f),144.f);
 float Storm=FMath::SmoothStep(24.f,64.f,phase)*(1-FMath::SmoothStep(94.f,133.f,phase));
 if(InPort)Storm=0;
 float Scale=InPort?.24f:1+.65f*Storm;
 if(Local&&!Loaded){
  GConfig->GetInt(TEXT("SteelTide"),TEXT("Volume"),Volume,GGameUserSettingsIni);
  GConfig->GetBool(TEXT("SteelTide"),TEXT("Orbit"),OrbitPort,GGameUserSettingsIni);
  PC->bShowMouseCursor=InPort;
  if(InPort)PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
  else PC->SetInputMode(FInputModeGameOnly());
 }
 if(Finish)Finish->SetScalarParameterValue(TEXT("Knots"),FMath::Abs(Speed)*.01944f);
 if(Finish)Finish->SetScalarParameterValue(TEXT("EngineLoad"),FMath::Clamp(FMath::Abs(Speed)*.01944f/Model().Knots(),0.f,1.f));
 if(Local&&Walking&&HP<=0)SetWalking(false);
 const bool StepCheck=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("StepCheck"));
 const bool DoorTrial=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("DoorTrial"));
 const bool CabinTrial=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("CabinTrial"));
 const bool WalkTrial=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("WalkTrial"));
 WaterScale=Scale;
 UpdateDoor(D);
 const bool LeavingView=Local&&FreeView&&PC->WasInputKeyJustPressed(EKeys::Escape);
 if(Local&&CanShowSoloGuide(R)&&PC->WasInputKeyJustPressed(EKeys::H))ShowSoloGuide=!ShowSoloGuide;
 if(Local&&CanReplaySolo(R)&&PC->WasInputKeyJustPressed(EKeys::Enter)){
  UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,FString::Printf(TEXT("Solo?Vessel=%d"),Variant));
  return;
 }
 if(Local&&!InPort&&(PC->WasInputKeyJustPressed(EKeys::F6)||LeavingView))ToggleFreeView();
 if(Local&&HP>0&&!FreeView){
  if(!InPort&&(PC->WasInputKeyJustPressed(EKeys::F)||((StepCheck||WalkTrial||CabinTrial||DoorTrial)&&!Walking&&T<1.f))){
   if(!Walking)ReturnBridge=BridgeView;
   else if(InsideCabin())ReturnBridge=true;
   SetWalking(!Walking);
   if(StepCheck)DeckPoint=Variant==1?FVector2D(-475,132):Variant==2?FVector2D(-340,168):FVector2D(-315,147);
   if(DoorTrial)DeckPoint=FVector2D(DoorX()-94,0);
   if(WalkTrial)DeckPoint=Variant==1?FVector2D(-475,132):Variant==2?FVector2D(-340,168):FVector2D(-315,147);
  }
  if(Walking){
   if(PC->WasInputKeyJustPressed(EKeys::G))ToggleDoor();
   float dx,dy;PC->GetInputMouseDelta(dx,dy);
   LookYaw=FRotator::NormalizeAxis(LookYaw+dx*.2f);
   LookPitch=FMath::Clamp(LookPitch+dy*.2f,-84.f,80.f);
  }else if(PC->WasInputKeyJustPressed(EKeys::C)||(InPort&&BridgeView&&PC->WasInputKeyJustPressed(EKeys::Escape))){
   ClosedBridge=InPort&&BridgeView;BridgeView=!BridgeView;LookYaw=0;LookPitch=-14;
  }
  PlotFocus=BridgeView?FMath::FInterpTo(PlotFocus,PC->IsInputKeyDown(EKeys::V)?1.f:0.f,D,12.f):0.f;
  if(BridgeView){
   float Wheel=PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
   if(Wheel!=0){PlotZoom=FMath::Clamp(PlotZoom+(Wheel>0?-1:1),0,2);PlotDelay=0;}
   float dx,dy;PC->GetInputMouseDelta(dx,dy);
   if(PC->IsInputKeyDown(EKeys::RightMouseButton)){
    LookYaw=FMath::Clamp(LookYaw+dx*.22f,-145.f,145.f);
    LookPitch=FMath::Clamp(LookPitch+dy*.2f,-60.f,20.f);
   }else{
    LookYaw=FMath::FInterpTo(LookYaw,0.f,D,5.f);LookPitch=FMath::FInterpTo(LookPitch,-14.f,D,5.f);
   }
  }
 }
 if(Local&&InPort&&FParse::Param(FCommandLine::Get(),TEXT("BridgeTrial"))){
  int step=FMath::Clamp(int(W->TimeSeconds/3),0,5);
  if(Variant!=step/2)Choose(step/2);
  BridgeView=(step%2==0);
  if(W->TimeSeconds>PreviewAt&&PreviewAt<18){FScreenshotRequest::RequestScreenshot(false);PreviewAt+=3;}
 }
 if(Local&&FreeView){
  if((Send-=D)<=0){Drive(0,0,0,false);Send=.025f;}
  FlyCamera(PC,D,T);
 }
 if(Local&&!InPort&&!FreeView&&!LeavingView){
 auto Down=[&](FKey K){return int(PC->IsInputKeyDown(K));};
 if(Walking){
  if((Send-=D)<=0){Drive(0,0,0,false);Send=.025;}
  if(StepCheck){
   if(T<4)WalkDeck(D,T<2?1:-1,0,T>=2);
   else if(T<4.5f)SetWalking(true);
   else{
    if(T>=10&&T<11.65f&&!DoorOpen)ToggleDoor();
    if(T>=11.65f&&DoorOpen)ToggleDoor();
    WalkDeck(D,T<14?1:T<16?-1:0,0,false);
   }
  }else if(DoorTrial){
   const double Gap=DeckPoint.X-DoorX();
   if(FParse::Param(FCommandLine::Get(),TEXT("DoorFilm"))){
    LookPitch=-17;
    LookYaw=180*FMath::SmoothStep(4.f,5.25f,T);
    if(T>=1.55f&&T<5.55f&&!DoorOpen)ToggleDoor();
    if(T>=2.2f&&T<4.2f&&Gap<86)WalkDeck(D,1,0,false);
    else WalkDeck(D,0,0,false);
    if(T>=5.55f&&DoorOpen)ToggleDoor();
    if(T>=.55f&&T<7.1f)FScreenshotRequest::RequestScreenshot(false);
   }else if(T<2&&Gap<-29)WalkDeck(D,1,0,false);
   else if(T>=2&&T<4){
    if(!DoorOpen&&!InDoorway())ToggleDoor();
    if(Gap<82)WalkDeck(D,1,0,false);
    if(InDoorway())ToggleDoor();
   }else if(T>=4&&T<6){
    LookYaw=180;
    if(DoorOpen)ToggleDoor();
    if(T>5)WalkDeck(D,1,0,false);
   }else if(T>=6&&T<8){
    if(!DoorOpen)ToggleDoor();
    if(Gap>-85)WalkDeck(D,1,0,false);
   }
   if(T>=PreviewAt-.5f&&PreviewAt<=9){
    UE_LOG(LogTemp,Display,TEXT("DoorTrial %s t=%.2f gap=%.1f open=%d slide=%.2f"),Model().Asset,T,Gap,int(DoorOpen),DoorProgress);
    FScreenshotRequest::RequestScreenshot(false);PreviewAt+=.5f;
   }
  }else if(CabinTrial){
   if(!DoorOpen)SetDoorOpen(true);
   const float Front=HelmOrigin().X-70;
   if(T<7&&DeckPoint.X<Front)WalkDeck(D,1,0,false);
   else if(T<8&&T>=7)WalkDeck(D,0,1,false);
   else if(T>=8&&T<9&&DeckPoint.Y>2)WalkDeck(D,0,-1,false);
   else if(T>=9){LookYaw=180;WalkDeck(D,1,0,false);}
   else WalkDeck(D,0,0,false);
   LookPitch=T>=9?-12:DeckPoint.X>=Front?-20:-6;
   if(FParse::Param(FCommandLine::Get(),TEXT("CabinFilm"))&&T<8.5f){
    LookPitch=-6-14*FMath::SmoothStep(5.f,7.f,T);
    FScreenshotRequest::RequestScreenshot(false);
   }else if(T>=PreviewAt-.99f&&PreviewAt<=18){
    UE_LOG(LogTemp,Display,TEXT("CabinTrial %s t=%.2f x=%.1f y=%.1f cabin=%d"),Model().Asset,T,DeckPoint.X,DeckPoint.Y,int(InsideCabin()));
    FScreenshotRequest::RequestScreenshot(false);PreviewAt+=1;
   }
  }else if(WalkTrial){
   WalkDeck(D,T<6.5f?1.f:-1.f,0,false);
   if(T>=PreviewAt){
    UE_LOG(LogTemp,Display,TEXT("WalkTrial %s t=%.2f x=%.1f y=%.1f"),Model().Asset,T,DeckPoint.X,DeckPoint.Y);
    FScreenshotRequest::RequestScreenshot(false);PreviewAt+=2;
    if(T>=12)SetWalking(false);
   }
  }else WalkDeck(D,Down(EKeys::W)-Down(EKeys::S),Down(EKeys::D)-Down(EKeys::A),Down(EKeys::LeftShift)!=0);
 }else if((Send-=D)<=0){
  const int both=Down(EKeys::W)-Down(EKeys::S);
  auto EngineCommand=[&](FKey Ahead,FKey Astern){
   const int a=Down(Ahead),b=Down(Astern);return (a||b)?a-b:both;
  };
  Drive(EngineCommand(EKeys::Q,EKeys::Z),EngineCommand(EKeys::E,EKeys::X),Down(EKeys::D)-Down(EKeys::A),Down(EKeys::LeftMouseButton)||Down(EKeys::SpaceBar));Send=.025;}
 if(PC->WasInputKeyJustPressed(EKeys::R))Pump();
 if(PC->WasInputKeyJustPressed(EKeys::M))ShowChart=!ShowChart;
 float X,Z;PC->GetInputMouseDelta(X,Z);
 if(!Walking&&!BridgeView&&Down(EKeys::RightMouseButton)){Orbit+=X*.25;Pitch=FMath::Clamp(Pitch+Z*.2f,-60.f,-4.f);}
 else Orbit=FMath::FInterpTo(Orbit,0.f,D,5.f);
 if(!Walking&&!BridgeView)Zoom=FMath::Clamp(Zoom-150*PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis),1400.,4500.);
 if(PC->WasInputKeyJustPressed(EKeys::Escape))UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true);
 }
 if(GetNetMode()!=NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("MotionNetTest"))){
  if(Local&&!HasAuthority()){Drive(1,-.5f,.4f,false);BridgeView=true;}
  if(Slot==1&&T>=PreviewAt){
   UE_LOG(LogTemp,Display,TEXT("MotionNet %.2f pos %.1f %.1f speed %.1f yaw %.2f wheel %.1f levers %.1f %.1f plot %d"),T,A.X,A.Y,Speed,GetActorRotation().Yaw,WheelAngle,PortAngle,StarboardAngle,int(PlotImage!=nullptr));
   PreviewAt=T+1;
  }
 }
 if(Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("BridgeSeaTrial"))){
  PortThrottle=StarboardThrottle=1;BridgeView=true;
  if(T>PreviewAt&&PreviewAt<10){FScreenshotRequest::RequestScreenshot(false);PreviewAt+=3;}
 }
 const bool HelmTrial=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("HelmTrial"));
 if(HelmTrial){
  BridgeView=true;PortThrottle=StarboardThrottle=T<4?1:T<7?-1:0;Turn=T<3?1:T<7?-1:0;
  PlotZoom=T<3?1:T<7?0:2;
  PlotFocus=T>7?1.f:0.f;
 }
 const bool TwinTrial=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("TwinTrial"));
 if(TwinTrial){
  BridgeView=true;Turn=0;
  PortThrottle=T<3?1:T<6?-1:T<9?1:0;
  StarboardThrottle=T<3?-1:T<6?1:0;
 }
 const bool WashTrial=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("WashTrial"));
 if(WashTrial){
  Turn=0;BridgeView=false;Pitch=-55;Orbit=9;Zoom=2290;
  PortThrottle=T<6?1:T<9?-1:T<12?0:T<17?1:0;
  StarboardThrottle=T<3?0:T<6?1:T<9?1:T<12?-1:T<17?1:0;
  if(T>12){Pitch=-39;Orbit=35;Zoom=3510;}
 }
 const bool PrismTest=Local&&!InPort&&FParse::Param(FCommandLine::Get(),TEXT("PrismTrial"));
 const bool FlightTest=Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("FlightTrial"));
 if(FlightTest){
  Fire=T>=2&&T<2.1;
  if(T>1.91f&&FlightFrame==0){W->GetWorldSettings()->SetTimeDilation(.006f);FlightFrame=1;}
  if(Flash>0&&FlightFrame>=1&&FlightFrame<=76){
   FScreenshotRequest::RequestScreenshot(false);
   ++FlightFrame;
   if(FlightFrame==58)W->GetWorldSettings()->SetTimeDilation(.14f);
   if(FlightFrame==77)W->GetWorldSettings()->SetTimeDilation(1.f);
  }
 }
 if(Local&&!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("PaceTrial"))){
  Fire=T>=2&&T<3.6f;Orbit=12;Pitch=-10;Zoom=1580;
  if(T>=1.8f&&FlightFrame<105){FScreenshotRequest::RequestScreenshot(false);FlightFrame++;}
 }
 if(PrismTest){Fire=T>2;Pitch=-13;Orbit=84;Zoom=1310;}
 if(Preview||Forecast){
  PortThrottle=StarboardThrottle=Forecast||T<8?1.f:0.f;Turn=T>3&&T<5?.55f:0.f;
  if(T>3){Orbit=48;Pitch=-21;Zoom=2140;}
  if(T>7){Orbit=-32;Pitch=-17;Zoom=2920;}
  if(Forecast&&T>6){Orbit=68;Pitch=-12;Zoom=1940;}
  if(Forecast&&T>9){Orbit=-28;Pitch=-11;Zoom=2500;}
  if(T>PreviewAt&&PreviewAt<(Forecast?15:10)){
   FScreenshotRequest::RequestScreenshot(false);PreviewAt+=3;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("FloodTrial")))DamageTrial(T,R,Local);
 const bool ZoneTest=!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("ZoneTrial"));
 if(ZoneTest&&Local)ZoneTrial(T);
 DamageTick(D,T,R);
 if(HasAuthority())for(int i=0;i<2;++i){
  auto& shot=i?FlightB:FlightA;
  if(!PendingContact[i].IsValid()||T-shot.Born<shot.Duration)continue;
  ABoat* Recipient=PendingContact[i].Get();
  PendingContact[i].Reset();
  if(HP>0&&Recipient->HP>0)Recipient->ReceiveHit(shot.Mark,PulseDamage(),T);
  if(FParse::Param(FCommandLine::Get(),TEXT("PaceTrial")))UE_LOG(LogTemp,Display,TEXT("Arrival %s slot=%d age=%.3f duration=%.3f other=%d"),Model().Asset,i,T-shot.Born,shot.Duration,Recipient->HP);
 }
 if(!InPort&&HasAuthority()&&HP>0&&(!R||R->HP>0)){
 if(Bot){
  Turn=FMath::Clamp(Angle/30.f,-.83f,.83f);PortThrottle=StarboardThrottle=Range>6000?.73f:-.25f;Fire=Range<11500;
  for(int n=1;n<=10;n++){
   FVector ahead=A+F*(n*600.);
   if(Clearance(ahead,F)<1000){
    Turn=Clearance(ahead+Y*1600,F)>Clearance(ahead-Y*1600,F)?1:-1;
    PortThrottle=StarboardThrottle=n<5?-.6f:.26f;break;
   }
  }
 }
 if(GetNetMode()==NM_DedicatedServer&&!Loaded){BuildCoast();Loaded=true;}
 MoveVessel(D,T,Storm,R);
 OwnerPose=GetActorLocation();OwnerPose.Z=GetActorRotation().Yaw;
 if(Fire&&R&&T>Next&&!ZoneTest){
  Next=T+PulseDelay()*(Bot?3.f:1.f);Flash=T;
  bool connected=Range<18000&&FMath::Abs(Angle)<7&&OpenWater(A,R->GetActorLocation());
  const int slot=FlightA.Born<=FlightB.Born?0:1;
  auto& shot=slot?FlightB:FlightA;
  shot.From=PulseOrigin();shot.Contact=connected;shot.Born=T;
  if(connected)shot.Mark=R->SelectMark(shot.From,T);
  shot.To=connected?R->GetActorLocation()+FVector(0,0,155):GetActorLocation()+GetActorForwardVector()*15500;
  shot.Duration=FMath::Lerp(.66f,1.10f,FMath::Clamp(float(FVector::Dist2D(shot.From,shot.To)/15500.),0.f,1.f));
  PendingContact[slot]=connected?R:nullptr;
  if(FParse::Param(FCommandLine::Get(),TEXT("PaceTrial")))UE_LOG(LogTemp,Display,TEXT("Launch %s slot=%d time=%.3f overlap=%d"),Model().Asset,slot,T,int(PendingContact[1-slot].IsValid()));
  ForceNetUpdate();
  if(FParse::Param(FCommandLine::Get(),TEXT("PrismTrial")))
   UE_LOG(LogTemp,Display,TEXT("PrismTrial %s t=%.2f hit=%d other=%d"),Model().Asset,T,int(connected),R->HP);
 }
 }
 A=GetActorLocation();F=GetActorForwardVector();Y=GetActorRightVector();
 FloatVessel(D,T,Scale);
 if(GetNetMode()!=NM_DedicatedServer){AnimateRound(T);UpdatePulse(T);}
 // Local axes follow the moving hull. A right turn moves the top of the rim to starboard.
 WheelAngle=FMath::Lerp(WheelAngle,HP>0?Turn*135.f:0.f,1.f-FMath::Exp(-5.f*D));
 const float response=1.f-FMath::Exp(-13.f*D);
 PortAngle=FMath::Lerp(PortAngle,HP>0?-PortPower*36.f:0.f,response);
 StarboardAngle=FMath::Lerp(StarboardAngle,HP>0?-StarboardPower*36.f:0.f,response);
 Steering->SetRelativeRotation(FRotator(0,0,WheelAngle));
 PortLever->SetRelativeRotation(FRotator(PortAngle,0,0));
 StarboardLever->SetRelativeRotation(FRotator(StarboardAngle,0,0));
 if(!Local){if(Speakers->IsPlaying())Speakers->Stop();return;}
 if(!Loaded){
 Sun=W->SpawnActor<ADirectionalLight>();Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);Sun->SetActorRotation(FRotator(-9,162.3,0));Sun->GetLightComponent()->SetIntensity(5);
 auto* Fill=W->SpawnActor<ADirectionalLight>();
 Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
 Fill->SetActorRotation(InPort?FRotator(-26,-13,0):FRotator(-45,-37,0));
 Fill->GetLightComponent()->SetCastShadows(false);
 Fill->GetLightComponent()->SetIntensity(InPort?1.64f:.88f);
 Fill->GetLightComponent()->SetLightColor(FLinearColor(.52f,.73f,1));
 W->SpawnActor<ASkyAtmosphere>();
 W->SpawnActor<ASkyLight>();
 Fog=W->SpawnActor<AExponentialHeightFog>()->GetComponent();Fog->SetMobility(EComponentMobility::Movable);Fog->SetFogDensity(.066f);Fog->SetStartDistance(5500);
 SeaMID=Ocean->CreateDynamicMaterialInstance(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Sea.Sea")));
 }
 UpdateWeather(D,T,Storm,R);
 if(InPort&&!Loaded){
  BuildHarbor();
  if(FParse::Param(FCommandLine::Get(),TEXT("FleetTrial")))TrialFleet();
 }
 UpdatePlot(D,R);
 if(PrismTest&&Flash>0&&T>=PreviewAt&&PreviewAt<3&&T-Flash>.06f){
  FScreenshotRequest::RequestScreenshot(false);PreviewAt+=.39f;
 }
 if(TwinTrial&&T>PreviewAt&&PreviewAt<12){
  bool ok=PortLever->GetNumSections()&&StarboardLever->GetNumSections()&&
   (PreviewAt<3?(PortAngle<-30&&StarboardAngle>30&&RudderRate>8&&FMath::Abs(Speed)<20):
   PreviewAt<6?(PortAngle>28&&StarboardAngle<-28&&RudderRate<-8):
   PreviewAt<9?(PortAngle<-28&&FMath::Abs(StarboardAngle)<3&&Speed>30&&RudderRate>3):
   (FMath::Abs(PortAngle)<3&&FMath::Abs(StarboardAngle)<3));
  UE_LOG(LogTemp,Display,TEXT("TwinTrial %s port %.1f starboard %.1f yawRate %.1f speed %.1f %s"),Model().Asset,PortAngle,StarboardAngle,RudderRate,Speed,ok?TEXT("PASS"):TEXT("FAIL"));
  FScreenshotRequest::RequestScreenshot(false);PreviewAt+=3;
 }
 if(HelmTrial&&T>PreviewAt&&PreviewAt<10){
  bool ok=PlotImage&&Plotter&&Steering->GetNumSections()&&PortLever->GetNumSections()&&StarboardLever->GetNumSections()&&FMath::Abs(PortAngle-StarboardAngle)<.01f&&
   (PreviewAt<3?(WheelAngle>110&&PortAngle<-30):PreviewAt<6?(WheelAngle<-110&&PortAngle>23):(FMath::Abs(WheelAngle)<3&&FMath::Abs(PortAngle)<8));
  UE_LOG(LogTemp,Display,TEXT("HelmTrial %s yaw %.1f wheel %.1f throttle %.1f scale %d %s"),Model().Asset,GetActorRotation().Yaw,WheelAngle,PortAngle,PlotZoom,ok?TEXT("PASS"):TEXT("FAIL"));
  FScreenshotRequest::RequestScreenshot(false);PreviewAt+=3;
 }
 if(!InPort&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("SprayTrial"))){
  const FVector point=GetActorLocation()+GetActorRightVector()*2600;
  if(T<5.8f){
   if(!FreeView)ToggleFreeView();
   const float orbit=.4f+T*.28f;
   const float distance=1380-440*FMath::SmoothStep(.5f,2.4f,T)+670*FMath::SmoothStep(3.f,5.8f,T);
   EyePosition=point+FVector(-distance*FMath::Cos(orbit),distance*FMath::Sin(orbit),425+T*42);
   EyeAngles=(point+FVector(0,0,95)-EyePosition).Rotation();EyeFOV=66;
   HideGuide=T>.45f;
   if(T>=.9f&&FlightFrame==0){
    FlightA.From=point+FVector(-1750,-2350,190);FlightA.To=point;
    FlightA.Contact=false;FlightA.Born=.9f;FlightA.Duration=1.1f;FlightFrame=1;
   }
  }else if(FreeView)ToggleFreeView();
  const bool film=FParse::Param(FCommandLine::Get(),TEXT("SprayFilm"));
  if(film&&T>=.5f&&T<5.7f)FScreenshotRequest::RequestScreenshot(false);
  if(T>=PreviewAt-1&&PreviewAt<7.5f){
   UE_LOG(LogTemp,Display,TEXT("SprayTrial time=%.2f free=%d bursts=%d particles=%d"),T,int(FreeView),Ripples.Num(),Puffs.Num());
   if(!film)FScreenshotRequest::RequestScreenshot(false);
   PreviewAt+=.4f;
  }
 }
 UpdatePlume(D,T,Storm,R);
 MixSound(T,Storm,R);
 if(!CheckedMotion&&GetNetMode()==NM_Standalone&&FParse::Param(FCommandLine::Get(),TEXT("SeaTrial"))){
  CheckedMotion=true;CheckMotion();ShowChart=true;
 }
 if(Preview&&T>3)ShowChart=false;
 constexpr int M=Grid;
 FStrip Strips[M];
 for(int i=0;i<M;i++){
  auto& B=Strips[i];float O=Offset(i);
  B.X=float(FreeView?EyePosition.X:A.X)+O;B.Y=float(FreeView?EyePosition.Y:A.Y)+O;B.Stride=Offset(i+1)-O;
  for(int n=0;n<int(UE_ARRAY_COUNT(Swell));++n){
   auto& K=Swell[n];
   FMath::SinCos(&B.U[n].S,&B.U[n].C,K.Kx*B.X-K.Omega*T+K.Offset);
   FMath::SinCos(&B.V[n].S,&B.V[n].C,K.Ky*B.Y);
  }
 }
 if(!Loaded){
  Points.SetNum(M*M);Gradients.SetNum(M*M);Masks.SetNum(M*M);
  for(int j=1;j<M;j++)for(int i=1;i<M;i++){
   int k=j*M+i;Indices.Append({k-M-1,k-1,k,k-M-1,k,k-M});
  }
 }
 for(int j=0;j<M;j++)for(int i=0;i<M;i++){
  const auto& X=Strips[i];const auto& Z=Strips[j];
  float h=0,dx=0,dy=0;
  for(int n=0;n<int(UE_ARRAY_COUNT(Swell));++n){
   auto& K=Swell[n];auto& u=X.U[n];auto& v=Z.V[n];
   float s=u.S*v.C+u.C*v.S,c=u.C*v.C-u.S*v.S;
   float step=FMath::Max(X.Stride*FMath::Abs(K.Kx),Z.Stride*FMath::Abs(K.Ky));
   float amp=Scale*K.Height*FMath::Clamp(1.7f-step,0.f,1.f);
   h+=amp*(s+.14f*(s*s-.5f));
   float dh=amp*c*(1+.28f*s);dx+=dh*K.Kx;dy+=dh*K.Ky;
  }
  int k=j*M+i;
  Points[k]=FVector(X.X,Z.Y,h);Gradients[k]=FVector2D(dx,dy);
  Masks[k]=FLinearColor(FMath::Clamp((h-58-18*Storm)*.017f,0.f,.85f),0,0,0);
 }
 // Return the first potentially affected vertex on the nonuniform grid.
 auto First=[&](double v,bool horizontal){
  int lo=0,hi=M;
  while(lo<hi){
   const int mid=(lo+hi)/2;
   if((horizontal?Strips[mid].X:Strips[mid].Y)<v)lo=mid+1;else hi=mid;
  }
  return lo;
 };
 enum class EStamp{Wake,Shadow,Jet};
 auto Stamp=[&](FVector Q,float radius,float intensity,EStamp kind=EStamp::Wake){
  if(intensity<.004f)return;
  int x0=First(Q.X-radius,true),y0=First(Q.Y-radius,false);
  const float inv=1.f/(radius*radius);
  for(int j=y0;j<M&&Strips[j].Y<Q.Y+radius;j++)
   for(int i=x0;i<M&&Strips[i].X<Q.X+radius;i++){
    auto& V=Masks[j*M+i];
    const float w=1-float(FVector::DistSquared2D(Points[j*M+i],Q))*inv;
    if(w<=0)continue;
    if(kind==EStamp::Jet)V.A=FMath::Max(V.A,intensity*w*(.55f+.45f*w));
    else{
     float& channel=kind==EStamp::Shadow?V.B:V.G;
     channel=FMath::Max(channel,intensity*w*w);
    }
   }
 };
 Ripples.RemoveAll([T](const FWaterBurst& Wtr){return T-Wtr.Born>3.4f;});
 for(const auto& Burst:Ripples){
  const float age=FMath::Max(0.f,T-Burst.Born);
  const float radius=38+age*(245-26*age);
  const float fade=1-FMath::SmoothStep(.38f,3.4f,age);
  Stamp(Burst.Center,125+age*90,fade*.9f);
  for(int n=0;n<56;n++){
   const float angle=n*(2*PI/56);
   const float irregular=FMath::Sin(angle*5+age)*.043f+FMath::Cos(angle*9)*.026f;
   const FVector radial(FMath::Cos(angle),FMath::Sin(angle),0);
   Stamp(Burst.Center+radial*(radius*(1+irregular)),67+age*12,fade*(.74f+irregular*3));
  }
  const float reach=radius+120;
  const int x0=First(Burst.Center.X-reach,true),y0=First(Burst.Center.Y-reach,false);
  for(int j=y0;j<M&&Strips[j].Y<Burst.Center.Y+reach;j++)
   for(int i=x0;i<M&&Strips[i].X<Burst.Center.X+reach;i++){
    const int k=j*M+i;
    const FVector dir=Points[k]-Burst.Center;
    const float r=dir.Size2D(),u=(r-radius)/49.f;
    if(FMath::Abs(u)>2.4f)continue;
    const float env=fade*FMath::Exp(-u*u);
    Points[k].Z+=env*12*FMath::Cos(u*2);
    Gradients[k]+=FVector2D(dir.X,dir.Y)*(-24*env*(u*FMath::Cos(u*2)+FMath::Sin(u*2))/(49*FMath::Max(1.f,r)));
   }
 }
 for(auto* B:{this,R}){
  if(!B)continue;
  const FVector P=B->GetActorLocation(),Dir=B->GetActorForwardVector(),Side=B->GetActorRightVector();
  const float size=B->Model().Scale;
  const float strength=B->HP?FMath::Min(1.f,FMath::Abs(B->Speed)/1250.f):0.f;
  for(int i=-6;i<=6;++i)Stamp(P+Dir*(100*i*size),355*size,1,EStamp::Shadow);
  // Displacement follows actual motion even when both shafts are in neutral.
  const float sign=B->Speed>=0?1.f:-1.f;
  for(int s:{-1,1})for(int i=0;i<17;i++){
   float aft=i*85.f;
   Stamp(P+Dir*((760-aft)*size*sign)+Side*(s*size*FMath::Min(208.f,48+aft*.34f)),(123+i*4)*size,strength*(1.12f-.04f*i));
  }
  if(strength>.06f&&T>=B->NextWake){
   B->NextWake=T+.05f;
   B->Trail.Add({P-Dir*(675*size*sign),Side,T,strength});
  }
  B->Trail.RemoveAll([T](const FSeaTrace& E){return T-E.Born>7.f||T<E.Born-.25f;});
  for(auto& E:B->Trail){
   float age=FMath::Max(0.f,T-E.Born);
   float power=E.Power*FMath::Square(1-age/7);
   Stamp(E.Center,188+age*62,power*.24f);
   for(int s:{-1,1})Stamp(E.Center+E.Side*(s*(212*size+age*(85+201*E.Power))),131+age*44,power*.93f);
  }
  // Sample both shafts along the travelled path, not just once per rendered frame.
  const FVector stern=P-Dir*((B->Variant==1?765.:735.)*size);
  const float gap=B->Variant==2?109.f:B->Variant==1?70.f:88.f;
  const float elapsed=T-B->LastEmission;
  if(B->LastEmission<0||elapsed<-.25f||elapsed>.35f||FVector::DistSquared2D(stern,B->LastStern)>FMath::Square(950.)){
   B->LastEmission=T-.032f;B->LastStern=stern;B->LastAxis=Dir;
   if(elapsed<-.25f)B->Jets.Reset();
  }
  const int samples=T-B->LastEmission<.019f?0:FMath::Clamp(FMath::CeilToInt((T-B->LastEmission)*25.f),1,12);
  if(samples>0){
   for(int k=1;k<=samples;k++){
    const float f=float(k)/samples;
    const FVector origin=FMath::Lerp(B->LastStern,stern,double(f));
    const FVector axis=FMath::Lerp(B->LastAxis,Dir,double(f)).GetSafeNormal2D();
    const FVector right(-axis.Y,axis.X,0);
    float born=FMath::Lerp(B->LastEmission,T,f);
    for(int s:{-1,1}){
     float load=s<0?B->PortPower:B->StarboardPower;
     if(!B->HP||FMath::Abs(load)<.035f)continue;
     B->Jets.Add({origin+right*(s*gap*size),axis,born,load,born*10.4f+s*1.6f,size,s});
    }
   }
   B->LastEmission=T;B->LastStern=stern;B->LastAxis=Dir;
  }
  B->Jets.RemoveAll([T](const FPropWash& J){return T-J.Born>2.6f+5.4f*FMath::Abs(J.Load);});
  for(const FPropWash& J:B->Jets){
   const float age=FMath::Max(0.f,T-J.Born);
   const float rpm=FMath::Abs(J.Load);
   const float fade=1-age/(2.6f+5.4f*rpm);
   const float travel=(260+680*rpm)*age/(1+.85f*age);
   const bool reverse=J.Load<0;
   // Reverse wash fans out around the transom, then runs along the flanks.
   const float outward=reverse?171*FMath::Min(1.f,travel/205.f)+age*41:age*37;
   const float swirl=FMath::Sin(J.Phase+age*2.7f)*(9+19*age);
   const FVector across(-J.Axis.Y,J.Axis.X,0);
   const FVector center=J.Origin+J.Axis*(reverse?.69f*travel:-travel)+across*((outward*J.Side+swirl)*J.Scale);
   float radius=J.Scale*(63+27*rpm+age*(36+26*rpm))*(1+.09f*FMath::Sin(J.Phase*1.67f));
   float density=FMath::Sqrt(rpm)*fade*fade*(.97f+.13f*FMath::Sin(J.Phase));
   Stamp(center,radius,density,EStamp::Jet);
  }
 }
 if(WashTrial&&T>PreviewAt&&PreviewAt<28){
  int port=0,stbd=0;
  for(const auto& trace:Jets)if(T-trace.Born<.12f){if(trace.Side<0)port++;else stbd++;}
  bool ok=(port>0)==(FMath::Abs(PortPower)>.035f)&&(stbd>0)==(FMath::Abs(StarboardPower)>.035f)&&Jets.Num()<=810;
  UE_LOG(LogTemp,Display,TEXT("WashTrial %.2f engines %.2f %.2f sources %d %d samples %d %s"),T,PortPower,StarboardPower,port,stbd,Jets.Num(),ok?TEXT("PASS"):TEXT("FAIL"));
  FScreenshotRequest::RequestScreenshot(false);PreviewAt+=3;
 }
 if(SeaMID)SeaMID->SetScalarParameterValue(TEXT("SeaSeconds"),T);
 if(!Loaded)Ocean->CreateMeshSection_LinearColor(0,Points,Indices,{},Gradients,Masks,{},false);
 else Ocean->UpdateMeshSection_LinearColor(0,Points,{},Gradients,Masks,{});
 Loaded=true;

}

void ASeaHUD::DrawHUD(){
 if(FParse::Param(FCommandLine::Get(),TEXT("ShorePreview"))||FParse::Param(FCommandLine::Get(),TEXT("FlightTrial")))return;
 auto* B=Cast<ABoat>(GetOwningPawn());if(!B)return;
 if(B->InPort){DrawMenu(B);return;}
 auto* R=B->Rival();float X=Canvas->SizeX*.5f,Y=Canvas->SizeY;
 const FLinearColor Ink(.006f,.021f,.037f,.8f),Ice(.66f,.84f,.89f),Mint(.09f,.89f,.74f),Gold(1,.54f,.145f);
 float s=FMath::Clamp(X/700.f,.78f,1.6f);
 auto Label=[&](FString Msg,float px,float py,float Size,FLinearColor Color){
  float w,h;GetTextSize(Msg,w,h,nullptr,s*Size);
  DrawText(Msg,Color,px-w*.5f,py-h*.5f,nullptr,s*Size);
 };
 if(B->FreeView){
  if(!B->HideGuide){
   DrawRect(Ink,X-406*s,Y-65*s,812*s,42*s);
   Label(TEXT("WASD   Полёт     Q / E   Высота     Shift / Ctrl   Скорость     Колесо   Зум     H   Скрыть     F6   Назад"),X,Y-44*s,1.05f,Ice);
  }
  return;
 }
 Label(TEXT("F6   Камера"),X*2-85*s,32*s,1.04f,Ice);
 if(B->CanShowSoloGuide(R)){
  float g=FMath::Min(s,FMath::Min(2*X/860.f,Y/480.f));
  float gx=20*g,gy=81*g,gw=287*g,gh=(B->ShowSoloGuide?133.f:30.f)*g;
  auto GuideText=[&](const TCHAR* Msg,float y,float Scale,FLinearColor Color){
   DrawText(Msg,Color,gx+12*g,gy+y*g,nullptr,g*Scale);
  };
  DrawRect(Ink,gx,gy,gw,gh);
  DrawRect(Mint,gx,gy,2*g,gh);
  if(B->ShowSoloGuide){
   GuideText(TEXT("Тренировка: выиграйте дуэль"),7,1.07f,Mint);
   GuideText(TEXT("W/S  Ход     A/D  Поворот"),32,1.f,Ice);
   GuideText(TEXT("Пробел  Огонь     M  Карта"),55,1.f,Ice);
   GuideText(TEXT("R  Аварийная помпа"),78,1.f,Ice);
   GuideText(TEXT("H  Скрыть     Esc  В порт"),104,1.f,Ice);
  }else GuideText(TEXT("H  Подсказка по управлению"),6,1.f,Ice);
 }
 float left=28*s,base=Y-28*s;
 DrawRect(Ink,left,base-171*s,235*s,55*s);
 if(B->Walking){
  Label(B->InsideCabin()?TEXT("WASD    Рубка"):TEXT("WASD    Палуба"),left+116*s,base-156*s,1.08f,Ice);
  const TCHAR* NearHint=!B->NearDoor()?TEXT("Shift    Быстрый шаг"):B->InDoorway()?TEXT("Проход занят"):B->DoorOpen?TEXT("G    Закрыть дверь"):TEXT("G    Открыть дверь");
  Label(NearHint,left+116*s,base-132*s,1.04f,Ice);
 }else for(int i=0;i<2;++i){
  float p=i?B->StarboardPower:B->PortPower;
  int value=FMath::RoundToInt(100*p);
  float row=base-(156-24*i)*s;
  auto tint=i?Mint:FLinearColor(1,.26f,.16f);
  DrawRect(tint,left,row-9*s,3*s,18*s);
  Label(i?TEXT("E / X"):TEXT("Q / Z"),left+32*s,row,1.f,Ice);
  DrawRect(FLinearColor(.06,.14,.18),left+61*s,row-3*s,104*s,6*s);
  DrawRect(tint,left+(113+52*FMath::Min(p,0.f))*s,row-3*s,52*s*FMath::Abs(p),6*s);
  DrawRect(Ice,left+112*s,row-5*s,2*s,10*s);
  Label(value?FString::Printf(TEXT("%+d%%"),value):FString(TEXT("N")),left+199*s,row,1.04f,value?tint:Ice);
 }
 DrawRect(Ink,left,base-81*s,235*s,81*s);
 DrawRect(Mint,left,base-81*s,3*s,81*s);
 Label(B->Model().Name,left+57*s,base-57*s,1.38f,FLinearColor::White);
 Label(FString::Printf(TEXT("%.1f kn"),B->Speed*.01944),left+184*s,base-57*s,1.36f,Ice);
 for(int j=0;j<10;j++)DrawRect(j*10<B->HealthPercent()?(B->HealthPercent()>30?Mint:Gold):FLinearColor(.12f,.18f,.21f),left+(18+16*j)*s,base-27*s,13*s,6*s);
 Label(FString::Printf(TEXT("%d%%"),B->HealthPercent()),left+201*s,base-25*s,1.05f,Ice);
 if(B->HealthPercent()<=80||B->Flood>0){
  float t=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
  float cx=2*X-left-120*s;
  DrawRect(Ink,cx-120*s,base-81*s,240*s,81*s);
  const FLinearColor Red(1,.19f,.048f);
  FString condition=!B->HP?(B->SinkProgress(t)<1?TEXT("SINKING"):TEXT("SUNK")):
    B->Pumping(t)?TEXT("PUMP ON"):B->Heat>0?TEXT("FIRE"):B->HealthPercent()<70?TEXT("LEAK"):TEXT("DAMAGE");
  Label(condition,cx-61*s,base-59*s,1.22f,B->Heat>0||!B->HP?Red:Gold);
  Label(FString::Printf(TEXT("WATER %.0f%%"),100*FMath::Lerp(B->Flood,1.f,B->SinkProgress(t))),cx+50*s,base-59*s,1.08f,Ice);
  DrawRect(FLinearColor(.07f,.16f,.19f),cx-103*s,base-43*s,206*s,4*s);
  DrawRect(B->Flood>.72f?Red:Mint,cx-103*s,base-43*s,206*s*FMath::Lerp(B->Flood,1.f,B->SinkProgress(t)),4*s);
  if(B->HP&&(B->Heat>0||B->Flood>.001f||B->PumpReady>t))
   Label(B->PumpReady>t?FString::Printf(TEXT("R   /   %.0f s"),FMath::CeilToFloat(B->PumpReady-t)):FString(TEXT("R   /   DAMAGE CONTROL")),cx,base-21*s,1.05f,Ice);
 }
 if(B->ShowChart&&B->Chart){
  float side=FMath::Min(454*s,Y*.63f),top=(Y-side)*.5f;
  DrawRect(Ink,X-side/2-5,top-5,side+10,side+10);
  DrawTextureSimple(B->Chart,X-side/2,top,side/512);
  for(int j=-3;j<=3;j++){
   float z=side*j*500/4096;
   DrawLine(X+z,top,X+z,top+side,FLinearColor(.034f,.096f,.12f,.4f));
   DrawLine(X-side/2,Y/2+z,X+side/2,Y/2+z,FLinearColor(.034f,.096f,.12f,.4f));
  }
  for(ABoat* unit:{R,B})if(unit){
   auto p=unit->GetActorLocation(),u=unit->GetActorForwardVector();
   float x=X+p.Y*side/409600,y=Y*.5f-p.X*side/409600;
   auto color=unit==B?Mint:Gold;
   DrawRect(color,x-3,y-3,6,6);DrawLine(x,y,x+13*u.Y,y-13*u.X,color,2);
  }
  Label(TEXT("N"),X,top+14,1.15f,Ice);
  DrawRect(Ink,X-side/2,top+side,side,34*s);
  Label(B->Model().Name,X-side*.38f,top+side+16*s,1.05f,Mint);
  Label(TEXT("500 m / GRID    [M]"),X,top+side+16*s,1.05f,Ice);
  Label(TEXT("RIVAL"),X+side*.38f,top+side+16*s,1.05f,Gold);
 }
 else if(ABoat::Limit-B->GetActorLocation().Size2D()<6500)
  Label(TEXT("MAP LIMIT   /   M"),X,Y-106*s,1.2f,Gold);
 else if(ABoat::Clearance(B->GetActorLocation(),B->GetActorForwardVector())<2300)
  Label(TEXT("SHALLOW WATER   /   M"),X,Y-106*s,1.2f,Gold);
 else Label(B->Walking?TEXT("F    К штурвалу"):B->BridgeView?TEXT("C VIEW   V NAV   F Встать"):TEXT("M MAP   C VIEW   F Палуба"),left+116*s,base-97*s,1.06f,Ice);
 if(!R){Label(TEXT("WAITING FOR PLAYER"),X,48*s,1.4f,Ice);return;}
 FVector Q=R->GetActorLocation()-B->GetActorLocation();
 float A=FRotator::NormalizeAxis(Q.Rotation().Yaw-B->GetActorRotation().Yaw);
 bool Lock=FMath::Abs(A)<7&&Q.Size()<18000&&ABoat::OpenWater(B->GetActorLocation(),R->GetActorLocation());
 DrawRect(Ink,X-139*s,22*s,278*s,49*s);
 if(B->CanReplaySolo(R)){
  const TCHAR* Result=B->HP>0?TEXT("Победа"):R->HP>0?TEXT("Поражение"):TEXT("Ничья");
  Label(Result,X,36*s,1.4f,Gold);
  Label(TEXT("Enter  Реванш   /   Esc  В порт"),X,58*s,1.f,Ice);
 }
 else if(!B->HP||!R->HP)Label(!B->HP?TEXT("DEFEAT"):TEXT("VICTORY"),X,46*s,1.6f,Gold);
 else{
  Label(FString::Printf(TEXT("%+.0f°"),A),X-95*s,45*s,1.25f,Ice);
  Label(FString::Printf(TEXT("%.0f m"),Q.Size()/100),X,45*s,1.52f,Lock?Gold:FLinearColor::White);
  Label(FString::Printf(TEXT("%d HP"),R->HP),X+94*s,45*s,1.15f,Ice);
  DrawRect(Lock?Gold:Ice,X-139*s,69*s,2*s*1.39f*R->HealthPercent(),2*s);
 }
 auto* G=GetWorld()->GetGameState();if(!G)return;
 if(!B->ShowChart){
  auto Notice=[&](ABoat* Ship,float y,FLinearColor tint,const TCHAR* prefix){
   if(Ship->Scars.IsEmpty())return;
   const auto& scar=Ship->Scars.Last();
   if(G->GetServerWorldTimeSeconds()-scar.Time>2.f)return;
   DrawRect(Ink,X-155*s,y-15*s,310*s,30*s);
   Label(FString::Printf(TEXT("%s  ·  %s  −%d HP"),prefix,Ship->ZoneLabel(scar.Point),int(scar.Loss)),X,y,1.08f,tint);
  };
  Notice(R,94*s,Mint,TEXT("Попадание"));
  Notice(B,128*s,Gold,TEXT("Ваш корабль"));
 }
 if(B->HP&&R->HP&&!B->ShowChart&&!B->Walking){
  float charge=FMath::Clamp((G->GetServerWorldTimeSeconds()-B->Flash)/B->PulseDelay(),0.f,1.f);
  DrawRect(Ink,X-102*s,Y-76*s,204*s,47*s);
  Label(B->PulseName(),X-44*s,Y-55*s,1.24f,Ice);
  Label(charge>=1?FString(TEXT("ЛКМ")):FString::Printf(TEXT("%.1f с"),(1-charge)*B->PulseDelay()),X+60*s,Y-55*s,1.14f,charge>=1?Mint:Gold);
  DrawRect(charge>=1?Mint:Gold,X-102*s,Y-33*s,204*s*charge,4*s);
 }
}






void ABoat::TrialFleet(){
 int saved=Variant;
 for(int k=0;k<3;k++){
  Choose(k);
  SetActorLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
  PortThrottle=StarboardThrottle=1;PortPower=StarboardPower=RudderRate=Speed=Turn=0;Momentum=Attitude=Response=FVector::ZeroVector;
  for(int i=0;i<1200;i++)MoveVessel(1.f/60,i/60.f,0,nullptr);
  float knots=Speed*.01944f;
  Turn=1;
  for(int i=0;i<150;i++)MoveVessel(1.f/60,20+i/60.f,0,nullptr);
  bool ok=FMath::Abs(knots-Model().Knots())<1.6f&&FMath::Abs(RudderRate-Model().Helm)<2&&HealthPercent()==100;
  UE_LOG(LogTemp,Display,TEXT("FleetTrial %s speed=%.1f rate=%.1f HP=%d %s"),Model().Asset,knots,RudderRate,HP,ok?TEXT("PASS"):TEXT("FAIL"));
 }
 Choose(saved);SetActorLocationAndRotation(FVector::ZeroVector,FRotator(0,-84,0));
 PortThrottle=StarboardThrottle=PortPower=StarboardPower=RudderRate=Speed=Turn=0;Momentum=Attitude=Response=FVector::ZeroVector;
}
