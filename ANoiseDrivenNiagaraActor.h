// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

#include "NiagaraFunctionLibrary.h"
#include "Math/UnrealMathUtility.h"

#include "ANoiseDrivenNiagaraActor.generated.h"

UCLASS()
class HELL_API AANoiseDrivenNiagaraActor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AANoiseDrivenNiagaraActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	// Niagara component
	UPROPERTY(VisibleAnywhere, Category = "Niagara")
	UNiagaraComponent* NiagaraComponent;

	// Assign this in Editor
	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* NiagaraSystem;

	// Noise parameters
	UPROPERTY(EditAnywhere, Category = "Noise")
	float NoiseScale = 0.01f;

	UPROPERTY(EditAnywhere, Category = "Noise")
	float NoiseAmplitude = 500.0f;

	UPROPERTY(EditAnywhere, Category = "Noise")
	float TimeScale = 0.2f;

};
