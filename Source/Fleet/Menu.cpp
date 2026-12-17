#include "Sea.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/PendingNetGame.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

void ASeaHUD::DrawMenu(ABoat* B){
 auto* PC=GetOwningPlayerController();
 float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1280.f,H/720.f);
 float x=66*S,top=H*.5f-278*S,first=top+217*S,width=341*S;
 const FLinearColor snow(.94f,.95f,.91f),gold(1,.49f,.12f),ink(.006f,.019f,.029f),ice(.53f,.72f,.75f);
 auto Text=[&](FString val,float px,float py,float size,FLinearColor col,bool bold=false){
  auto font=FCoreStyle::GetDefaultFontStyle(bold?"Bold":"Regular",FMath::Max(8.f,size*S));
  FCanvasTextItem item(FVector2D(px,py),FText::FromString(val),font,col);
  item.Font=GEngine->GetLargeFont();
  Canvas->DrawItem(item);
 };
 if(B->BridgeView){
  DrawRect(FLinearColor(.006f,.016f,.026f,.82f),x,32*S,610*S,38*S);
  Text(FString(B->Model().Name)+TEXT("    /    C — выйти    ПКМ — осмотр    V — дисплей    Колесо — масштаб"),x+12*S,40*S,13,ice);
  return;
 }
 if(B->ClosedBridge){B->ClosedBridge=false;return;}
 for(int i=0;i<180;i++){
  float u=i/180.f;
  DrawRect(FLinearColor(.003f,.013f,.023f,.94f*(1-FMath::SmoothStep(.25f,1.f,u))),FMath::RoundToFloat(i*W/300),0,FMath::RoundToFloat((i+1)*W/300)-FMath::RoundToFloat(i*W/300),H);
 }
 auto Key=[&](FKey k){return PC->WasInputKeyJustPressed(k);};
 float mx=-1,my=-1;PC->GetMousePosition(mx,my);
 bool moved=mx!=LastX||my!=LastY;
 LastX=mx;LastY=my;
 TArray<FString> options;
 if(Page==0)options={TEXT("Тренировка"),TEXT("Создать матч"),TEXT("Войти через PortHole"),FString(TEXT("Корабль    /    "))+B->Model().Name,TEXT("Настройки"),TEXT("Выход")};
 else if(Page==3)options={ABoat::Spec(0).Name,ABoat::Spec(1).Name,ABoat::Spec(2).Name,TEXT("Назад")};
 else if(Page==1)options={TEXT("Порт    ")+PortNumber,TEXT("Подключиться"),TEXT("Назад")};
 else options={FString::Printf(TEXT("Громкость     %d%%"),B->Volume),B->OrbitPort?TEXT("Облёт камеры    вкл."):TEXT("Облёт камеры    выкл."),TEXT("Назад")};
 int hover=-1;
 for(int i=0;i<options.Num();i++)if(mx>=x&&mx<x+width&&my>=first+i*53*S&&my<first+(i*53+47)*S)hover=i;
 bool click=Key(EKeys::LeftMouseButton)&&hover!=-1;
 if((moved||click)&&hover>=0)Row=hover;
 if(Key(EKeys::Up)||Key(EKeys::W))Row=(Row+options.Num()-1)%options.Num();
 if(Key(EKeys::Down)||Key(EKeys::S))Row=(Row+1)%options.Num();
 bool accept=click||Key(EKeys::Enter);
 bool back=Key(EKeys::Escape);
 bool right=Key(EKeys::Right),left=Key(EKeys::Left);
 bool valid=FCString::Atoi(*PortNumber)>0&&FCString::Atoi(*PortNumber)<65536;
 if(Page==1){
  if(Key(EKeys::BackSpace)){PortNumber.LeftChopInline(1);FreshPort=false;Row=0;}
  FKey digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,
    EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
  for(int j=0;j<20;j++)if(Key(digits[j])){
   if(FreshPort){PortNumber.Empty();}FreshPort=false;Row=0;
   if(PortNumber.Len()<5)PortNumber+=FString::FromInt(j%10);
  }
  valid=FCString::Atoi(*PortNumber)>0&&FCString::Atoi(*PortNumber)<65536;
 }
 // Three wave strokes form the port insignia.
 for(int i=0;i<3;i++)for(int j=0;j<36;j++){
  float y=top+(3+6*i)*S;
  DrawLine(x+j*S,y+2*S*FMath::Sin(j*.23f),x+(j+1)*S,y+2*S*FMath::Sin((j+1)*.23f),gold,2*S);
 }
 Text(TEXT("МОРСКАЯ  ДУЭЛЬ"),x+52*S,top-2*S,13,ice,true);
 Text(TEXT("СТАЛЬНОЙ"),x-3*S,top+29*S,44,snow,true);
 Text(TEXT("ПРИЛИВ"),x-3*S,top+91*S,44,snow,true);
 FString sub=Page==3?TEXT("ВЫБОР КОРАБЛЯ"):Page==0?TEXT("ГЛАВНОЕ МЕНЮ"):Page==1?TEXT("PORTHOLE    /    127.0.0.1"):TEXT("НАСТРОЙКИ");
 Text(sub,x,top+174*S,12,gold,true);
 for(int i=0;i<options.Num();i++){
  float y=first+i*53*S;
  bool active=i==Row;
  DrawRect(active?gold:FLinearColor(.005f,.023f,.038f,.66f),x,y,width,47*S);
  Text(options[i],x+17*S,y+9*S,17,active?ink:snow,active);
  if(Page==3&&i<3){
   Text(ABoat::Spec(i).Role,x+114*S,y+14*S,11,active?ink:ice);
  }
  if(Page==3&&i==Previous){
   auto mark=active?ink:gold;
   DrawLine(x+311*S,y+23*S,x+317*S,y+29*S,mark,2*S);
   DrawLine(x+317*S,y+29*S,x+328*S,y+16*S,mark,2*S);
  }else if(active)Text(TEXT("›"),x+310*S,y+3*S,22,ink,true);
 }
 if(Page==3){
  if(Row<3&&B->Variant!=Row)B->Choose(Row);
  const auto& spec=B->Model();
  float xx=W-449*S,yy=H-140*S;
  DrawRect(FLinearColor(.004f,.016f,.025f,.89f),xx,yy,408*S,103*S);
  DrawRect(FLinearColor(.004f,.016f,.025f,.89f),xx,yy-40*S,408*S,39*S);
  Text(B->PulseName(),xx+19*S,yy-32*S,14,gold,true);
  Text(FString::Printf(TEXT("Урон %d     Заряд %.2f с"),B->PulseDamage(),B->PulseDelay()),xx+151*S,yy-30*S,12,ice);
  auto Metric=[&](int n,const TCHAR* name,FString value,float ratio){
   float px=xx+(19+n*132)*S;
   Text(name,px,yy+12*S,10,ice,true);
   Text(value,px,yy+36*S,17,snow,true);
   DrawRect(FLinearColor(.07f,.13f,.16f),px,yy+78*S,103*S,4*S);
   DrawRect(gold,px,yy+78*S,103*S*ratio,4*S);
  };
  Metric(0,TEXT("ХОД"),FString::Printf(TEXT("%d уз."),spec.Knots()),spec.Knots()/40.f);
  Metric(1,TEXT("ПОВОРОТ"),FString::Printf(TEXT("%d°/с"),spec.Helm),spec.Helm/36.f);
  Metric(2,TEXT("ПРОЧНОСТЬ"),FString::Printf(TEXT("%d HP"),spec.Health),spec.Health/140.f);
 }
 FString hint;
 if(Page==3)hint=TEXT("Enter — выбрать   C — рубка   Esc — назад");
 else if(Connecting)hint=TEXT("Подключение…    Esc — отменить");
 else if(Failed&&Page==1)hint=TEXT("Нет связи. Проверьте порт и лобби.");
 else if(Page==1)hint=valid?TEXT("Введите локальный порт из PortHole"):TEXT("Допустимый порт от 1 до 65535");
 else if(Page==2)hint=TEXT("Стрелки влево и вправо или щелчок");
 else if(Row==3)hint=TEXT("C — осмотреть рубку");
 else if(Row==0)hint=TEXT("Одиночный бой против бота");
 else if(Row==1)hint=TEXT("В PortHole откройте UDP 7777");
 else if(Row==2)hint=TEXT("Сначала войдите в лобби друга в Steam");
 Text(hint,x,first+(options.Num()*53+14)*S,13,ice);
 if(Leaving)return;
 if(Connecting){
  auto* context=GEngine->GetWorldContextFromWorld(GetWorld());
  float elapsed=GetWorld()->TimeSeconds-JoinStarted;
  if(back||elapsed>18||(elapsed>.8f&&context&&!context->PendingNetGame)){
   if(context&&context->PendingNetGame)UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true);
   Connecting=false;Failed=!back;
  }
  return;
 }
 const bool Trial=FParse::Param(FCommandLine::Get(),TEXT("FleetTrial"));
 if(Trial&&GetWorld()->TimeSeconds>2+TestStep*1.6f){
  FScreenshotRequest::RequestScreenshot(false);
  if(TestStep==0){Row=3;accept=true;}
  if(TestStep>0&&TestStep<=3)Row=TestStep%3;
  if(TestStep==4){Row=1;accept=true;}
  if(TestStep==5){Row=0;accept=true;}
  TestStep++;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("MenuTrial"))){
  float t=GetWorld()->TimeSeconds;
  if(t>2+TestStep*1.6f){
   FScreenshotRequest::RequestScreenshot(false);
   if(TestStep==0){Row=4;accept=true;}
   if(TestStep==1)back=true;
   if(TestStep==2){Row=2;accept=true;}
   if(TestStep==3)back=true;
   if(TestStep==4){Row=0;accept=true;}
   TestStep++;
  }
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("MenuHostTest"))&&GetWorld()->TimeSeconds>2){B->Choose(2);Row=1;accept=true;}
 if(FParse::Param(FCommandLine::Get(),TEXT("MenuJoinTest"))&&GetWorld()->TimeSeconds>2){if(TestStep<2){B->Choose(1);Row=Page==0?2:1;accept=true;TestStep++;}}
 if(Page==3){
  if(back||(Row==3&&accept)){
   B->Choose(Previous);Page=0;Row=3;
  }else if(accept&&Row<3){
   B->Choose(Row);
   if(!Trial){
    GConfig->SetInt(TEXT("SteelTide"),TEXT("Vessel"),Row,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
   }
   Page=0;Row=3;
  }
  return;
 }
 if(back||(Page&&Row==2&&accept)){Page=Row=0;return;}
 if(Page==0&&accept){
  if(Row<=1){
   Leaving=true;
   UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"),true,FString::Printf(TEXT("%s?Vessel=%d"),Row==0?TEXT("Solo"):TEXT("listen"),B->Variant));
  }else if(Row==3){Previous=B->Variant;Page=3;Row=Previous;}
  else if(Row==5)PC->ConsoleCommand(TEXT("quit"));
  else{Page=Row==2?1:2;Row=0;FreshPort=true;}
 }else if(Page==1&&accept){
  if(click&&Row==0){FreshPort=true;return;}
  if(valid){
   Connecting=true;Failed=false;JoinStarted=GetWorld()->TimeSeconds;
   PC->ClientTravel(FString::Printf(TEXT("127.0.0.1:%d?Vessel=%d"),FCString::Atoi(*PortNumber),B->Variant),TRAVEL_Absolute);
  }
 }else if(Page==2&&(right||left||accept)&&Row<2){
  if(Row==0)B->Volume=click?FMath::RoundToInt(10*(mx-x)/width)*10:FMath::Clamp(B->Volume+(left?-10:10),0,100);
  else B->OrbitPort=!B->OrbitPort;
  GConfig->SetInt(TEXT("SteelTide"),TEXT("Volume"),B->Volume,GGameUserSettingsIni);
  GConfig->SetBool(TEXT("SteelTide"),TEXT("Orbit"),B->OrbitPort,GGameUserSettingsIni);
  GConfig->Flush(false,GGameUserSettingsIni);
 }
}
