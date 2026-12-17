#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Materials/Material.h"

void ABoat::BuildHarbor(){
 TArray<FVector> P,N;
 TArray<int32>I;
 TArray<FLinearColor>C;
 FLinearColor Iron(.037,.048,.057),Rust(.29,.073,.028),Teal(.043,.13,.14),Wood(.19,.109,.063),Lamp(1,.7,.03),Sand(.47,.37,.22);
 auto Beam=[&](FVector a,FVector b,double w,double d,FLinearColor col){
  int k=P.Num();
  FVector dir=(b-a).GetSafeNormal();
  FVector u=FVector::CrossProduct(dir,FVector::UpVector).GetSafeNormal();
  if(u.IsNearlyZero())u=FVector(1,0,0);
  FVector v=dir.Cross(u);
  for(auto q:{a,b})for(int j=0;j<4;j++){
   P.Add(100*(q+u*(j==0||j==3?-w:w)+v*(j<2?-d:d)));
   C.Add(col.R>.95f?col:col*(j<2?.53f:1.f));
  }
  for(int j=0;j<4;j++){
   int m=k+j,n=k+(j+1)%4;
   I.Append({m,n,m+4,m+4,n,n+4});
  }
  I.Append({k,k+2,k+1,k,k+3,k+2,k+4,k+5,k+6,k+4,k+6,k+7});
 };
 auto Box=[&](double x,double y,double z,double w,double d,double h,FLinearColor col){
  Beam({x,y,z},{x,y,z+h},w*.5,d*.5,col);
 };
 auto F=GetActorForwardVector(),R=GetActorRightVector();
 auto Dock=[&](double x,double y,double z){return F*x+R*y+FVector(0,0,z);};
 Beam(Dock(-31,5,1.15),Dock(12,5,1.15),2,.22,Iron);
 for(int j=-127;j<50;j++){
  Beam(Dock(j*.24,3,1.43),Dock(j*.24,7,1.43),.115,.067,Wood*(.89f+.08f*FMath::Cos(j*1.7f)));
 }
 for(int j=-30;j<=12;j+=3){
  for(int p:{3,7}){
   Beam(Dock(j,p,-2),Dock(j,p,1.86),.18,.18,Iron);
   Beam(Dock(j,p,1.86),Dock(j,p,1.95),.2,.2,Sand);
  }
  if(j<12)Beam(Dock(j,3,.24),Dock(j+3,3,1.28),.08,.08,Wood);
  if(j%9==0){
   Beam(Dock(j,6.6,1.45),Dock(j,6.6,5.75),.057,.057,Iron);
   Beam(Dock(j,6.6,5.75),Dock(j,5.8,5.75),.06,.07,Iron);
   Beam(Dock(j,5.8,5.6),Dock(j,5.8,5.74),.23,.16,Lamp);
  }
 }
 int quay=P.Num();
 // Far quay, cargo sheds and trussed gantry cranes.
 Box(102,61,-4,52,111,6.8,Iron);
 Box(102,61,2.8,52,111,.45,Sand);
 for(int j=8;j<117;j+=5){
  Box(76,j,-1,.54,.65,4.7,Iron);
  Box(76,j,3.7,.56,.67,.24,Lamp);
 }
 for(int j=0;j<4;j++){
  double y=22+j*26;
  Box(105,y,3,28,24,10,j%2?Teal:Rust);
  for(int s:{-1,1})Beam({105,y,16},{105,y+s*12.,13},14,.32,Iron);
  for(int n=-5;n<=5;n++){
   Box(90.8,y+2*n,10,.4,1.52,1.6,n%3?Sand:Lamp);
   Box(90.8,y+2*n,3,.3,.11,10,Iron);
  }
  Box(90.5,y,3,.4,6,6,Iron);
 }
 for(int j=0;j<8;j++){
  for(int k=0;k<1+j%3;k++){
   double y=32+j*4;
   Box(82,y,3.3+k*2.7,10,3.5,2.63,(k+j)%2?Teal:Rust);
   for(int a=-2;a<=2;a++)Box(76.96,y+a*.55,3.4+k*2.7,.14,.08,2.34,Iron);
  }
 }
 for(int y:{29,67,100}){
  auto q=[&](double x,double dy,double z){return FVector(x,y+dy,z);};
  for(int s:{-1,1}){
   for(int t:{-1,1})Beam(q(81+s*4,t*4,3),q(81+s*1.6,t*1.6,15),.41,.4,Rust);
   Beam(q(81,s*1.7,15),q(87,s*.8,32),.25,.25,Iron);
   Beam(q(87,s*.8,32),q(63,s*.9,26),.056,.055,Iron);
   Beam(q(87,s*.8,32),q(92,s*1.1,17),.058,.06,Iron);
   for(int t:{0,1})Beam(q(82,s,16+t*1.6),q(59,s,25+t*1.6),.15,.17,Rust);
   for(int j=0;j<12;j++)Beam(q(82-19.*j/12,s,16+.75*j+1.6*(j%2)),q(82-19.*(j+1)/12,s,16+.75*(j+1)+1.6*((j+1)%2)),.09,.09,Rust);
  }
  Box(84,y,14,16,5,2.5,Rust);Box(91,y,16,4,5,3.5,Iron);
  Box(80,y,16,3,4,3,Teal);Box(78.4,y,17,.4,3.6,1,Lamp);
  Beam(q(59,0,26),q(59,0,12),.06,.06,Iron);Box(63,y,11,1,1,1,Sand);
 }
 for(int i=quay;i<P.Num();i++)P[i]=FRotator(0,-21,0).RotateVector(P[i]);
 Coast->CreateMeshSection_LinearColor(1,P,I,N,{},C,{},false);
 Coast->SetMaterial(1,LoadObject<UMaterial>(nullptr,TEXT("/Game/Basalt.Basalt")));
}

