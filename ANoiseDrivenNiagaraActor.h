// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

#include "NiagaraFunctionLibrary.h"
#include "Math/UnrealMathUtility.h"

#include "Components/SceneComponent.h"

#include "Poisson.h"

#include "ANoiseDrivenNiagaraActor.generated.h"


UCLASS()
class HELL_API ANoiseNiagaraActor : public AActor
{
	GENERATED_BODY()

public:
	ANoiseNiagaraActor();

protected:
	virtual void BeginPlay() override;

	void SpawnEmitters();
	bool GetFloorHit(const FVector& XYLocation, FVector& OutHitLocation, AActor* IgnoreActor);
	int32 CountHotNeighbors(int32 Index, float Radius);
	void RunSimulationStepForCell(int32 Index);
	void SeedHotspotForCell(int32 i);
	void UpdateCellForIndex(int32 i);
	void UpdateNiagaraForIndex(int32 i);
	void TriggerGasBurst(int32 Index, float timeout, float emitRadius);

public:
	UPROPERTY(EditAnywhere, Category = "Debug")
	bool DrawDebugSpheres = true;

	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* LavaSplashNiagaraSystem;

	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* SmokeNiagaraSystem;

	UPROPERTY(EditAnywhere, Category = "Niagara")
	bool EmitSmoke = true;

	UPROPERTY(EditAnywhere, Category = "Poisson")
	int32 EmitterCount = 100;

	UPROPERTY(EditAnywhere, Category = "Poisson")
	float MinDistance = 200.f;

	UPROPERTY(EditAnywhere, Category = "Poisson")
	float AreaSize = 100.f;

	UPROPERTY(EditAnywhere, Category = "Poisson")
	float FixedZ = 0.f;

	UPROPERTY(EditAnywhere, Category = "Noise")
	float NoiseScale = 0.002f;

	UPROPERTY(EditAnywhere, Category = "Noise")
	float NoiseSpeed = 0.2f;

	UPROPERTY(EditAnywhere, Category = "Noise")
	float ActivationThreshold = 0.8f;

	UPROPERTY(EditAnywhere, Category = "Cellular Automata")
	float HotProbability = 0.01f; // spontaneous ignition

	UPROPERTY(EditAnywhere, Category = "Cellular Automata")
	int32 HeatSpreadThreshold = 1; // neighbors required to ignite

	UPROPERTY(EditAnywhere, Category = "Cellular Automata")
	float CoolingChance = 0.3f; // chance hot cell cools

	UPROPERTY(EditAnywhere, Category = "Cellular Automata")
	FFloatInterval CellUpdateIntervalRange = FFloatInterval(1.5f, 3.0f);

private:
	UPROPERTY()
	TArray<UNiagaraComponent*> SpawnedSplashEmitters;
	
	UPROPERTY()
	TArray<UNiagaraComponent*> SpawnedSmokeEmitters;

	UPROPERTY()
	TArray<FVector> SplashLocations;

	UPROPERTY()
	TArray<int32> CellStates;

	UPROPERTY()
	TArray<FTimerHandle> PerEmitterTimers;

	FTimerHandle LavaSplashActivationTimerHandle;
	FTimerHandle CellularAutomataTimerHandle;

protected:
	UPROPERTY(VisibleAnywhere)
	USceneComponent* Root;
};