#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"

FVector ABoat::PulseOrigin()const{
 FVector local=Variant==1?FVector(606,0,178):Variant==2?FVector(689,0,332):FVector(648,0,240);
 return Hull->GetComponentTransform().TransformPosition(local);
}

void ABoat::UpdatePulse(float T){
 float age=T-Flash;
 if(age<0||age>.115f||InPort){
  if(PulseFX->GetNumSections()){PulseFX->ClearAllMeshSections();PulseLight->SetIntensity(0);}
  return;
 }
 const FVector start=PulseOrigin(),end=FlightA.Born>FlightB.Born?FlightA.To:FlightB.To;
 const FVector axis=(end-start).GetSafeNormal();
 FVector u,v;axis.FindBestAxisVectors(u,v);
 float fade=1-age/.115f;
 FLinearColor tint(1,.42,.065);
 PulseLight->SetWorldLocation(start);PulseLight->SetLightColor(tint);PulseLight->SetIntensity(26000*fade);
 TArray<FVector> P,N;TArray<FLinearColor> C;TArray<int32>I;
 auto tube=[&](FVector a,FVector b,float r,float r2){
  int base=P.Num();
  for(int j=0;j<12;j++){
   FVector normal=u*FMath::Cos(j*PI/6)+v*FMath::Sin(j*PI/6);
   P.Add(a+normal*r);P.Add(b+normal*r2);
   for(int k=0;k<2;k++){
    N.Add(normal);FLinearColor col=tint;col.A=5/255.f;C.Add(col);
   }
   int x=base+2*j,y=base+2*((j+1)%12);
   I.Append({x,y,x+1,y,y+1,x+1,x+1,y,x,x+1,y+1,y});
  }
 };
 float w=(Variant==1?6.f:Variant==2?16.f:10.f)*fade;
 tube(start,start+axis*36,1.4*w,2.3*w);
 tube(start+axis*36,start+axis*89,2.3*w,.05*w);
 for(int j=0;j<9;j++){
  const FVector offset=u*FMath::Cos(j*2.4f)+v*FMath::Sin(j*2.4f);
  const FVector center=start+axis*(54+age*310)+offset*(16+age*245);
  tube(center,center+offset*18+axis*36,w*.54,.12);
 }
 PulseFX->CreateMeshSection_LinearColor(0,P,I,N,{},C,{},false);
}

void ABoat::AnimateRound(float T){
 DrawFlight(FlightA,RoundFX,T);
 DrawFlight(FlightB,SecondFX,T);
}
void ABoat::DrawFlight(const FDeckFlight& shot,UProceduralMeshComponent* Ball,float T){
 const float age=T-shot.Born;
 const bool active=!InPort&&age>=0&&age<shot.Duration;
 if(Ball->IsVisible()!=active)Ball->SetVisibility(active);
 if(!active)return;
 if(!Ball->GetNumSections()){
  TArray<FVector> P,N;TArray<FLinearColor> C;TArray<int32>I;
  constexpr int Columns=32,Rows=20;
  for(int j=0;j<=Rows;j++)for(int i=0;i<Columns;i++){
   double a=2*PI*i/Columns,b=PI*j/Rows;
   FVector n(FMath::Cos(a)*FMath::Sin(b),FMath::Sin(a)*FMath::Sin(b),FMath::Cos(b));
   P.Add(n);N.Add(n);
   C.Add(FLinearColor(.027f,.032f,.037f,16.f/255.f));
   if(j<Rows){
    int x=j*Columns+i,y=j*Columns+(i+1)%Columns;
    if(j>0)I.Append({x,y,x+Columns});
    if(j<Rows-1)I.Append({y,y+Columns,x+Columns});
   }
  }
  Ball->CreateMeshSection_LinearColor(0,P,I,N,{},C,{},false);
  Ball->SetWorldScale3D(FVector(14*Model().Scale));
 }
 const float u=age/shot.Duration;
 const double blend=u*(.26+.74*FMath::SmoothStep(0.f,.32f,u));
 FVector end=shot.To;
 if(!shot.Contact)end.Z=SurfaceZ(end,shot.Born+shot.Duration);
 if(shot.Contact)if(auto* other=Rival())end=other->WorldMark(shot);
 FVector pos=FMath::Lerp(FVector(shot.From),end,blend);
 pos.Z+=4*blend*(1-blend)*FMath::Min(475.,.045*FVector::Dist2D(shot.From,end));
 Ball->SetWorldLocationAndRotation(pos,FRotator(age*740,age*180,0));
}
