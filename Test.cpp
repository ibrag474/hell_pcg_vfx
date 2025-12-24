// Fill out your copyright notice in the Description page of Project Settings.


#include "Test.h"

// Sets default values
ATest::ATest()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	NiagaraComp = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NiagaraComponent"));
	RootComponent = NiagaraComp;

	NiagaraComp->SetAutoActivate(false);
}

// Called when the game starts or when spawned
void ATest::BeginPlay()
{
	Super::BeginPlay();
	
	if (NiagaraSystem)
	{
		NiagaraComp->SetAsset(NiagaraSystem);
		NiagaraComp->Activate();
	}

	NiagaraComp->SetFloatParameter(TEXT("User.NoiseScale"), 50.f);
	NiagaraComp->SetFloatParameter(TEXT("User.Amplitude"), 300.f);
}

// Called every frame
void ATest::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	Time += DeltaTime;
	NiagaraComp->SetFloatParameter(TEXT("User.Time"), Time);
}

