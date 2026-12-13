#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "Reef.generated.h"

UCLASS()
class AReefMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AReefMode();
};
UCLASS()
class ADiver : public APawn {
 GENERATED_BODY()
public:
 ADiver();
 void BeginPlay() override;
 void Tick(float Dt) override;
 UPROPERTY() TObjectPtr<class USoundWaveProcedural> Sea;
 UPROPERTY() TObjectPtr<class UAudioComponent> Sound;
 UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Extras;
 TArray<double> Heights;
 bool Rich=true,LastRich=false;
 int Quality=2,PreviousQuality=-1,TargetLines=0,PreviousLines=-1,PreviousHeight=0;
 int LastCount=0,LastCycle=-1;
 float BubbleClock=0;
 FVector BreathOrigin=FVector::ZeroVector;
 UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Bubbles;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Plants;
 UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> ReefLayers;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> WaveGrid;
 UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> SeaSkins;
 UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Shafts;
 TArray<FTransform> BubbleTransforms;
 TArray<TArray<class UInstancedStaticMeshComponent*>> Schools;
 UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Plankton;
 TArray<int8> Density;
 bool SolidAt(FVector At) const;
 bool ClearAt(FVector At,double Radius) const;
 TArray<FVector> Rocks;
 TArray<FVector> FishPos, FishVel;
 TArray<float> EscapeTime, TailPhase;
 float Time=0, Yaw=0, Pitch=7, Phase=0, Noise=0, Flow=0;
 int64 Sample=0;
 bool Swim=false, Muted=false;
 void FillAudio();
};
