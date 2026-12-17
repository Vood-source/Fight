#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraTypes.h"

void ABoat::UpdateWeather(float D,float T,float Storm,ABoat* Other){
 constexpr int RainCount=3900,Capacity=RainCount+2200;
 FMinimalViewInfo Camera;
 CalcCamera(D,Camera);
 const FVector Eye=Camera.Location;
 const FVector Forward=Camera.Rotation.Vector();
 const FVector Right=FRotationMatrix(Camera.Rotation).GetUnitAxis(EAxis::Y);
 const FVector Up=Forward.Cross(Right);
 if(!Loaded){
  BuildCoast();
  // A camera-centred sky box, shaded entirely by the viewing direction.
  TArray<FVector> Corners;
  for(int i=0;i<8;i++)Corners.Emplace(i&1?600000:-600000,i&2?600000:-600000,i&4?600000:-600000);
  TArray<int32> Faces={0,1,3,0,3,2,4,6,7,4,7,5,0,4,5,0,5,1,2,3,7,2,7,6,0,2,6,0,6,4,1,5,7,1,7,3};
  Fog->SetFogCutoffDistance(495000.f);
  Sky->CreateMeshSection_LinearColor(0,Corners,Faces,{},{},{},{},false);
  SkyMID=Sky->CreateDynamicMaterialInstance(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/CloudBank.CloudBank")));
  Drops->SetMaterial(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Mist.Mist")));
  FXPoints.SetNumZeroed(Capacity*4);
  FXColors.SetNumZeroed(Capacity*4);
  for(int i=0;i<Capacity*4;i+=4){
   FXUV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
   FXIndices.Append({i,i+1,i+2,i,i+2,i+3});
  }
 }
 Sky->SetWorldLocation(Eye);
 if(SkyMID){
  SkyMID->SetScalarParameterValue(TEXT("SeaSeconds"),T);
  SkyMID->SetScalarParameterValue(TEXT("Weather"),Storm);
 }
 if(SeaMID)SeaMID->SetScalarParameterValue(TEXT("Weather"),Storm);
 Sun->GetLightComponent()->SetIntensity(5.f-3.85f*Storm);
 Sun->GetLightComponent()->SetLightColor(FLinearColor(1-.24f*Storm,.81f+.06f*Storm,.62f+.38f*Storm));
 Fog->SetFogDensity(.008f+.051f*Storm);
 Fog->SetStartDistance(5500-4350*Storm);
 Fog->SetFogInscatteringColor(FLinearColor(.65f-.555f*Storm,.46f-.325f*Storm,.345f-.175f*Storm));
 int k=0;
 auto Draw=[&](FVector P,FVector X,FVector Z,float Alpha){
  if(k>=Capacity*4||Alpha<=.005f)return;
  FXPoints[k]=P-X-Z;FXPoints[k+1]=P+X-Z;FXPoints[k+2]=P+X+Z;FXPoints[k+3]=P-X+Z;
  FLinearColor C(.74f-.31f*Storm,.88f-.35f*Storm,.99f-.37f*Storm,Alpha);
  for(int a=0;a<4;a++)FXColors[k++]=C;
 };
 // Repeat a fixed volume in world space so turning the camera never rotates the rain.
 float Rain=FMath::SmoothStep(.25f,.93f,Storm);
 FRandomStream Seeds(7301);
 const FVector Center=Eye+Forward*1000;
 auto Wrap=[](double x,double size){return x-size*FMath::FloorToDouble(x/size+.5);};
 for(int i=0;i<int(Rain*RainCount);i++){
  FVector Vel(355,202,-1770-420*Seeds.FRand());
  FVector Q=Vel*T-Center;
  Q.X=Wrap(Q.X+Seeds.FRand()*4200,4200);
  Q.Y=Wrap(Q.Y+Seeds.FRand()*4200,4200);
  Q.Z=Wrap(Q.Z+Seeds.FRand()*2700,2700);
  FVector P=Q+Center;
  float depth=(P-Eye).Dot(Forward);
  if(depth<55||P.Z<15||FMath::Abs((P-Eye).Dot(Right))>depth||FMath::Abs((P-Eye).Dot(Up))>depth*.68)continue;
  float fade=FMath::SmoothStep(55.f,260.f,depth)*(1-FMath::SmoothStep(1300.f,2050.f,depth));
  Draw(P,Right*(.69+depth*.00125),Vel*.015f,.58f*fade*Rain);
 }
 // Drops leave each bow in world space and retain part of the vessel's velocity.
 for(auto* B:{this,Other}){
  if(!B||B->HP<=0)continue;
  float speed=FMath::Clamp(B->Speed/1380.f,0.f,1.f);
  FVector F=B->GetActorForwardVector(),Y=B->GetActorRightVector();
  float impact=.63f+.37f*FMath::Sin(5*T+B->Slot*4.f);
  B->SprayBudget+=FMath::Min(D,.07f)*speed*(490+640*Storm)*(1+impact);
  while(B->SprayBudget>=1){
   B->SprayBudget-=1;
   if(Spray.Num()>=2150)break;
   float s=WeatherRandom.FRand()>.5f?1.f:-1.f;
   float r=WeatherRandom.FRand(),h=WeatherRandom.FRand();
   FVector P=B->Hull->GetComponentTransform().TransformPosition(FVector(720-350*r,s*(76+105*r),18));
   FVector V=F*(B->Speed*(.67-.32*r+.24*WeatherRandom.FRand()))+Y*(s*(165+365*h)*speed);
   V.Z=(110+WeatherRandom.FRand()*415)*(speed+.22f*Storm)*(.65+.57*impact);
   bool mist=WeatherRandom.FRand()<.22f;
   Spray.Add({P,V,.39f+.42f*h,mist?19+24*r:2+6*r,mist?.17f:.77f});
  }
 }
 for(int i=Spray.Num()-1;i>=0;--i){
  auto& E=Spray[i];E.Life-=D;
  E.V.Z-=981*D;E.P+=E.V*D;
  if(E.Life<=0||E.P.Z< -180){Spray.RemoveAtSwap(i,1,EAllowShrinking::No);continue;}
  Draw(E.P,Right*E.Size,Up*E.Size+E.V*.0028,E.Opacity*FMath::Min(1.f,E.Life*5));
 }
 for(int i=k;i<FXPoints.Num();i++)FXPoints[i]=Eye;
 if(!Loaded)Drops->CreateMeshSection_LinearColor(0,FXPoints,FXIndices,{},FXUV,FXColors,{},false);
 else Drops->UpdateMeshSection_LinearColor(0,FXPoints,{},FXUV,FXColors,{});
}

