// Fill out your copyright notice in the Description page of Project Settings.


#include "ANoiseDrivenNiagaraActor.h"

// Sets default values
AANoiseDrivenNiagaraActor::AANoiseDrivenNiagaraActor()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	NiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	RootComponent = NiagaraComponent;
}

// Called when the game starts or when spawned
void AANoiseDrivenNiagaraActor::BeginPlay()
{
	Super::BeginPlay();
	
	if (NiagaraSystem)
	{
		NiagaraComponent->SetAsset(NiagaraSystem);
		NiagaraComponent->Activate();
	}
}

// Called every frame
void AANoiseDrivenNiagaraActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float Time = GetWorld()->GetTimeSeconds() * TimeScale;

	const FVector NoiseInput(
		Time,
		Time * 1.37f,
		Time * 2.11f
	);

	const float NoiseValue = FMath::PerlinNoise3D(NoiseInput) * NoiseAmplitude;

	FVector NewLocation = GetActorLocation();
	NewLocation.Z = NoiseValue;

	SetActorLocation(NewLocation);
}

