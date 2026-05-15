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

    Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    RootComponent = Root;
}

void ANoiseNiagaraActor::BeginPlay()
{
    Super::BeginPlay();
    SpawnEmitters();
}

void ANoiseNiagaraActor::SpawnEmitters()
{
    FVector Origin = GetActorLocation();
    TArray<FVector> Locations = Poisson::Generate2D(MinDistance, AreaSize, EmitterCount, FixedZ);

    for (const FVector& Location : Locations)
    {
        FVector WorldLocation = Origin + Location;

        FVector FloorHitLocation;
        if (!GetFloorHit(WorldLocation, FloorHitLocation, nullptr))
            continue;

        UE_LOG(LogTemp, Warning, TEXT("%s"), *GetActorLocation().ToString());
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
			Splash->SetVariableFloat(TEXT("User.TerrainHeightAtXY"), FloorHitLocation.Z);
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

    // 🔥 Create independent timers per emitter
    PerEmitterTimers.SetNum(Num);

    for (int32 i = 0; i < Num; ++i)
    {
        float Interval = FMath::RandRange(CellUpdateIntervalRange.Min, CellUpdateIntervalRange.Max);

        float InitialDelay = FMath::FRandRange(0.f, Interval);

        GetWorld()->GetTimerManager().SetTimer(
            PerEmitterTimers[i],
            FTimerDelegate::CreateUObject(this, &ANoiseNiagaraActor::RunSimulationStepForCell, i),
            Interval,
            true,
            InitialDelay
        );
    }
}

//////////////////////////////////////////////////////////////////////////
// PER-EMITTER SIMULATION

void ANoiseNiagaraActor::RunSimulationStepForCell(int32 Index)
{
    if (!CellStates.IsValidIndex(Index)) return;

    SeedHotspotForCell(Index);
    UpdateCellForIndex(Index);
    UpdateNiagaraForIndex(Index);
}

//////////////////////////////////////////////////////////////////////////
// PERLIN SEED

void ANoiseNiagaraActor::SeedHotspotForCell(int32 i)
{
    float Time = GetWorld()->GetTimeSeconds();
    FVector Pos = SplashLocations[i];

    float NoiseValue = (FMath::PerlinNoise3D(
        FVector(Pos.X * NoiseScale, Pos.Y * NoiseScale, Time * NoiseSpeed)
    ) + 1.f) * 0.5f;

    if (NoiseValue > ActivationThreshold)
    {
        CellStates[i] = 2;
    }
}

//////////////////////////////////////////////////////////////////////////
// CELLULAR AUTOMATA (LOCAL UPDATE)

void ANoiseNiagaraActor::UpdateCellForIndex(int32 i)
{
    int32 CurrentState = CellStates[i];
    int32 HotNeighbors = CountHotNeighbors(i, MinDistance * 1.5f);

    if (CurrentState == 0)
    {
        CellStates[i] = (HotNeighbors >= HeatSpreadThreshold) ? 1 : 0;
    }
    else if (CurrentState == 1)
    {
        CellStates[i] = 2;
    }
    else if (CurrentState == 2)
    {
        CellStates[i] = (FMath::FRand() < CoolingChance) ? 0 : 2;
    }
}

//////////////////////////////////////////////////////////////////////////
// NIAGARA UPDATE (PER EMITTER)

void ANoiseNiagaraActor::UpdateNiagaraForIndex(int32 i)
{
    UNiagaraComponent* Splash = SpawnedSplashEmitters[i];
    UNiagaraComponent* Smoke = SpawnedSmokeEmitters.IsValidIndex(i) ? SpawnedSmokeEmitters[i] : nullptr;

    if (!Splash) return;

    int32 State = CellStates[i];

    float Heat = (State == 2) ? 1.0f : (State == 1) ? 0.6f : 0.4f;
    Splash->SetVariableFloat(TEXT("User.HeatIntensity"), Heat);
    Splash->Activate(true);

    if (DrawDebugSpheres)
    {
        FColor Color = (State == 2) ? FColor::Red : (State == 1) ? FColor::Yellow : FColor::Blue;
        DrawDebugSphere(GetWorld(), Splash->GetComponentLocation(), 40.f, 8, Color, false, 2.f);
    }

    if (Smoke && EmitSmoke)
    {
        float Strength = (State == 2) ? 0.6f : (State == 1) ? 0.3f : 0.2f;
        float Radius   = (State == 2) ? 120.f : (State == 1) ? 70.f : 40.f;
        
        FTimerHandle LocalTimerHandle;

        GetWorld()->GetTimerManager().SetTimer(
            LocalTimerHandle,
            [this, i, Strength, Radius]()
            {
                TriggerGasBurst(i, Strength, Radius);
            },
            1.0f,
            false
        );
    }
}

//////////////////////////////////////////////////////////////////////////
// FLOOR TRACE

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

//////////////////////////////////////////////////////////////////////////
// NEIGHBOR CHECK

int32 ANoiseNiagaraActor::CountHotNeighbors(int32 Index, float Radius)
{
    int32 Count = 0;
    if (!SplashLocations.IsValidIndex(Index)) return 0;

    FVector Center = SplashLocations[Index];

    for (int32 i = 0; i < SplashLocations.Num(); ++i)
    {
        if (i == Index) continue;

        if (CellStates[i] == 2 &&
            FVector2D::DistSquared(
                FVector2D(Center), 
                FVector2D(SplashLocations[i])
            ) <= Radius * Radius)
        {
            Count++;
        }
    }

    return Count;
}

//////////////////////////////////////////////////////////////////////////
// GAS BURST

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