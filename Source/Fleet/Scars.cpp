#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "UnrealClient.h"

namespace {
struct FZoneRule {const TCHAR* Name;int Percent;};
constexpr FZoneRule Rules[]={
 {TEXT("Нос"),90},{TEXT("Борт"),100},{TEXT("Корма"),110},
 {TEXT("Настил"),120},{TEXT("Палуба"),80},{TEXT("Рубка"),130}
};
static_assert(UE_ARRAY_COUNT(Rules)==int(EImpactTone::Count));
FVector FaceFor(EImpactTone Zone,FVector P,int Ship){
 const double s=P.Y<0?-1.:1.;
 switch(Zone){
 case EImpactTone::Wood:case EImpactTone::Steel:return FVector::UpVector;
 case EImpactTone::Stern:return -FVector::ForwardVector;
 case EImpactTone::Bow:return FVector(Ship==2?.82:.48,s,0).GetSafeNormal();
 case EImpactTone::Bridge:
  if(FMath::Abs(P.Y)<75)return FVector(P.X>(Ship==2?150:0)?1.:-1.,0,0);
  break;
 default:break;
 }
 return FVector(0,s,0);
}
}
const TCHAR* ABoat::ZoneLabel(FVector Point)const{return Rules[int(ToneAt(Point))].Name;}
void ABoat::ReceiveHit(FVector Point,int Base,float T){
 if(!HasAuthority()||HP<=0)return;
 const auto& rule=Rules[int(ToneAt(Point))];
 FHullScar scar;
 scar.Point=Point;scar.Time=T;
 scar.Loss=FMath::Clamp((Base*rule.Percent+50)/100,1,HP);
 DamageSide=Point.Y<0?-1.f:1.f;
 Scars.Add(scar);
 LoseHull(scar.Loss,T);
 RefreshScars();
 if(FParse::Param(FCommandLine::Get(),TEXT("ZoneTrial"))||FParse::Param(FCommandLine::Get(),TEXT("PaceTrial")))
  UE_LOG(LogTemp,Display,TEXT("ZoneHit ship=%d zone=%d loss=%d remaining=%d scars=%d"),Variant,int(ToneAt(Point)),int(scar.Loss),HP,Scars.Num());
}
void ABoat::RefreshScars(){
 if(!Finish||GetNetMode()==NM_DedicatedServer)return;
 for(int k=3+Scars.Num();k<Hull->GetNumSections();k++)Hull->ClearMeshSection(k);
 for(int i=0;i<Scars.Num();i++){
  auto* old=Hull->GetProcMeshSection(3+i);
  if(!old||old->ProcVertexBuffer.IsEmpty())DrawScar(i);
 }
}
void ABoat::DrawScar(int Index){
 const auto& scar=Scars[Index];
 const FVector center=scar.Point;
 const auto zone=ToneAt(center);
 const bool glass=zone==EImpactTone::Bridge,wood=zone==EImpactTone::Wood;
 const FVector normal=FaceFor(zone,center,Variant);
 const FVector U=normal.Z>.9?FVector::ForwardVector:FVector::UpVector.Cross(normal);
 const FVector V=normal.Cross(U);
 const auto* mesh=Hull->GetProcMeshSection(glass?1:0);
 if(!mesh)return;
 // Sample the original surface in a local 2D frame, including curved hull planks.
 struct FPatch {FVector A,B,C;double Inv;};
 TArray<FPatch> patches;
 auto project=[&](int i){
  const FVector delta=mesh->ProcVertexBuffer[mesh->ProcIndexBuffer[i]].Position-center;
  return FVector(delta.Dot(U),delta.Dot(V),delta.Dot(normal));
 };
 const float radius=glass?33.f:FMath::Clamp(29.f+scar.Loss*1.52f,34.f,65.f);
 for(int i=0;i<mesh->ProcIndexBuffer.Num();i+=3){
  FVector a=project(i),b=project(i+1),c=project(i+2);
  if(FMath::Min3(a.X,b.X,c.X)>115||FMath::Max3(a.X,b.X,c.X)<-115||
     FMath::Min3(a.Y,b.Y,c.Y)>95||FMath::Max3(a.Y,b.Y,c.Y)<-95||
     FMath::Min3(a.Z,b.Z,c.Z)>36||FMath::Max3(a.Z,b.Z,c.Z)<-36)continue;
  b-=a;c-=a;
  const double det=b.X*c.Y-b.Y*c.X;
  if(FMath::Abs(det)>1.)patches.Add({a,b,c,1./det});
 }
 TArray<FVector> P,N;TArray<int32> I;TArray<FLinearColor> C;
 auto vertex=[&](FVector2D q,FLinearColor tint,float lift){
  double best=-999;
  for(const auto& p:patches){
   const double x=q.X-p.A.X,y=q.Y-p.A.Y;
   const double u=(x*p.C.Y-y*p.C.X)*p.Inv,v=(y*p.B.X-x*p.B.Y)*p.Inv;
   if(u<-.00001||v<-.00001||u+v>1.00001)continue;
   const double depth=p.A.Z+u*p.B.Z+v*p.C.Z;
   if(depth>-36&&depth<(glass?32:16)&&depth>best)best=depth;
  }
  if(best<-90)return -1;
  tint.A=16.f/255.f;
  C.Add(tint);N.Add(normal);
  return P.Add(center+U*q.X+V*q.Y+normal*(best+lift));
 };
 auto tri=[&](int a,int b,int c){
  if(a<0||b<0||c<0)return;
  if(FMath::Abs((P[a]-P[b]).Dot(normal))>12||FMath::Abs((P[a]-P[c]).Dot(normal))>12)return;
  I.Append({a,c,b});
 };
 FRandomStream random(1564+Index*317+int(center.X));
 auto randf=[&](){return random.FRand();};
 const FLinearColor soot(.008f,.006f,.005f),edge=wood?FLinearColor(.44f,.24f,.083f):FLinearColor(.54f,.57f,.61f);
 constexpr int sectors=43;
 int rings[5][sectors];
 for(int j=0;j<sectors;j++){
  const float angle=j*2*PI/sectors;
  const FVector2D axis(FMath::Cos(angle)*(wood?1.46:1),FMath::Sin(angle)*(wood?.62:1));
  float r=radius*(.68f+.48f*randf())*(glass?.24f:1.f);
  rings[0][j]=vertex(axis*r*.24f,soot,.95f);
  rings[1][j]=vertex(axis*r*.48f,soot,1.15f);
  rings[2][j]=vertex(axis*r*.54f,edge*(.47f+randf()*.51f),1.85f);
  rings[3][j]=vertex(axis*r*.71f,wood?FLinearColor(.09f,.033f,.01f):soot,1.1f);
  rings[4][j]=vertex(axis*r,FLinearColor(.046f,.036f,.029f),.7f);
 }
 const int middle=vertex(FVector2D::ZeroVector,soot,.95f);
 for(int j=0;j<sectors;j++){
  int k=(j+1)%sectors;
  tri(middle,rings[0][j],rings[0][k]);
  for(int n=1;n<5;n++){
   tri(rings[n-1][j],rings[n][j],rings[n][k]);
   tri(rings[n-1][j],rings[n][k],rings[n-1][k]);
  }
 }
 for(int j=0;j<(glass?20:32);j++){
  const float a=randf()*2*PI;
  FVector2D axis(FMath::Cos(a),FMath::Sin(a));
  if(wood)axis=FVector2D(j%2?1:-1,.08*(randf()-.5));
  const FVector2D across(-axis.Y,axis.X);
  FVector2D q=axis*(glass?2.f:radius*.43f);
  if(wood)q.Y+=(randf()-.5)*radius;
  const FLinearColor tint=glass?FLinearColor(.61f,.84f,.93f):j%3?soot:edge;
  const float length=radius*(.48f+randf()*.92f);
  int left=-1,right=-1;
  for(int k=0;k<=6;k++){
   const double width=(glass?.42:1.33)*(1-k*.145);
   int l=vertex(q-across*width,tint,2.1f),r=vertex(q+across*width,tint,2.1f);
   tri(left,l,right);tri(right,l,r);
   left=l;right=r;
   q+=axis*(length/6)+across*((randf()-.5)*(wood?1.7:5.2));
  }
 }
 if(!I.IsEmpty()){
  Hull->CreateMeshSection_LinearColor(3+Index,P,I,N,{},C,{},false);
  Hull->SetMaterial(3+Index,LoadObject<UMaterial>(nullptr,TEXT("/Game/HullWear.HullWear")));
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("ZoneTrial")))
  UE_LOG(LogTemp,Display,TEXT("ZoneMesh index=%d faces=%d"),Index,I.Num()/3);
}
void ABoat::ZoneTrial(float T){
 if(TrialStep>=5||T<1.f)return;
 const double deck=Variant==1?99.:Variant==2?162.:135.;
 const FVector spots[]={
  {Variant==1?666.:702.,Variant==1?58.:Variant==2?126.:74.,deck*.81},
  {0.,Variant==1?155.:Variant==2?196.:178.,deck*.68},
  {Variant==2?-739.:-715.,63.,deck*.77},
  {75.,Variant==1?136.:Variant==2?171.:148.,deck+2},
  {Variant==1?-112.:Variant==2?161.:35.,Variant==1?99.:Variant==2?125.:109.,HelmOrigin().Z+35}
 };
 if(!FreeView)ToggleFreeView();
 HideGuide=true;
 const FVector point=spots[TrialStep];
 if(Scars.Num()==TrialStep){
  ReceiveHit(point,10,T);
  // Inspect each mark without hiding it behind concurrent fire and smoke.
  Heat=0;PumpReady=0;Flood=0;
 }
 const FVector n=FaceFor(ToneAt(point),point,Variant);
 const auto& pose=Hull->GetComponentTransform();
 EyePosition=pose.TransformPosition(point+n*(TrialStep==4?183.:290.)+FVector(-23,42,TrialStep==3?66.:18.));
 EyeAngles=(pose.TransformPosition(point)-EyePosition).Rotation();EyeFOV=61;
 if(T>=2.f+TrialStep){
  FScreenshotRequest::RequestScreenshot(false);TrialStep++;
 }
}
