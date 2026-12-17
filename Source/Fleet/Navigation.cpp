#include "Sea.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace FleetPlot {
constexpr int W=288,H=176;
constexpr int CX=W/2,CY=H/2;
// 3x5 glyphs stay legible on a small in-world display.
constexpr uint16 Digits[]={075557,026227,071747,071717,055711,074717,074757,071111,075757,075717};
struct FPanel{
 FColor* Data;
 void Dot(int x,int y,FColor col,int r=0){
  for(int j=y-r;j<=y+r;++j)for(int i=x-r;i<=x+r;++i)
   if(i>=0&&i<W&&j>=0&&j<H)Data[j*W+i]=col;
 }
 void Line(int ax,int ay,int bx,int by,FColor col,int r=0){
  int steps=FMath::Max(1,FMath::Max(FMath::Abs(bx-ax),FMath::Abs(by-ay)));
  for(int n=0;n<=steps;n++)Dot(ax+(bx-ax)*n/steps,ay+(by-ay)*n/steps,col,r);
 }
 void Number(int x,int y,int value,int count,FColor col){
  for(int n=count-1;n>=0;--n){
   uint16 glyph=Digits[value%10];value/=10;
   for(int i=0;i<15;i++)if(glyph&(1<<(14-i)))Dot(x+12*n+3*(i%3),y+3*(i/3),col,1);
  }
 }
};
}

void ABoat::UpdatePlot(float Delta,ABoat* Contact){
 using namespace FleetPlot;
 if(!Plotter||CoastPixels.Num()!=512*512)return;
 PlotDelay-=Delta;if(PlotDelay>0)return;
 PlotDelay=BridgeView?.075f:.45f;
 if(!PlotImage){
  PlotImage=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
  PlotImage->NeverStream=true;PlotImage->SRGB=true;PlotImage->Filter=TF_Bilinear;
  PlotImage->AddressX=TA_Clamp;PlotImage->AddressY=TA_Clamp;
  PlotImage->UpdateResource();Plotter->SetTextureParameterValue(TEXT("Navigation"),PlotImage);
 }
 const FVector Here=GetActorLocation(),Forward=GetActorForwardVector();
 const int Grid=PlotZoom==0?50:PlotZoom==1?200:500;
 const double cm=Grid*100./36;
 const FColor Ink(6,25,40),Ice(161,226,240),Amber(255,154,40),Mint(56,255,215),GridInk(44,100,119);
 auto* Raw=new uint8[W*H*sizeof(FColor)];
 FPanel Panel{reinterpret_cast<FColor*>(Raw)};
 // Chart covers 4096 metres. World X points north and world Y points east.
 for(int y=0;y<H;y++){
  double north=Here.X+(CY-y)*cm;
  int row=FMath::FloorToInt(256.-north/800.);
  bool horizontal=FMath::RoundToInt(north/cm)%36==0;
  for(int x=0;x<W;x++){
   double east=Here.Y+(x-CX)*cm;
   int col=FMath::FloorToInt(256.+east/800.);
   FColor pixel=Ink;
   if(row>=0&&row<512&&col>=0&&col<512){
    auto src=CoastPixels[row*512+col];
    if(src.R>150)pixel=FColor(210,218,156);
    else if(src.R>70)pixel=FColor(100,148,104);
    else if(src.G>80)pixel=FColor(21,132,142);
    else if(src.B>30)pixel=FColor(10,58,80);
    if((horizontal||FMath::RoundToInt(east/cm)%36==0)&&src.R<70)pixel=GridInk;
   }
   Panel.Data[y*W+x]=pixel;
  }
 }
 auto Ship=[&](int x,int y,FVector f,FColor col){
  auto Point=[&](float a,float b){return FIntPoint(x+FMath::RoundToInt(a*f.Y+b*f.X),y+FMath::RoundToInt(-a*f.X+b*f.Y));};
  auto tip=Point(11,0),left=Point(-7,-7),right=Point(-7,7),end=Point(26,0);
  Panel.Line(tip.X,tip.Y,end.X,end.Y,col);
  for(int i=-7;i<=7;i++){auto base=Point(-7+.55f*(7-FMath::Abs(i)),i);Panel.Line(tip.X,tip.Y,base.X,base.Y,col,1);}
  Panel.Line(left.X,left.Y,tip.X,tip.Y,col);Panel.Line(right.X,right.Y,tip.X,tip.Y,col);
 };
 int distance=-1;
 Ship(CX,CY,Forward,Mint);
 if(Contact&&Contact->HP>0){
  const FVector offset=Contact->GetActorLocation()-Here;
  distance=FMath::RoundToInt(offset.Size2D()/100.);
  double dx=offset.Y/cm,dy=-offset.X/cm;
  double factor=FMath::Max(1.,FMath::Max(FMath::Abs(dx)/127.,FMath::Abs(dy)/50.));
  int x=CX+FMath::RoundToInt(dx/factor),y=CY+FMath::RoundToInt(dy/factor);
  if(factor>1)Ship(x,y,offset.GetSafeNormal2D(),Amber);
  else if(dx*dx+dy*dy<24*24){
   // Keep the true contact point and add a bearing tick outside the own-ship icon.
   const FVector B=offset.GetSafeNormal2D();
   Panel.Line(CX+16*B.Y,CY-16*B.X,CX+23*B.Y,CY-23*B.X,Amber,2);
   Panel.Dot(x,y,Ink,4);Panel.Dot(x,y,Amber,3);
  }else Ship(x,y,Contact->GetActorForwardVector(),Amber);
 }
 // Header: course in degrees, north reference and contact distance.
 for(int j=0;j<21;j++)Panel.Line(0,j,W-1,j,Ink);
 Panel.Line(7,15,7,5,Mint,1);Panel.Line(7,5,12,10,Mint,1);Panel.Line(7,5,2,10,Mint,1);
 Panel.Number(20,4,(FMath::RoundToInt(GetActorRotation().Yaw)%360+360)%360,3,Ice);
 Panel.Dot(57,5,Ice,2);Panel.Dot(57,5,Ink,0);
 Panel.Line(139,16,139,4,Ice,1);Panel.Line(139,4,149,16,Ice,1);Panel.Line(149,16,149,4,Ice,1);
 auto Metre=[&](int x,int y,FColor col){
  Panel.Line(x,y+11,x,y,col,1);Panel.Line(x,y,x+5,y+6,col,1);
  Panel.Line(x+5,y+6,x+10,y,col,1);Panel.Line(x+10,y,x+10,y+11,col,1);
 };
 if(distance>=0){
  Panel.Number(222,4,distance,4,Amber);Metre(273,5,Amber);
 }
 for(int j=H-22;j<H;j++)Panel.Line(0,j,102,j,Ink);
 Panel.Line(6,H-7,42,H-7,Ice,1);Panel.Line(6,H-7,6,H-14,Ice,1);Panel.Line(42,H-7,42,H-14,Ice,1);
 Panel.Number(51,H-17,Grid,Grid>=100?3:2,Ice);Metre(Grid>=100?90:78,H-16,Ice);
 auto* Area=new FUpdateTextureRegion2D(0,0,0,0,W,H);
 PlotImage->UpdateTextureRegions(0,1,Area,W*sizeof(FColor),sizeof(FColor),Raw,
  [](uint8* Bytes,const FUpdateTextureRegion2D* Region){delete[] Bytes;delete Region;});
}

