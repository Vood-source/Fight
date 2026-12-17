#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/Material.h"
#include "Camera/CameraTypes.h"
#include "UnrealClient.h"

void ABoat::Pump_Implementation(){
 float T=GetWorld()->GetTimeSeconds();
 auto* R=Rival();
 if(!HP||!R||!R->HP||PumpReady>T||(Heat<=0&&Flood<=.001f))return;
 Heat=0;PumpReady=T+30;
 ForceNetUpdate();
}
void ABoat::LoseHull(int Amount,float T){
 if(!HasAuthority()||HP<=0)return;
 HP=FMath::Max(0,HP-Amount);
 if(Scars.IsEmpty())DamageSide=Slot?-1.f:1.f;
 if(HealthPercent()<=60&&!Pumping(T))Heat=FMath::Max(Heat,1-HealthPercent()*.009f);
 if(HP==0){
  SunkAt=T;
  Speed=RudderRate=PortPower=StarboardPower=0;
  Momentum=FVector::ZeroVector;
 }
 ForceNetUpdate();
}
void ABoat::DamageTick(float D,float T,ABoat* Other){
 if(!HasAuthority()||!Other)return;
 if(!HP||!Other->HP){
  Speed=RudderRate=PortPower=StarboardPower=0;
  Momentum=FVector::ZeroVector;
  if(!HP)Heat=FMath::Max(0.f,Heat-D*.46f);
  return;
 }
 if(Bot&&Heat>.5f&&Flood>.08f)Pump_Implementation();
 float leak=FMath::Max(0,70-HealthPercent())*.00061f+Heat*.012f;
 Flood=FMath::Clamp(Flood+D*(Pumping(T)?-.092f:leak),0.f,1.f);
 if(Flood>=1)LoseHull(HP,T);
}
// The arcade hit flag has no triangle contact. Resolve the zone once
// on the server and keep the same local point as the vessel rocks and turns.
FVector ABoat::SelectMark(FVector Source,float Born)const{
 const FVector view=GetActorTransform().InverseTransformPosition(Source).GetSafeNormal2D();
 const bool fast=Variant==1,tug=Variant==2;
 const float deck=fast?99.f:tug?162.f:135.f;
 const float side=view.Y<0?-1.f:1.f;
 FRandomStream rng(FMath::RoundToInt(Born*1000)+Slot*31);
 const float band=rng.FRand();
 if(band<.2f){
  if(view.X>.65)return FVector(fast?151:tug?330:237,side*46,HelmOrigin().Z+37);
  if(view.X<-.65)return FVector(fast?-345:tug?19:-137,side*57,HelmOrigin().Z+33);
  return FVector(fast?-112:tug?161:35,side*(fast?99:tug?125:109),HelmOrigin().Z+35);
 }
 if(band<.44f){
  if(view.X>.65)return FVector(fast?379:445,side*(fast?76:94),deck+2);
  if(view.X<-.65)return FVector(-452,side*14,deck+2);
  return FVector(75,side*(fast?136:tug?171:148),deck+2);
 }
 const float height=rng.FRandRange(.59f,.9f)*deck;
 if(view.X>.65)return FVector(fast?666:702,side*(fast?58:tug?126:74),height+19);
 if(view.X<-.65)return FVector(tug?-739:-715,side*rng.FRandRange(25,102),height);
 return FVector(rng.FRandRange(-245,160),side*(fast?155:tug?196:178),height);
}
FVector ABoat::WorldMark(const FDeckFlight& Shot)const{
 return Hull->GetComponentTransform().TransformPosition(Shot.Mark);
}
EImpactTone ABoat::ToneAt(FVector Mark)const{
 const double deck=Variant==1?99.:Variant==2?162.:135.;
 if(Mark.Z>deck+55)return EImpactTone::Bridge;
 if(FMath::Abs(Mark.X)<600&&Mark.Z>=deck)return Variant==2?EImpactTone::Steel:EImpactTone::Wood;
 if(Mark.X>=600)return EImpactTone::Bow;
 if(Mark.X<=-600)return EImpactTone::Stern;
 return EImpactTone::Side;
}
void ABoat::Splash(FVector Point,float Born,float Now,float Storm){
 const float lag=FMath::Max(0.f,Now-Born);
 if(lag>3.4f)return;
 Point.Z=SurfaceZ(Point,Born);
 Ripples.Add({Point,Born});
 if(lag>1.3f)return;
 FRandomStream random(FMath::RoundToInt(Born*1000)+int(Point.X));
 auto rnd=[&](){return random.FRand();};
 // Dense rising core, outward crown, droplets and wind-blown mist.
 for(int i=0;i<216&&Puffs.Num()<940;i++){
  const float angle=i*2.39996f+rnd()*.16f;
  const FVector radial(FMath::Cos(angle),FMath::Sin(angle),0);
  const int kind=i<32?4:i<82?5:i<193?6:7;
  const float speed=kind==4?42+101*rnd():kind==5?145+135*rnd():95+245*rnd();
  const float rise=kind==4?510+350*rnd():kind==5?245+210*rnd():kind==6?270+680*rnd():110+185*rnd();
  const float r=kind==4?16+24*rnd():kind==5?13+20*rnd():kind==6?2.8f+5.6f*rnd():34+52*rnd();
  const float life=kind==7?1.2f+.62f*rnd():kind==6?2.f:kind==4?.78f+.52f*rnd():.72f;
  if(lag>=life)continue;
  const FVector wind(48+Storm*138,23+Storm*97,0);
  const FVector vel=radial*speed+FVector(0,0,rise)+wind*(kind==7?1.2:.17);
  const double gravity=kind==7?335.:980.;
  FVector pos=Point+radial*(5+14*rnd())+FVector(0,0,9)+vel*lag-FVector(0,0,.5*gravity*lag*lag);
  Puffs.Add({pos,vel-FVector(0,0,gravity*lag),lag,life,r,kind});
 }
}
void ABoat::UpdatePlume(float D,float T,float Storm,ABoat* Other){
 if(!Loaded)Plume->SetMaterial(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Ember.Ember")));
 FMinimalViewInfo Camera;CalcCamera(D,Camera);
 FVector Right=FRotationMatrix(Camera.Rotation).GetUnitAxis(EAxis::Y);
 FVector Up=FRotationMatrix(Camera.Rotation).GetUnitAxis(EAxis::Z);
 auto randf=[&](){return PlumeRandom.FRand();};
 for(auto* B:{this,Other}){
  if(!B)continue;
  float burn=B->Heat;
  float smoke=B->HealthPercent()<=80?(.29f+.71f*burn)*(1-FMath::SmoothStep(.08f,.41f,B->SinkProgress(T))):0.f;
  if(B->PumpReady>0&&B->HP&&burn==0)smoke=.07f;
  B->Glow->SetIntensity(burn*(9400+2400*FMath::Sin(T*22.f)));
  if(B->Flash>B->LastBurst&&T-B->Flash<.45f){
   B->LastBurst=B->Flash;
   const FVector focus=B->PulseOrigin(),dir=B->GetActorForwardVector();
   const float scale=B->Variant==1?.76f:B->Variant==2?1.24f:1.f;
   for(int j=0;j<52&&Puffs.Num()<940;j++){
    const bool spark=j<17;
    FVector v=dir*(140+randf()*320)+B->GetActorRightVector()*(randf()-.5f)*310+FVector(0,0,45+randf()*170);
    if(spark)v*=2.6;
    Puffs.Add({focus+dir*27,v,0,spark?.18f+.36f*randf():1.25f+randf()*1.2f,
     spark?2.f+randf()*3.f:scale*(36+randf()*52),spark?2:3});
   }
  }
  for(int slot=0;slot<2;++slot){
   const auto& flight=slot?B->FlightB:B->FlightA;
   if(flight.Born<=B->LastArrival[slot]||T-flight.Born<flight.Duration)continue;
   B->LastArrival[slot]=flight.Born;
   const bool hit=flight.Contact;
   auto* endpoint=B==this?Other:this;
   FVector point=hit&&endpoint?endpoint->WorldMark(flight):FVector(flight.To);
   if(!hit){Splash(point,flight.Born+flight.Duration,T,Storm);continue;}
   if(!endpoint)continue;
   PlayHullSound(endpoint,flight,T-flight.Born-flight.Duration);
   if(T-flight.Born<flight.Duration+.3f)for(int j=0;j<28&&Puffs.Num()<940;j++){
    FVector v((randf()-.5f)*480,(randf()-.5f)*480,120+randf()*540);
    Puffs.Add({point,v,0,.4f+randf()*.51f,4.f,2});
   }
  }
  if(smoke<=0||FParse::Param(FCommandLine::Get(),TEXT("ZoneTrial")))continue;
  B->Emission+=FMath::Min(D,.08f)*(22*smoke+112*burn);
  while(B->Emission>=1){
   B->Emission-=1;
   if(Puffs.Num()>=800)continue;
   float choose=randf();
   int kind=burn<=0||choose<.22f?0:(choose<.86f?1:2);
   float side=B->DamageSide;
   FVector source(-382+randf()*130,side*(36+randf()*67),191+randf()*16);
   if(!B->Scars.IsEmpty()){
    const int recent=FMath::Min(3,B->Scars.Num());
    const auto& scar=B->Scars[B->Scars.Num()-1-PlumeRandom.RandRange(0,recent-1)];
    source=FVector(scar.Point)+FVector(randf()*42-21,randf()*42-21,26);
   }
   FVector pos=B->Hull->GetComponentTransform().TransformPosition(source);
   if(pos.Z<0)continue;
   FVector velocity=B->GetActorForwardVector()*(B->Speed*(kind==1?.86:.33));
   velocity+=FVector(randf()*120-60,randf()*135-67,119+randf()*118);
   if(kind==2)velocity.Z+=210;
   float life=kind==0?2.4f+randf()*1.8f:(kind==1?.36f+randf()*.47f:.65f+randf()*.6f);
   float size=kind==0?64+randf()*48:(kind==1?28+randf()*37:2+randf()*3);
   Puffs.Add({pos,velocity,0,life,size,kind});
  }
 }
 if(Puffs.IsEmpty()){if(Plume->GetNumSections())Plume->ClearAllMeshSections();return;}
 TArray<FVector> P;TArray<FVector2D> UV;TArray<int32> I;TArray<FLinearColor> Color;
 for(int i=Puffs.Num()-1;i>=0;i--){
  auto& E=Puffs[i];
  E.Age+=D;
  if(E.Age>=E.Life){Puffs.RemoveAtSwap(i,1,EAllowShrinking::No);continue;}
  E.P+=E.V*D;
  if(E.Kind==3)E.V+=D*(FVector(61+Storm*180,37+Storm*110,112)-E.V)*1.95;
  if(E.Kind==0)E.V+=D*(FVector(92+Storm*230,64+Storm*101,215)-E.V)*1.25;
  if(E.Kind>=4){
   E.V.Z-=(E.Kind==7?335:980)*D;
   if(E.V.Z<0&&E.P.Z<SurfaceZ(E.P,T)){Puffs.RemoveAtSwap(i,1,EAllowShrinking::No);continue;}
  }
  if(E.Kind==2)E.V.Z-=370*D;
 }
 Puffs.Sort([&](const FPlumePoint& A,const FPlumePoint& B){
  return FVector::DistSquared(A.P,Camera.Location)>FVector::DistSquared(B.P,Camera.Location);
 });
 for(auto& E:Puffs){
  float age=E.Age/E.Life;
  bool smoke=E.Kind==0||E.Kind==3;
  float r=E.Size*(smoke?.69f+age*2.7f:1-age*.66f);
  float alpha=FMath::Min(1.f,age*14)*(1-age);
  FLinearColor tint=smoke?FLinearColor(.019f+age*.08f,.022f+age*.08f,.026f+age*.08f,alpha*.86f):
   FLinearColor(1,.035f+.4f*(1-age)*(1-age),.005f,alpha);
  if(E.Kind>=4){
   const float opacity=E.Kind==7?.18f:E.Kind==6?.99f:.68f;
   const float light=E.Kind==6?1.f:.74f+.22f*FMath::Sin(E.Size);
   tint=FLinearColor(.48f*light,.81f*light,.94f*light,opacity*FMath::Min(1.f,E.Age*32)*(1-age*age));
   if(E.Kind==7)r=E.Size*(.6f+age);
  }
  if(E.Kind==3)tint=FLinearColor(.42f,.41f,.39f,.235f*alpha);
  FVector x=Right*r,y=Up*r*(smoke?1.06:1.75);
  if(E.Kind==6)r=E.Size*(1-.35f*age);
  if(E.Kind>=4){
   const double vx=E.V.Dot(Right),vy=E.V.Dot(Up);
   const FVector axis=(Right*vx+Up*vy).GetSafeNormal();
   x=(Right*vy-Up*vx).GetSafeNormal()*r;
   y=axis*r*(E.Kind==7?1.:E.Kind==6?2.8:1.55);
  }
  int k=P.Num();
  P.Append({E.P-x-y,E.P+x-y,E.P+x+y,E.P-x+y});
  I.Append({k,k+1,k+2,k,k+2,k+3});
  UV.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  Color.Append({tint,tint,tint,tint});
 }
 Plume->CreateMeshSection_LinearColor(0,P,I,{},UV,Color,{},false);
}

void ABoat::DamageTrial(float T,ABoat* Other,bool Local){
 if(!Other)return;
 if(TrialStart<0)TrialStart=T;
 float age=T-TrialStart;
 if(Local){Orbit=Slot?54:-60;Pitch=-14;Zoom=1950;}
 if(HasAuthority()){
  Fire=false;PortThrottle=StarboardThrottle=Turn=0;
  if(Slot==1){
   if(age>1&&TrialStep==0){LoseHull(20,T);TrialStep++;}
   if(age>3&&TrialStep==1){LoseHull(50,T);TrialStep++;}
   if(age>7&&TrialStep==2){Pump_Implementation();TrialStep++;}
   if(age>9&&TrialStep==3){Pump_Implementation();TrialStep++;}
   if(age>13&&TrialStep==4){LoseHull(20,T);TrialStep++;}
  }
 }
 if(!Local||age<SampleAt)return;
 SampleAt+=1;
 auto* B=Slot?this:Other;
 UE_LOG(LogTemp,Display,TEXT("FloodTest %d time=%.1f hp=%d heat=%.2f water=%.3f pump=%.1f sink=%.2f result=%s"),Slot,T,B->HP,B->Heat,B->Flood,B->PumpReady,B->SinkProgress(T),B->HP?TEXT("play"):(Slot?TEXT("loss"):TEXT("win")));
 if(Slot&&(SampleAt==3||SampleAt==7||SampleAt==12||SampleAt==27||SampleAt==37||SampleAt==42||SampleAt==46))
  FScreenshotRequest::RequestScreenshot(false);
}
