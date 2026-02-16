// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

#include "NiagaraFunctionLibrary.h"
#include "Math/UnrealMathUtility.h"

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
	void ActivateEmittersByNoise();
	void StartGasEmission(UNiagaraComponent* SmokeEmitter);
	void StopGasEmission(UNiagaraComponent* SmokeEmitter);
	bool GetFloorHit(const FVector& XYLocation, FVector& OutHitLocation, AActor* IgnoreActor);

public:
	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* LavaSplashNiagaraSystem;

	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* SmokeNiagaraSystem;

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
	float ActivationThreshold = 0.6f;

private:
	UPROPERTY()
	TArray<UNiagaraComponent*> SpawnedSplashEmitters;
	
	UPROPERTY()
	TArray<UNiagaraComponent*> SpawnedSmokeEmitters;

	UPROPERTY()
	TArray<FVector> SplashLocations;

	FTimerHandle LavaSplashActivationTimerHandle;
};