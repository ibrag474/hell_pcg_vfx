// Fill out your copyright notice in the Description page of Project Settings.

#include "ANoiseDrivenNiagaraActor.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Math/UnrealMathUtility.h"
#include "Math/Interval.h"

ANoiseNiagaraActor::ANoiseNiagaraActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ANoiseNiagaraActor::BeginPlay()
{
    Super::BeginPlay();
    SpawnEmitters();
}

void ANoiseNiagaraActor::SpawnEmitters()
{
    TArray<FVector> Locations = Poisson::Generate2D(MinDistance, AreaSize, EmitterCount, FixedZ);

    for (const FVector& Location : Locations)
    {
        FVector FloorHitLocation;
        if (!GetFloorHit(Location, FloorHitLocation, nullptr))
            continue;

        if (DrawDebugSpheres)
        {
            DrawDebugSphere(GetWorld(), FloorHitLocation, 40.f, 8, FColor::Green, false, 60.f);
        }

        UNiagaraComponent* Splash = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), LavaSplashNiagaraSystem,
            FloorHitLocation,
            FRotator::ZeroRotator,
            FVector::OneVector,
            false, false);

        if (Splash)
        {
            SpawnedSplashEmitters.Add(Splash);
            SplashLocations.Add(FloorHitLocation);
        }

        FVector SmokeLocation = FloorHitLocation;
        SmokeLocation.Z -= 150.f;

        UNiagaraComponent* Smoke = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), SmokeNiagaraSystem,
            SmokeLocation,
            FRotator::ZeroRotator,
            FVector::OneVector,
            false, false);

        if (Smoke)
        {
            SpawnedSmokeEmitters.Add(Smoke);
        }
    }

    int32 Num = SpawnedSplashEmitters.Num();
    CellStates.Init(0, Num);
    NextCellStates.Init(0, Num);

    // Timer 1: Perlin SEEDS hotspots
    GetWorld()->GetTimerManager().SetTimer(
        LavaSplashActivationTimerHandle,
        this,
        &ANoiseNiagaraActor::RunSimulationStep,
        FMath::RandRange(CellUpdateIntervalRange.Min, CellUpdateIntervalRange.Max),
        true
    );
}

void ANoiseNiagaraActor::RunSimulationStep()
{
    SeedHotspotsFromPerlin();     // Step 1: generate seeds
    UpdateCellularAutomata();     // Step 2: propagate once
}

void ANoiseNiagaraActor::SeedHotspotsFromPerlin()
{
    float Time = GetWorld()->GetTimeSeconds();

    for (int32 i = 0; i < SplashLocations.Num(); ++i)
    {
        FVector Pos = SplashLocations[i];

        float NoiseValue = (FMath::PerlinNoise3D(
            FVector(Pos.X * NoiseScale, Pos.Y * NoiseScale, Time * NoiseSpeed)
        ) + 1.f) * 0.5f;

        if (NoiseValue > ActivationThreshold)
        {
            CellStates[i] = 2; // DIRECTLY mark as HOT
        }
    }
}

void ANoiseNiagaraActor::UpdateCellularAutomata()
{
    if (CellStates.Num() == 0) return;

    const float NeighborRadius = MinDistance * 1.5f;

    for (int32 i = 0; i < CellStates.Num(); ++i)
    {
        int32 CurrentState = CellStates[i];
        int32 HotNeighbors = CountHotNeighbors(i, NeighborRadius);

        if (CurrentState == 0)
        {
            if (HotNeighbors >= HeatSpreadThreshold)
                NextCellStates[i] = 1;
            else
                NextCellStates[i] = 0;
        }
        else if (CurrentState == 1)
        {
            NextCellStates[i] = 2;
        }
        else if (CurrentState == 2)
        {
            if (FMath::FRand() < CoolingChance)
                NextCellStates[i] = 0;
            else
                NextCellStates[i] = 2;
        }
    }

    CellStates = NextCellStates;

    // NOW update Niagara based ONLY on CA state
    UpdateNiagaraFromCellState();
}

void ANoiseNiagaraActor::UpdateNiagaraFromCellState()
{
    for (int32 i = 0; i < SpawnedSplashEmitters.Num(); ++i)
    {
        UNiagaraComponent* Splash = SpawnedSplashEmitters[i];
        UNiagaraComponent* Smoke = SpawnedSmokeEmitters.IsValidIndex(i) ? SpawnedSmokeEmitters[i] : nullptr;

        if (!Splash) continue;

        bool bHot = CellStates[i] == 2;
		bool bHeatingUp = CellStates[i] == 1;
		bool bCool = CellStates[i] == 0;

        if (bHot)
        {
            Splash->SetVariableFloat(TEXT("User.HeatIntensity"), 1.0f);
            Splash->Activate(true);

            if (DrawDebugSpheres) 
            {
                DrawDebugSphere(GetWorld(), Splash->GetComponentLocation(), 40.f, 8, FColor::Red, false, 5.f);
            }

            if (Smoke)
            {
                TriggerGasBurst(i, 0.6f, 120.f);
            }
        }
        else if (bHeatingUp) {
            Splash->SetVariableFloat(TEXT("User.HeatIntensity"), 0.6f);
            Splash->Activate(true);

            if (DrawDebugSpheres)
            {
                DrawDebugSphere(GetWorld(), Splash->GetComponentLocation(), 40.f, 8, FColor::Yellow, false, 5.f);
            }

            if (Smoke)
            {
                TriggerGasBurst(i, 0.3f, 70.f);
            }
        }
        else if (bCool) {
            Splash->SetVariableFloat(TEXT("User.HeatIntensity"), 0.4f);
            Splash->Activate(true);

            if (DrawDebugSpheres)
            {
                DrawDebugSphere(GetWorld(), Splash->GetComponentLocation(), 40.f, 8, FColor::Blue, false, 5.f);
            }

            if (Smoke)
            {
                TriggerGasBurst(i, 0.2f, 40.f);
            }
        }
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

int32 ANoiseNiagaraActor::CountHotNeighbors(int32 Index, float Radius)
{
    int32 Count = 0;
    if (!SplashLocations.IsValidIndex(Index)) return 0;

    FVector Center = SplashLocations[Index];

    for (int32 i = 0; i < SplashLocations.Num(); ++i)
    {
        if (i == Index) continue;
        if (CellStates[i] == 2 && FVector::DistSquared(Center, SplashLocations[i]) <= Radius * Radius)
        {
            Count++;
        }
    }

    return Count;
}

void ANoiseNiagaraActor::TriggerGasBurst(int32 Index, float timeout, float emitRadius)
{
    if (!SpawnedSmokeEmitters.IsValidIndex(Index))
        return;

    UNiagaraComponent* Smoke = SpawnedSmokeEmitters[Index];
    if (!Smoke)
        return;

    Smoke->SetVariableBool(TEXT("User.EmitGas"), true);
    Smoke->SetVariableFloat(TEXT("User.EmitRadius"), emitRadius);
    Smoke->Activate(true);

    FTimerHandle LocalTimerHandle;

    GetWorld()->GetTimerManager().SetTimer(
        LocalTimerHandle,
        [Smoke]()
        {
            if (Smoke)
            {
                Smoke->SetVariableBool(TEXT("User.EmitGas"), false);
            }
        },
        timeout,
        false
    );
}