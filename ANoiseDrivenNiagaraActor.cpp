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

		UNiagaraComponent* NiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			NiagaraSystem,
			Location,
			FRotator::ZeroRotator,
			FVector::OneVector,
			false,   // auto destroy
			false    // auto activate
		);

		if (NiagaraComp)
		{
			SpawnedEmitters.Add(NiagaraComp);
		}
	}

	GetWorld()->GetTimerManager().SetTimer(
		ActivationTimerHandle,
		this,
		&ANoiseNiagaraActor::ActivateRandomEmitters,
		0.1f, // every 0.1 seconds
		true
	);
}

void ANoiseNiagaraActor::ActivateRandomEmitters()
{
	if (SpawnedEmitters.Num() == 0) return;

	const int32 NumToActivate = FMath::RandRange(1, 3);

	for (int32 i = 0; i < NumToActivate; ++i)
	{
		int32 Index = FMath::RandRange(0, SpawnedEmitters.Num() - 1);
		UNiagaraComponent* Emitter = SpawnedEmitters[Index];

		if (Emitter && !Emitter->IsActive())
		{
			Emitter->Activate(true);
		}
	}
}