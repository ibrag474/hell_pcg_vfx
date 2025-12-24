// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Test.generated.h"

UCLASS()
class HELL_API ATest : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATest();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

private:
	// Shows the Niagara component (read-only)
	UPROPERTY(VisibleAnywhere, Category = "Niagara")
	UNiagaraComponent* NiagaraComp;

	// THIS is what lets you assign the system in the editor
	UPROPERTY(EditAnywhere, Category = "Niagara")
	UNiagaraSystem* NiagaraSystem;

	float Time = 0.f;

};
