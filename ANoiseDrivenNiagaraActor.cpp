// Fill out your copyright notice in the Description page of Project Settings.

#include "ANoiseDrivenNiagaraActor.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "DrawDebugHelpers.h"
#include "TimerManager.h"
#include "Math/UnrealMathUtility.h"

ANoiseNiagaraActor::ANoiseNiagaraActor()
{
    PrimaryActorTick.bCanEverTick = false;

    // Default CA parameters
    HeatSpreadThreshold = 2;
    HotProbability = 0.01f;  // small chance per CA update
    CellUpdateInterval = 0.2f; // seconds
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
    TArray<FVector> Locations = Poisson::Generate2D(MinDistance, AreaSize, EmitterCount, FixedZ);

    for (const FVector& Location : Locations)
    {
        FVector FloorHitLocation;
        if (!GetFloorHit(Location, FloorHitLocation, nullptr))
            continue;

        DrawDebugSphere(GetWorld(), FloorHitLocation, 40.f, 8, FColor::Green, false, 60.f);

        // Spawn Lava Splash
        UNiagaraComponent* LavaSplashNiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), LavaSplashNiagaraSystem, FloorHitLocation, FRotator::ZeroRotator, FVector::OneVector, false, false
        );

        if (LavaSplashNiagaraComp)
        {
            SpawnedSplashEmitters.Add(LavaSplashNiagaraComp);
            SplashLocations.Add(FloorHitLocation);
        }

        // Spawn Smoke
        FVector SmokeLocation = FloorHitLocation;
        SmokeLocation.Z -= 50.f;

        UNiagaraComponent* SmokeNiagaraComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
            GetWorld(), SmokeNiagaraSystem, SmokeLocation, FRotator::ZeroRotator, FVector::OneVector, false, false
        );

        if (SmokeNiagaraComp)
        {
            SpawnedSmokeEmitters.Add(SmokeNiagaraComp);
        }
    }

    // Initialize Cellular Automata
    int32 NumEmitters = SpawnedSplashEmitters.Num();
    CellStates.Init(0, NumEmitters);
    NextCellStates.Init(0, NumEmitters);

    // Seed 1–2 initial hotspots
    if (NumEmitters > 0)
    {
        int32 SeedIndex = FMath::RandRange(0, NumEmitters - 1);
        CellStates[SeedIndex] = 2; // HOT
        if (NumEmitters > 1)
        {
            int32 SeedIndex2 = FMath::RandRange(0, NumEmitters - 1);
            if (SeedIndex2 != SeedIndex)
                CellStates[SeedIndex2] = 2;
        }
    }

    // Activation Timer (Noise + Hotspots) every 2 seconds
    GetWorld()->GetTimerManager().SetTimer(
        LavaSplashActivationTimerHandle,
        this,
        &ANoiseNiagaraActor::ActivateEmittersByNoise,
        2.0f,
        true
    );

    // Cellular Automata Timer updates faster (0.2s) for smooth propagation
    GetWorld()->GetTimerManager().SetTimer(
        CellularAutomataTimerHandle,
        this,
        &ANoiseNiagaraActor::UpdateCellularAutomata,
        CellUpdateInterval,
        true,
        0.5f // slight delay so activation starts first
    );
}

void ANoiseNiagaraActor::ActivateEmittersByNoise()
{
    if (SpawnedSplashEmitters.Num() == 0) return;

    float Time = GetWorld()->GetTimeSeconds();

    UE_LOG(LogTemp, Warning, TEXT("-------------------"));

    for (int32 i = 0; i < SpawnedSplashEmitters.Num(); ++i)
    {
        UNiagaraComponent* Splash = SpawnedSplashEmitters[i];
        UNiagaraComponent* Smoke = SpawnedSmokeEmitters.IsValidIndex(i) ? SpawnedSmokeEmitters[i] : nullptr;

        if (!Splash || !SplashLocations.IsValidIndex(i))
            continue;

        FVector Pos = SplashLocations[i];

        // Perlin noise (optional, you can replace with your own noise logic)
        float NoiseValue = (FMath::PerlinNoise3D(FVector(Pos.X * NoiseScale, Pos.Y * NoiseScale, Time * NoiseSpeed)) + 1.f) * 0.5f;

        bool bHotSpot = CellStates.IsValidIndex(i) && CellStates[i] == 2;

        if (NoiseValue > ActivationThreshold || bHotSpot)
        {
            UE_LOG(LogTemp, Warning, TEXT("Noise value: %f"), NoiseValue);
            UE_LOG(LogTemp, Warning, TEXT("bHotSpot %s"), bHotSpot ? TEXT("true") : TEXT("false"));

            Splash->SetVariableFloat(TEXT("User.HeatIntensity"), bHotSpot ? 1.0f : NoiseValue);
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
    if (!SmokeEmitter) return;

    SmokeEmitter->SetVariableBool(TEXT("User.EmitGas"), true);
    SmokeEmitter->Activate(true);

    FTimerHandle LocalTimerHandle;
    GetWorld()->GetTimerManager().SetTimer(
        LocalTimerHandle,
        [this, SmokeEmitter]()
        {
            StopGasEmission(SmokeEmitter);
        },
        0.25f,
        false
    );
}

void ANoiseNiagaraActor::StopGasEmission(UNiagaraComponent* SmokeEmitter)
{
    if (!SmokeEmitter) return;
    SmokeEmitter->SetVariableBool(TEXT("User.EmitGas"), false);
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

    bool bHit = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);
    if (bHit) OutHitLocation = Hit.ImpactPoint;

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

void ANoiseNiagaraActor::UpdateCellularAutomata()
{
    if (CellStates.Num() == 0) return;

    const float NeighborRadius = MinDistance * 0.8f;

    for (int32 i = 0; i < CellStates.Num(); ++i)
    {
        int32 CurrentState = CellStates[i];
        int32 HotNeighbors = CountHotNeighbors(i, NeighborRadius);

        if (CurrentState == 0) // Cold
        {
            if (HotNeighbors >= HeatSpreadThreshold || FMath::FRand() < HotProbability)
                NextCellStates[i] = 1; // Heating
            else
                NextCellStates[i] = 0;
        }
        else if (CurrentState == 1) // Heating -> Hot
        {
            NextCellStates[i] = 2;
        }
        else if (CurrentState == 2) // Hot -> Cool
        {
            if (FMath::FRand() < CoolingChance)
                NextCellStates[i] = 0;
            else
                NextCellStates[i] = 2;
        }
    }

    CellStates = NextCellStates;
}