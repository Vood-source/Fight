#include "Sea.h"
#include "ProceduralMeshComponent.h"
#include "Materials/Material.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
// One texel = 2 metres. Intersect all coastline triangles with mean sea level.
TArray<uint8> Field;
float DepthAt(FVector P){
 if(Field.IsEmpty())return 6400;
 double x=P.X/200+1023.5,y=P.Y/200+1023.5;
 int i=int(x),j=int(y);
 if(i<0||j<0||i>=2047||j>=2047)return 6400;
 int k=i+j*2048;
 return FMath::BiLerp(float(Field[k]),float(Field[k+1]),float(Field[k+2048]),float(Field[k+2049]),float(x-i),float(y-j))*66.66667f;
}
void CacheBreakers(ABoat* Owner,UMaterialInstanceDynamic* Water,const TArray<FVector>& Vert,const TArray<int32>& Tris){

 constexpr int Size=2048;
 Field.Init(96,Size*Size);
 for(int k=0;k<Tris.Num();k+=3){
  FVector Hit[2];int count=0;
  for(int j=0;j<3;j++){
   const auto& A=Vert[Tris[k+j]];
   const auto& B=Vert[Tris[k+(j+1)%3]];
   if((A.Z<0)!=(B.Z<0))Hit[count++]=A+(B-A)*(A.Z/(A.Z-B.Z));
  }
  if(count!=2)continue;
  int steps=1+int(FVector::Dist(Hit[0],Hit[1])/90.);
  for(int i=0;i<=steps;i++){
   FVector q=FMath::Lerp(Hit[0],Hit[1],double(i)/steps);
   int x=FMath::FloorToInt(q.X/200)+Size/2,y=FMath::FloorToInt(q.Y/200)+Size/2;
   if(x>0&&y>0&&x<Size-1&&y<Size-1)Field[y*Size+x]=0;
  }
 }
 for(int dir:{1,-1}){
  int row=dir*Size;
  for(int y=1;y<Size-1;y++)for(int x=1;x<Size-1;x++){
   int i=dir>0?y*Size+x:Size*Size-1-(y*Size+x);
   int a=3+FMath::Min(Field[i-dir],Field[i-row]);
   int b=4+FMath::Min(Field[i-row-1],Field[i-row+1]);
   Field[i]=FMath::Min<int>(Field[i],FMath::Min(a,b));
  }
 }
 if(!Water)return;
 // A 512-square chart derived from the same coastline, north along world X.
 constexpr int Side=512;
 Owner->Chart=UTexture2D::CreateTransient(Side,Side,PF_B8G8R8A8);
 auto* Chart=Owner->Chart;
 Chart->NeverStream=true;Chart->Filter=TF_Bilinear;
 auto& Data=Chart->GetPlatformData()->Mips[0].BulkData;
 FColor* Pixels=static_cast<FColor*>(Data.Lock(LOCK_READ_WRITE));
 for(int v=0;v<Side;v++)for(int u=0;u<Side;u++){
  int x=2046-4*v,y=4*u+2;
  int level=Field[x+2048*y];
  for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++)level=FMath::Min(level,int(Field[x+dx+2048*(y+dy)]));
  bool outside=FMath::Square(u-256)+FMath::Square(v-256)>237.5*237.5;
  Pixels[v*Side+u]=outside?FColor(7,17,26):level<5?FColor(192,208,161):level<32?FColor(30,98,105):FColor(12,44,59);
 }
 // Fill enclosed land from the connected water around the starting channel.
 TBitArray<> Sea(false,Side*Side);
 TArray<int32> ToVisit;
 ToVisit.Add(Side*256+256);
 while(ToVisit.Num()){
  int k=ToVisit.Pop(EAllowShrinking::No);
  if(Sea[k]||Pixels[k].R>150||Pixels[k].B<30)continue;
  Sea[k]=true;
  ToVisit.Append({k-1,k+1,k-Side,k+Side});
 }
 for(int k=0;k<Side*Side;k++)if(!Sea[k]&&Pixels[k].B>=30&&Pixels[k].R<150)Pixels[k]=FColor(85,124,102);
 Owner->CoastPixels.Reset();Owner->CoastPixels.Append(Pixels,Side*Side);
 Data.Unlock();Chart->UpdateResource();
 FColor Lut[97];
 for(int i=0;i<=96;i++)Lut[i]=FLinearColor(i/96.f,0,0).ToFColorSRGB();
 auto* Map=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8);
 Map->SRGB=true;Map->NeverStream=true;Map->Filter=TF_Bilinear;
 auto& Bulk=Map->GetPlatformData()->Mips[0].BulkData;
 FColor* Dest=static_cast<FColor*>(Bulk.Lock(LOCK_READ_WRITE));
 for(int i=0;i<Field.Num();i++)Dest[i]=Lut[Field[i]];
 Bulk.Unlock();Map->UpdateResource();
 Water->SetTextureParameterValue(TEXT("ShoreDistance"),Map);
}
}

// All dimensions below in metres. Only the local player's environment is built.
void ABoat::BuildCoast(){
 TArray<FVector> P,N;TArray<FVector2D> Biome;
 TArray<int32> I;
 TArray<FLinearColor> C;
 FRandomStream Gen(19841);
 FVector SunDir=FVector(.942,-.30,.155).GetSafeNormal();
 auto V=[&](FVector Q,FLinearColor Color,FVector2D Flags=FVector2D::ZeroVector){
  Biome.Add(Flags);
  C.Add(Color);return P.Add(Q*100);
 };
 auto Face=[&](int a,int b,int c){I.Append({a,b,c});};
 auto Tower=[&](FVector Base,float r,float end,float height,FLinearColor Paint,int count=18){
  int start=P.Num();
  for(int j=0;j<count;j++){
   double a=2*PI*j/count;
   FVector R(FMath::Cos(a),FMath::Sin(a),0);
   FLinearColor shaded=Paint.R>.95f?Paint:Paint*float(.43+.56*FMath::Max(0.,R.Dot(SunDir)));
   V(Base+R*r,shaded);V(Base+R*end+FVector(0,0,height),shaded);
  }
  for(int j=0;j<count;j++){
   int a=start+2*j,b=start+2*((j+1)%count);
   Face(a,a+1,b);Face(b,a+1,b+1);
   if(j>0&&j<count-1)Face(start+1,b+1,a+1);
  }
 };
 struct FIsle {float Angle,Radius,Depth,Width,Height;};
 const FIsle Islands[]={{24,558,106,182,54},{-40,734,157,252,117},{-72,648,170,134,67},
 {79,970,252,392,198},{134,600,107,169,72},{195,750,237,318,124},{238,890,216,382,174},
 {2,1520,290,646,145},{166,1800,300,620,259},{-110,1490,322,638,320}};
 int id=0;
 for(auto& L:Islands){
  auto Radial=FRotator(0,L.Angle,0).Vector();
  FVector Across(-Radial.Y,Radial.X,0),Center=Radial*L.Radius;
  auto Surface=[&](float x,float y){
   FVector Q=Center+Radial*(x*L.Depth)+Across*(y*L.Width);
   FVector2D p(Q.X*.0075,Q.Y*.0075);
   float n=0,amp=.85f;
   for(int a=0;a<6;a++){n+=amp*FMath::PerlinNoise2D(p);p=p*2.08+FVector2D(13,17);amp*=.54f;}
   float r=FMath::Sqrt(x*x+y*y);
   float top=(1-r*r)*.81f+n*.49f+.08f*FMath::Sin(y*10);
   float h=FMath::Min(top,(1-r)*3.f)-.1f;
   if(id==0)h=FMath::Lerp(.77f,h,FMath::SmoothStep(.11f,.36f,r));
   Q.Z=FMath::Max(-14.f,L.Height*h);return Q;
  };
  int M=L.Radius<850?171:105;
  for(int j=0;j<M;j++)for(int i=0;i<M;i++){
   float x=2.f*i/(M-1)-1,y=2.f*j/(M-1)-1;
   FVector Q=Surface(x,y);
   FVector normal=(Surface(x+.015f,y)-Q).Cross(Surface(x,y+.015f)-Q).GetSafeNormal();
   float shade=.42f+.18f*normal.Z+.8f*FMath::Max(0.,normal.Dot(SunDir));
   FLinearColor color(.158f,.153f,.142f);
   if(normal.Z>.74&&Q.Z>7)color=FLinearColor(.085f,.096f,.062f);
   if(Q.Z>128&&normal.Z>.67)color=FLinearColor(.42f,.47f,.51f);
   if(Q.Z<4)color=FLinearColor(.082f,.087f,.091f);
   int k=V(Q,color*(shade*Gen.FRandRange(.92f,1.075f)),FVector2D(1,normal.Z));
   if(i&&j&&(Q.Z>-12||P[k-M-1].Z>-1200||P[k-M].Z>-1200||P[k-1].Z>-1200)){
    Face(k-M-1,k-1,k);Face(k-M-1,k,k-M);
   }
  }
  // Three uneven rings per boulder, with smaller fallen stones around each stack.
  for(int j=0;j<69;j++){
   float a=Gen.FRandRange(0,6.283f);
   float r=Gen.FRandRange(.76f,1.04f);
   FVector Q=Center+Radial*(L.Depth*r*FMath::Cos(a))+Across*(L.Width*r*FMath::Sin(a));
   float size=Gen.FRandRange(3,14);
   for(int child=0;child<4;child++){
    float s=child?size*Gen.FRandRange(.16f,.53f):size;
    FVector anchor=Q;
    if(child)anchor+=FVector(Gen.FRandRange(-size,size),Gen.FRandRange(-size,size),0);
    int base=P.Num();
    double tilt=Gen.FRandRange(-.55f,.55f);
    double h=s*Gen.FRandRange(.41f,1.08f);
    for(int ring=0;ring<3;ring++)for(int m=0;m<8;m++){
     double az=PI*m/4+a;
     double radius=s*(ring==2?.59:ring==1?.88:1.13)*Gen.FRandRange(.77f,1.17f);
     FVector edge=Radial*(cos(az)*radius)+Across*(sin(az)*radius*.79);
     double z=ring==0?-4:(ring==1?.37:1)*h+edge.X*tilt;
     auto pigment=FLinearColor(.135f,.125f,.12f)*float(.44+.26*ring+.32*cos(az+a));
     V(anchor+edge+FVector(0,0,z),pigment,FVector2D(1,.05));
    }
    for(int m=0;m<8;m++){
     for(int ring=0;ring<2;ring++){
      int v=base+ring*8+m,w=base+ring*8+(m+1)%8;
      Face(v,v+8,w);Face(w,v+8,w+8);
     }
     if(m>0&&m<7)Face(base+16,base+17+m,base+16+m);
    }
   }
  }
  for(int i=0;i<2400;i++){
   float x=Gen.FRandRange(-1,1),y=Gen.FRandRange(-1,1);
   FVector Q=Surface(x,y);
   if(Q.Z<5||Q.Z>100||L.Radius>1100||(id==0&&x*x+y*y<.05))continue;
   float h=Gen.FRandRange(4,11);
   if(FMath::PerlinNoise2D(FVector2D(Q.X*.027,Q.Y*.027))<-.12f)continue;
   float grade=(Surface(x+.012f,y).Z-Q.Z)/(.012f*L.Depth);
   if(FMath::Abs(grade)>1.12f)continue;
   float lum=Gen.FRandRange(.62f,1.35f);
   float spin=Gen.FRandRange(0,6.283f);
   float spread=Gen.FRandRange(.16f,.31f);
   FVector lean=Across*Gen.FRandRange(-.08f,.08f)+Radial*.04;
   Tower(Q-FVector(0,0,2),.21f,.09f,h*.89f+2,FLinearColor(.052f,.033f,.021f),4);
   int tiers=L.Radius<720?6:3;
   // Overlapping whorls with irregular tips and shaded undersides.
   int sides=tiers==5?10:6;
   for(int tier=0;tier<tiers;tier++){
    float f=float(tier)/tiers;
    auto crown=Q+(FVector(0,0,1)+lean)*(h*f);
    float rad=spread*h*(1-.82f*f);
    float high=FMath::Min(1-f,1.95f/tiers);
    int peak=V(crown+FVector(0,0,high*h),FLinearColor(.068f,.096f,.057f)*lum,FVector2D(2,0));
    for(int branch=0;branch<sides;branch++){
     float az=spin+tier*.89f+2*PI*branch/sides;
     float extent=rad*Gen.FRandRange(.8f,1.25f)*(branch%2?.59f:1.f);
     auto branchDir=FVector(cos(az),sin(az),0);
     auto tint=FLinearColor(.03f,.056f,.039f)*(lum*float(.57+.36*branchDir.Dot(SunDir)+.46*f));
     V(crown+branchDir*extent+FVector(0,0,h*Gen.FRandRange(-.09f,.07f)),tint,FVector2D(2,1));
    }
    for(int b=0;b<sides;b++)Face(peak,peak+1+(b+1)%sides,peak+1+b);
   }
  }
  if(id++==0){
   auto base=Center+FVector(0,0,.77*L.Height-.6);
   FLinearColor White(.84f,.77f,.64f),Red(.63f,.048f,.019f),Iron(.018f,.025f,.034f);
   Tower(base,11,10,3,Iron);
   for(int j=0;j<5;j++)Tower(base+FVector(0,0,3+j*8),6.5f-j*.53f,6.5f-(j+1)*.53f,8,j%2?Red:White);
   Tower(base+FVector(0,0,43),4,6,2,Iron);
   Tower(base+FVector(0,0,45),6,6,1,Iron);
   Tower(base+FVector(0,0,46),3.7f,3.7f,5,FLinearColor(1,.7f,.04f));
   Tower(base+FVector(0,0,51),5,0,4,Red);
   Tower(base+FVector(0,0,54),.28f,.22f,5,Iron);
   // Gallery railing and recessed window surrounds
   for(int j=0;j<24;j++){
    double az=PI*j/12;
    Tower(base+FVector(5.83*cos(az),5.83*sin(az),46),.087f,.087f,1.38f,Iron,4);
   }
   for(float dz:{46.65f,47.38f}){
    for(int j=0;j<32;j++){
     double a=PI*j/16,b=PI*(j+1)/16;
     int k=P.Num();
     for(double az:{a,b})for(float z:{dz,dz+.13f})V(base+FVector(5.88*cos(az),5.88*sin(az),z),Iron);
     Face(k,k+1,k+2);Face(k+2,k+1,k+3);
    }
   }
   for(int j=0;j<5;j++){
    float z=5+j*8;
    for(int a=0;a<5;a++){
     int k=P.Num();
     auto axis=FRotator(0,24+a*72,0).Vector();
     FVector tangent(-axis.Y,axis.X,0);
     for(float side:{-.69f,.69f})for(float dz:{0.f,2.4f})
      V(base+axis*(6.55f-.06625f*(z+dz-3))+tangent*side+FVector(0,0,z+dz),Iron);
     Face(k,k+1,k+2);Face(k+2,k+1,k+3);
    }
   }
   for(int i=0;i<8;i++){
    double a=PI*i/4;
    Tower(base+FVector(3.75*cos(a),3.75*sin(a),46),.23f,.23f,5,Iron,5);
   }
   Tower(base+Across*15,7,7,7,White,4);Tower(base+Across*15+FVector(0,0,7),8,0,4,Red,4);
  }
 }
 CacheBreakers(this,SeaMID,P,I);
 Coast->CreateMeshSection_LinearColor(0,P,I,N,Biome,C,{},false);
 Coast->SetMaterial(0,LoadObject<UMaterial>(nullptr,TEXT("/Game/Basalt.Basalt")));
}





double ABoat::Clearance(FVector P,FVector Axis){
 double result=Limit-P.Size2D();
 for(int i=-3;i<=3;i++)result=FMath::Min(result,double(DepthAt(P+Axis*(i*218.)))-335.);
 return result;
}
bool ABoat::OpenWater(FVector From,FVector To){
 int n=1+int(FVector::Dist2D(From,To)/150);
 for(int i=1;i<n;i++)if(DepthAt(FMath::Lerp(From,To,double(i)/n))<170)return false;
 return true;
}
