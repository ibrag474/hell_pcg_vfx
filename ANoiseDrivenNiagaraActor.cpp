// Fill out your copyright notice in the Description page of Project Settings.


#include "ANoiseDrivenNiagaraActor.h"


ANoiseNiagaraActor::ANoiseNiagaraActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ANoiseNiagaraActor::BeginPlay()
{
	Super::BeginPlay();

	if (!LavaSplashNiagaraSystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("LavaSplashNiagaraSystem not assigned"));
		return;
	}

	if (!SmokeNiagaraSystem) 
	{
		UE_LOG(LogTemp, Warning, TEXT("SmokeNiagaraSystem not assigned"));
		return;
	}

	SpawnEmitters();

	FTimerHandle RelocateTimerHandle;

	GetWorld()->GetTimerManager().SetTimer(
		RelocateTimerHandle,
		this,
		&ANoiseNiagaraActor::RelocateEmittersSmooth,
		10.0f,
		true
	);
}

void ANoiseNiagaraActor::SpawnEmitters()
{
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
			false,
			10.f
		);

		UNiagaraComponent* LavaSplashNiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			LavaSplashNiagaraSystem,
			Location,
			FRotator::ZeroRotator,
			FVector::OneVector,
			false,   // auto destroy
			false    // auto activate
		);

		if (LavaSplashNiagaraComp)
		{
			SpawnedSplashEmitters.Add(LavaSplashNiagaraComp);
		}

		FVector SmokeLocation = Location;
		SmokeLocation.Z -= 70.f;

		UNiagaraComponent* SmokeNiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			SmokeNiagaraSystem,
			SmokeLocation,
			FRotator::ZeroRotator,
			FVector::OneVector,
			false,   // auto destroy
			false    // auto activate
		);

		if (SmokeNiagaraComp)
		{
			SpawnedSmokeEmitters.Add(SmokeNiagaraComp);
		}
	}

	GetWorld()->GetTimerManager().SetTimer(
		LavaSplashActivationTimerHandle,
		this,
		&ANoiseNiagaraActor::ActivateRandomEmitters,
		1.0f, // every 0.1 seconds
		true
	);
}

void ANoiseNiagaraActor::ActivateRandomEmitters()
{
	if (SpawnedSplashEmitters.Num() == 0) return;

	const int32 NumToActivate = FMath::RandRange(1, 3);

	for (int32 i = 0; i < NumToActivate; ++i)
	{
		int32 Index = FMath::RandRange(0, SpawnedSplashEmitters.Num() - 1);
		UNiagaraComponent* LavaSplashEmitter = SpawnedSplashEmitters[Index];

		if (LavaSplashEmitter)
		{
			LavaSplashEmitter->Activate(true);
		}

		UNiagaraComponent* SmokeEmitter = SpawnedSmokeEmitters[Index];

		if (SmokeEmitter)
		{
			FTimerHandle LocalTimerHandle;

			GetWorld()->GetTimerManager().SetTimer(
				LocalTimerHandle,         // Timer handle
				[this, SmokeEmitter]()
				{
					StartGasEmission(SmokeEmitter);
				},
				0.7f,                     // every 0.1 seconds
				false                     // false = call only once
			);
		}
	}
}

void ANoiseNiagaraActor::StartGasEmission(UNiagaraComponent* SmokeEmitter)
{
	FTimerHandle LocalTimerHandle;

	if (SmokeEmitter)
	{
		SmokeEmitter->SetVariableBool(TEXT("User.EmitGas"), true);
		SmokeEmitter->Activate(true);

		GetWorld()->GetTimerManager().SetTimer(
			LocalTimerHandle,         // Timer handle
			[this, SmokeEmitter]()
			{
				StopGasEmission(SmokeEmitter);
			},
			0.5f,                     // every 0.1 seconds
			false                     // false = call only once
		);
	}
}

void ANoiseNiagaraActor::StopGasEmission(UNiagaraComponent* SmokeEmitter)
{
	if (SmokeEmitter)
	{
		SmokeEmitter->SetVariableBool(TEXT("User.EmitGas"), false);
	}
}

void ANoiseNiagaraActor::RelocateEmittersSmooth()
{
	FTimerHandle CleanupTimerHandle;
	// Store old emitters
	TArray<UNiagaraComponent*> OldSplash = SpawnedSplashEmitters;
	TArray<UNiagaraComponent*> OldSmoke = SpawnedSmokeEmitters;

	// Clear arrays (important!)
	SpawnedSplashEmitters.Empty();
	SpawnedSmokeEmitters.Empty();

	// Spawn new emitters immediately
	SpawnEmitters();

	for (UNiagaraComponent* Smoke : OldSmoke)
	{
		if (Smoke)
		{
			Smoke->SetVariableBool(TEXT("User.EmitGas"), false);
		}
	}

	// Final cleanup AFTER fade time
	GetWorld()->GetTimerManager().SetTimer(
		CleanupTimerHandle,
		[OldSplash, OldSmoke]()
		{
			for (UNiagaraComponent* C : OldSplash)
			{
				if (C)
				{
					//C->DeactivateImmediate();
					C->DestroyComponent();
				}
			}

			for (UNiagaraComponent* C : OldSmoke)
			{
				if (C)
				{
					C->DeactivateImmediate();
					C->DestroyComponent();
				}
			}
		},
		5.5f,
		false
	);
}