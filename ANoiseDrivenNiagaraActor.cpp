// Fill out your copyright notice in the Description page of Project Settings.


#include "ANoiseDrivenNiagaraActor.h"


ANoiseNiagaraActor::ANoiseNiagaraActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ANoiseNiagaraActor::BeginPlay()
{
	Super::BeginPlay();

	if (!NiagaraSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("NiagaraSystem not assigned"));
		return;
	}

	const FVector ActorOrigin = GetActorLocation();

	TArray<FVector> Locations = Poisson::Generate2D(
		MinDistance,
		AreaSize,
		EmitterCount,
		FixedZ
	);

	for (const FVector& Location : Locations)
	{
		FVector WorldLocation = ActorOrigin + Location;

		// Optional debug visualization
		DrawDebugSphere(
			GetWorld(),
			Location,
			40.f,
			8,
			FColor::Green,
			true
		);

		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			NiagaraSystem,
			Location,
			FRotator::ZeroRotator,
			FVector::OneVector,
			true,   // auto destroy
			true    // auto activate
		);
	}
}