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
		FVector FloorHitLocation;

		// Clamp to procedural hell floor
		if (!GetFloorHit(Location, FloorHitLocation, nullptr))
		{
			continue; // no floor found, skip spawn
		}

		// Optional debug visualization
		DrawDebugSphere(
			GetWorld(),
			FloorHitLocation,
			40.f,
			8,
			FColor::Green,
			false,
			60.f
		);

		UNiagaraComponent* LavaSplashNiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			LavaSplashNiagaraSystem,
			FloorHitLocation,
			FRotator::ZeroRotator,
			FVector::OneVector,
			false,   // auto destroy
			false    // auto activate
		);

		if (LavaSplashNiagaraComp)
		{
			SpawnedSplashEmitters.Add(LavaSplashNiagaraComp);
			SplashLocations.Add(FloorHitLocation);
		}

		FVector SmokeLocation = FloorHitLocation;
		SmokeLocation.Z -= 50.f;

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
		&ANoiseNiagaraActor::ActivateEmittersByNoise,
		FMath::RandRange(2.0f, 5.0f), // every 0.1 seconds
		true
	);
}

void ANoiseNiagaraActor::ActivateEmittersByNoise()
{
	if (SpawnedSplashEmitters.Num() == 0) return;

	float Time = GetWorld()->GetTimeSeconds();

	for (int32 i = 0; i < SpawnedSplashEmitters.Num(); ++i)
	{
		UNiagaraComponent* Splash = SpawnedSplashEmitters[i];
		UNiagaraComponent* Smoke = SpawnedSmokeEmitters.IsValidIndex(i)
			? SpawnedSmokeEmitters[i]
			: nullptr;

		if (!Splash || !SplashLocations.IsValidIndex(i))
			continue;

		FVector Pos = SplashLocations[i];

		// 3D evolving simplex-style noise using UE Perlin
		float NoiseValue = FMath::PerlinNoise3D(
			FVector(
				Pos.X * NoiseScale,
				Pos.Y * NoiseScale,
				Time * NoiseSpeed
			)
		);

		// Normalize from [-1,1] to [0,1]
		NoiseValue = (NoiseValue + 1.f) * 0.5f;

		if (NoiseValue > ActivationThreshold)
		{
			Splash->Activate(true);

			if (Smoke)
			{
				StartGasEmission(Smoke);
			}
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
			0.25f,                     // every 0.1 seconds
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

bool ANoiseNiagaraActor::GetFloorHit(const FVector& XYLocation, FVector& OutHitLocation, AActor* IgnoreActor)
{
	UWorld* World = GetWorld();
	if (!World) return false;

	FVector Start = FVector(XYLocation.X, XYLocation.Y, 10000.f);
	FVector End = FVector(XYLocation.X, XYLocation.Y, -10000.f);

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.bTraceComplex = true;
	Params.AddIgnoredActor(IgnoreActor);

	bool bHit = World->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);

	if (bHit)
	{
		OutHitLocation = Hit.ImpactPoint;
	}

	return bHit;
}