#include "Sea.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraTypes.h"
#include "ProceduralMeshComponent.h"

namespace {
 // Rail offsets in hull space, with clearance for the camera.
 double Rail(int Ship,double X){
  static const FVector2D Vega[]={{-670,128},{-600,146},{-475,154},{120,154},{360,141},{470,122},{590,94},{690,56}};
  static const FVector2D Strizh[]={{-680,117},{-610,134},{-230,141},{105,134},{422,104},{620,63}};
  static const FVector2D Nord[]={{-704,137},{-653,165},{-450,172},{350,172},{578,152},{711,101}};
  auto Curve=[X](auto& P){
   for(int i=1;i<UE_ARRAY_COUNT(P);++i)
    if(X<=P[i].X)return FMath::Lerp(P[i-1].Y,P[i].Y,(X-P[i-1].X)/(P[i].X-P[i-1].X));
   return P[UE_ARRAY_COUNT(P)-1].Y;
  };
  return Ship==1?Curve(Strizh):Ship==2?Curve(Nord):Curve(Vega);
 }
 struct FPassage {
  double Start,Landing,Rear,Helm,HalfWidth,Sole,Eye;
 };
 FPassage Passage(int Ship){
  if(Ship==1)return {-439,-426,-310,54,70,99,111};
  if(Ship==2)return {-410,-250,51,243,87,316,110};
  return {-325,-245,-102,153,72,220,129};
 }
 bool ClearDeck(int Ship,double X,double Y){
  const double A=FMath::Abs(Y);
  auto Block=[=](double Rear,double Front,double Inside,double Outside){
   return X>Rear&&X<Front&&A>Inside&&A<Outside;
  };
  const auto P=Passage(Ship);
  if(X>P.Start&&X<P.Rear&&A<=26)return true;
  if(X>=P.Rear&&X<=P.Helm-38&&A<=P.HalfWidth){
   const double LocalX=X-P.Helm;
   if(A>25){
    if(Ship==1&&((LocalX>-348&&LocalX<-258)||(LocalX>-225&&LocalX<-136)))return false;
    if(Ship!=1&&LocalX>-193&&LocalX<-104)return false;
   }
   return true;
  }
  if(Ship==1){
   return X>=-680&&X<=616&&!Block(-439,202,-1,121)&&!Block(202,356,-1,81)
    &&!Block(-677,-495,11,128)&&!Block(414,568,-1,58);
  }
  if(Ship==2){
   return X>=-704&&X<=700&&!Block(-263,416,-1,164)&&!Block(-676,-462,16,152)
    &&!Block(-426,-377,115,159)&&!Block(-410,-263,24,142)&&!Block(453,638,-1,73);
  }
  return X>=-670&&X<=683&&!Block(-325,-293,24,47)&&!Block(-293,333,-1,140)&&!Block(-572,-338,32,144)
   &&!Block(-640,-562,22,105)&&!Block(432,600,-1,68);
 }
}
bool ABoat::NearDoor()const{
 return Walking&&FMath::Abs(DeckPoint.X-DoorX())<125&&FMath::Abs(DeckPoint.Y)<65;
}
bool ABoat::InDoorway()const{
 return NearDoor()&&FMath::Abs(DeckPoint.X-DoorX())<28;
}
void ABoat::SetDoorOpen_Implementation(bool Open){
 if(HP<=0||InPort)return;
 DoorOpen=Open;
 ForceNetUpdate();
}
void ABoat::ToggleDoor(){
 if(NearDoor()&&!InDoorway())SetDoorOpen(!DoorOpen);
}
void ABoat::UpdateDoor(float D){
 // Keep the doorway clear if a delayed network update arrives mid-step.
 const bool Open=DoorOpen||InDoorway();
 DoorProgress=FMath::FInterpConstantTo(DoorProgress,Open?1.f:0.f,D,1.55f);
 const float Slide=44.f*FMath::SmoothStep(0.f,1.f,DoorProgress);
 PortDoor->SetRelativeLocation(FVector(0,-Slide,0));
 StarboardDoor->SetRelativeLocation(FVector(0,Slide,0));
}
void ABoat::SetWalking(bool Enable){
 Walking=Enable;
 BridgeView=Enable?false:ReturnBridge;
 LookYaw=0;LookPitch=-14;PlotFocus=0;Send=0;
 if(!Enable)return;
 ShowChart=false;
 DeckPoint=FVector2D(Variant==1?-475:Variant==2?-445:-334,0);
 if(ReturnBridge)DeckPoint=FVector2D(HelmOrigin().X-91,0);
 LookPitch=ReturnBridge?-14:-6;
 StepPhase=0;Bob=0;LeftStep=false;
}
EStepFloor ABoat::StepFloor()const{
 const auto P=Passage(Variant);
 if(InPassage()){
  if(Variant==1&&DeckPoint.X>=P.Landing)return EStepFloor::Liner;
  if(Variant!=1&&DeckPoint.X<P.Landing)return EStepFloor::Stairs;
  if(Variant!=1)return InsideCabin()?EStepFloor::CabinWood:EStepFloor::Planks;
 }
 return Variant==2?EStepFloor::Steel:EStepFloor::Planks;
}
void ABoat::WalkDeck(float D,float Forward,float Right,bool Quick){
 const FVector2D Move=FVector2D(Forward,Right).GetSafeNormal().GetRotated(LookYaw);
 const double Pace=InPassage()?(Quick?140.:90.):(Quick?305.:168.);
 const double Distance=FMath::Min(D,.12f)*Pace/Model().Scale;
 const int Count=FMath::Max(1,FMath::CeilToInt(Distance/3.));
 const FVector2D Delta=Move*(Distance/Count);
 const FVector2D Start=DeckPoint;
 for(int i=0;i<Count;++i){
  auto Try=[&](double X,double Y){
   const double Limit=Rail(Variant,X);
   Y=FMath::Clamp(Y,-Limit,Limit);
   if(FMath::Abs(X-DoorX())<28&&FMath::Abs(Y)<94&&!InDoorway()&&(!DoorOpen||DoorProgress<.94f))return;
   if(ClearDeck(Variant,X,Y))DeckPoint={X,Y};
  };
  // Follow the widening side passage on the way back from the bow.
  double Y=DeckPoint.Y;
  if(Delta.X<0&&DeckPoint.X>0&&FMath::Abs(Y)>Rail(Variant,DeckPoint.X)-4)
   Y=FMath::Sign(Y)*Rail(Variant,DeckPoint.X+Delta.X);
  Try(DeckPoint.X+Delta.X,Y);
  Try(DeckPoint.X,DeckPoint.Y+Delta.Y);
 }
 const double Travel=(DeckPoint-Start).Size()*Model().Scale;
 // One contact at the bottom of each bob cycle. Use hull-local displacement
 // so neither the ship's motion nor holding a key against a wall makes sound.
 if(Travel>.001){
  const auto Floor=StepFloor();
  const double Stride=Floor==EStepFloor::Stairs?(Quick?42.:35.):
    InPassage()?(Quick?61.:49.):(Quick?96.:73.);
  StepPhase+=float(Travel/Stride);
  if(StepPhase>=.5f){
   StepPhase-=1.f;
   LeftStep=!LeftStep;
   PlayStep(Floor,Quick,LeftStep);
  }
 }
 Bob=FMath::FInterpTo(Bob,Travel>.01?1.f:0.f,D,12.f);
}
bool ABoat::InPassage()const{
 const auto P=Passage(Variant);
 return Walking&&DeckPoint.X>P.Start&&DeckPoint.X<=P.Helm-38&&FMath::Abs(DeckPoint.Y)<=(DeckPoint.X<P.Rear?26.:P.HalfWidth);
}
bool ABoat::InsideCabin()const{
 return InPassage()&&DeckPoint.X>=(Variant==1?-350.:Variant==2?23.:-133.);
}
void ABoat::DeckCamera(FMinimalViewInfo& Out)const{
 const double X=DeckPoint.X;
 const double Rise=FMath::Square(FMath::Max(0.,(X-390.)/410.))*(Variant==1?33:Variant==2?44:37);
 const double Floor=(Variant==1?99:Variant==2?162:135)+Rise;
 const auto P=Passage(Variant);
 const double Blend=InPassage()?FMath::SmoothStep(P.Start,Variant==1?-346.:P.Landing,X):0.;
 const double Z=FMath::Lerp(Floor+163/Model().Scale,P.Sole+P.Eye,Blend);
 const auto& Pose=Hull->GetComponentTransform();
 Out.Location=Pose.TransformPosition(FVector(X,DeckPoint.Y,Z+Bob*1.4*FMath::Cos(2.f*PI*StepPhase)));
 Out.Rotation=(Pose.GetRotation()*FRotator(LookPitch,LookYaw,0).Quaternion()).Rotator();
 Out.FOV=92;
}
