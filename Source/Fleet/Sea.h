#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Sea.generated.h"
enum class EImpactTone : uint8 { Bow,Side,Stern,Wood,Steel,Bridge,Count };
USTRUCT()
struct FHullScar {
 GENERATED_BODY()
 UPROPERTY() FVector_NetQuantize Point=FVector::ZeroVector;
 UPROPERTY() float Time=0;
 UPROPERTY() uint8 Loss=0;
};
USTRUCT()
struct FDeckFlight {
 GENERATED_BODY()
 UPROPERTY() FVector_NetQuantize From=FVector::ZeroVector;
 UPROPERTY() FVector_NetQuantize To=FVector::ZeroVector;
 UPROPERTY() float Born=-10;
 UPROPERTY() float Duration=1;
 UPROPERTY() bool Contact=false;
 // Cosmetic contact in the receiving vessel's model space.
 UPROPERTY() FVector_NetQuantize Mark=FVector::ZeroVector;
};
enum class EStepFloor : uint8 { Planks, Steel, Stairs, CabinWood, Liner };
struct FVesselSpec {
 const TCHAR* Name;
 const TCHAR* Role;
 const TCHAR* Asset;
 int Health,Helm;
 float Thrust,Roll,Scale;
 int Knots()const{return FMath::RoundToInt((FMath::Sqrt(.087*.087+4*.000123*Thrust)-.087)/.000246*.01944);}
};
struct FSeaDrop {FVector P,V;float Life,Size,Opacity;};
struct FPropWash{
 FVector Origin,Axis;
 float Born,Load,Phase,Scale;
 int Side;
};
struct FSeaTrace {FVector Center,Side;float Born,Power;};
struct FWaterBurst { FVector Center; float Born; bool Heard=false; };
struct FPlumePoint { FVector P,V; float Age,Life,Size; int Kind; };
UCLASS()
class ABoat : public APawn{
 GENERATED_BODY()
public:
 ABoat();
 UPROPERTY(ReplicatedUsing=RebuildVessel) int32 Variant=0;
 UFUNCTION() void RebuildVessel();
 void Choose(int Index);
 static const FVesselSpec& Spec(int Index);
 const FVesselSpec& Model()const{return Spec(Variant);}
 int HealthPercent()const{return FMath::RoundToInt(100.f*HP/Model().Health);}
 void TrialFleet();
 UPROPERTY() class UMaterialInstanceDynamic* Finish=nullptr;
 UPROPERTY() class UPointLightComponent* CabinLamp;
 bool Walking=false,ReturnBridge=false;
 FVector2D DeckPoint=FVector2D::ZeroVector;
 float StepPhase=0,Bob=0;
 bool LeftStep=false;
 EStepFloor StepFloor()const;
 void PlayStep(EStepFloor Floor,bool Quick,bool Left);
 UPROPERTY() class UProceduralMeshComponent* PortDoor;
 UPROPERTY() class UProceduralMeshComponent* StarboardDoor;
 UPROPERTY(Replicated) bool DoorOpen=false;
 UFUNCTION(Server,Reliable) void SetDoorOpen(bool Open);
 float DoorProgress=0;
 double DoorX()const{return Variant==1?-368.:Variant==2?9.:-147.;}
 bool NearDoor()const;
 bool InDoorway()const;
 void ToggleDoor();
 void UpdateDoor(float D);
 bool InPassage()const;
 bool InsideCabin()const;
 void SetWalking(bool Enable);
 void WalkDeck(float D,float Forward,float Right,bool Quick);
 void DeckCamera(struct FMinimalViewInfo& Out)const;
 bool BridgeView=false,ClosedBridge=false;
 float LookYaw=0,LookPitch=-14;
 FVector HelmOrigin()const{return Variant==1?FVector(54,0,160):Variant==2?FVector(243,0,375):FVector(153,0,299);}
 bool InPort=false,OrbitPort=true;
 int Volume=80;
 void BuildHarbor();
 UPROPERTY() class UAudioComponent* Speakers;
 UPROPERTY() class USoundWaveProcedural* Stream;
 TSharedPtr<struct FVegaAudio> Mixer;
 int64 ReportAt=0;
 void MixSound(float T,float Storm,ABoat* Other);
 UPROPERTY(Replicated) float Flood=0;
 UPROPERTY(Replicated) float Heat=0;
 UPROPERTY(Replicated) float SunkAt=-1;
 UPROPERTY(Replicated) float PumpReady=0;
 UPROPERTY(Replicated) float DamageSide=1;
 UPROPERTY() class UPointLightComponent* Glow;
 UPROPERTY() class UProceduralMeshComponent* Plume;
 TArray<FPlumePoint> Puffs;
 TArray<FWaterBurst> Ripples;
 float WaterScale=1;
 float SurfaceZ(const FVector& Point,float Time)const;
 void Splash(FVector Point,float Born,float Now,float Storm);
 bool FreeView=false,HideGuide=false;
 FVector EyePosition=FVector::ZeroVector;
 FRotator EyeAngles=FRotator::ZeroRotator;
 float EyeFOV=77;
 void ToggleFreeView();
 void FlyCamera(APlayerController* PC,float D,float T);
 FRandomStream PlumeRandom{618};
 float LastBurst=-10,Emission=0,TrialStart=-1,SampleAt=0;
 int TrialStep=0;
 UFUNCTION(Server,Reliable) void Pump();
 UPROPERTY(ReplicatedUsing=RefreshScars) TArray<FHullScar> Scars;
 UFUNCTION() void RefreshScars();
 void DrawScar(int Index);
 void ReceiveHit(FVector Point,int Base,float T);
 const TCHAR* ZoneLabel(FVector Point)const;
 void ZoneTrial(float T);
 void LoseHull(int Amount,float T);
 void DamageTick(float D,float T,ABoat* Other);
 void UpdatePlume(float D,float T,float Storm,ABoat* Other);
 void DamageTrial(float T,ABoat* Other,bool Local);
 float SinkProgress(float T) const{return SunkAt<0?0.f:FMath::Clamp((T-SunkAt)/10.f,0.f,1.f);}
 bool Pumping(float T) const{return PumpReady>T+25.f;}
 UPROPERTY() class UProceduralMeshComponent* Coast;
 void BuildCoast();
 UPROPERTY() class UTexture2D* Chart=nullptr;
 static constexpr double Limit=190000.;
 static double Clearance(FVector P,FVector Axis);
 static bool OpenWater(FVector From,FVector To);
 // Autonomous pawns do not consume the engine's simulated-proxy movement stream.
 UPROPERTY(ReplicatedUsing=ReceivePose) FVector OwnerPose=FVector::ZeroVector;
 UFUNCTION() void ReceivePose();
 UPROPERTY(Replicated) float RudderRate=0;
 FVector Momentum=FVector::ZeroVector,Attitude=FVector::ZeroVector,Response=FVector::ZeroVector;
 UPROPERTY(Replicated) float PortPower=0;
 UPROPERTY(Replicated) float StarboardPower=0;
 UPROPERTY(Replicated) float Turn=0;
 UPROPERTY() class UProceduralMeshComponent* Steering;
 UPROPERTY() class UProceduralMeshComponent* PortLever;
 UPROPERTY() class UProceduralMeshComponent* StarboardLever;
 UPROPERTY() class UMaterialInstanceDynamic* Plotter;
 UPROPERTY() class UTexture2D* PlotImage=nullptr;
 TArray<FColor> CoastPixels;
 float PlotFocus=0,WheelAngle=0,PortAngle=0,StarboardAngle=0,PlotDelay=0;
 int PlotZoom=1;
 void UpdatePlot(float Delta,ABoat* Contact);
 bool ShowChart=false,CheckedMotion=false;
 void MoveVessel(float Delta,float Time,float Storm,ABoat* Other);
 void FloatVessel(float Delta,float Time,float Scale);
 void CheckMotion();
 UPROPERTY() class UProceduralMeshComponent* Sky;
 UPROPERTY() class UProceduralMeshComponent* Drops;
 UPROPERTY() class UMaterialInstanceDynamic* SkyMID;
 UPROPERTY() class ADirectionalLight* Sun;
 UPROPERTY() class UExponentialHeightFogComponent* Fog;
 TArray<FSeaDrop> Spray;
 TArray<FVector> FXPoints;
 TArray<FLinearColor> FXColors;
 TArray<FVector2D> FXUV;
 TArray<int32> FXIndices;
 FRandomStream WeatherRandom{8461};
 float SprayBudget=0;
 void UpdateWeather(float D,float T,float Storm,ABoat* Other);
 UPROPERTY() class UMaterialInstanceDynamic* SeaMID;
 TArray<FVector> Points;
 TArray<FVector2D> Gradients;
 TArray<FLinearColor> Masks;
 TArray<int32> Indices;
 TArray<FSeaTrace> Trail;
 TArray<FPropWash> Jets;
 FVector LastStern=FVector::ZeroVector,LastAxis=FVector::ZeroVector;
 float LastEmission=-1;
 float NextWake=0,PreviewAt=2;
 UPROPERTY() class UProceduralMeshComponent* Hull;
 UPROPERTY() class UProceduralMeshComponent* Ocean;
 UPROPERTY(Replicated) int32 HP=100;
 UPROPERTY(Replicated) int32 Slot=0;
 UPROPERTY(Replicated) float Speed=0;
 UPROPERTY(Replicated) float Flash=-10;
 // Two independent slots cover overlapping animations.
 UPROPERTY(Replicated) FDeckFlight FlightA;
 UPROPERTY(Replicated) FDeckFlight FlightB;
 UPROPERTY() class UProceduralMeshComponent* RoundFX;
 UPROPERTY() class UProceduralMeshComponent* SecondFX;
 TWeakObjectPtr<ABoat> PendingContact[2];
 float LastArrival[2]={-10,-10};
 int FlightFrame=0;
 void DrawFlight(const FDeckFlight& Shot,UProceduralMeshComponent* Ball,float T);
 void AnimateRound(float T);
 UPROPERTY() class UProceduralMeshComponent* PulseFX;
 UPROPERTY() class UPointLightComponent* PulseLight;
 const TCHAR* PulseName()const{return Variant==1?TEXT("Корсар"):Variant==2?TEXT("Кракен"):TEXT("Шторм");}
 int PulseDamage()const{return Variant==1?5:Variant==2?18:10;}
 float PulseDelay()const{return Variant==1?.58f:Variant==2?2.05f:1.15f;}
 FVector PulseOrigin()const;
 FVector SelectMark(FVector Source,float Born)const;
 FVector WorldMark(const FDeckFlight& Shot)const;
 EImpactTone ToneAt(FVector Mark)const;
 void PlayHullSound(ABoat* Vessel,const FDeckFlight& Shot,float Age);
 void UpdatePulse(float T);
 float PortThrottle=0,StarboardThrottle=0,Next=0,Orbit=0,Pitch=-14,Zoom=2300,Send=0;
 bool Fire=false,Bot=false,Loaded=false;
 void BeginPlay() override;
 void Tick(float D) override;
 void CalcCamera(float D,FMinimalViewInfo& Out) override;
 UFUNCTION(Server,Unreliable) void Drive(float LeftGas,float RightGas,float Helm,bool Shoot);
 ABoat* Rival();
 bool SoloMatch=false;
 bool CanReplaySolo(const ABoat* Opponent)const;
 bool ShowSoloGuide=true;
 bool CanShowSoloGuide(const ABoat* Opponent)const;
};
UCLASS()
class ASeaMode:public AGameModeBase{
 GENERATED_BODY()
public:
 ASeaMode();
 TMap<TWeakObjectPtr<AController>,int32> Requests;
 FString InitNewPlayer(APlayerController* P,const FUniqueNetIdRepl& Id,const FString& Options,const FString& Portal) override;
 void RestartPlayer(AController* P) override;
};
UCLASS()
class ASeaHUD:public AHUD{
 GENERATED_BODY()
public:
 int Previous=0,Page=0,Row=0,TestStep=0;
 float LastX=-1,LastY=-1;
 FString PortNumber=TEXT("7777");
 bool FreshPort=true,Leaving=false,Connecting=false,Failed=false;
 float JoinStarted=0;
 void DrawMenu(ABoat* B);
 void DrawHUD() override;
};
