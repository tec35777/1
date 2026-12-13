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
 bool Rich=true;
 TArray<TArray<class UInstancedStaticMeshComponent*>> Schools;
 UPROPERTY() TArray<TObjectPtr<class UInstancedStaticMeshComponent>> Plankton;
 TArray<FVector> Rocks;
 TArray<FVector> FishPos, FishVel;
 TArray<float> EscapeTime, TailPhase;
 float Time=0, Yaw=0, Pitch=7, Phase=0, Noise=0, Flow=0;
 int64 Sample=0;
 bool Swim=false, Muted=false;
 void FillAudio();
};
