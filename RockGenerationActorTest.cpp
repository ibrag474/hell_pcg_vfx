#include "RockGenerationActorTest.h"
#include "Kismet/KismetMathLibrary.h"

ARockGenerationActorTest::ARockGenerationActorTest()
{
    PrimaryActorTick.bCanEverTick = false;
}

// Pagalbinë funkcija – iðvalo visus prieð tai sugeneruotus akmenis
void ARockGenerationActorTest::ClearRocks()
{
    for (UProceduralMeshComponent* Mesh : SpawnedRocks)
    {
        if (Mesh)
        {
            Mesh->DestroyComponent();
        }
    }
    SpawnedRocks.Empty();
    Grid.Empty();
}

void ARockGenerationActorTest::OnConstruction(const FTransform& Transform)
{
    UE_LOG(LogTemp, Warning, TEXT("=== AKMENU AUTOMATINIO TESTO PRADZIA ==="));
    UE_LOG(LogTemp, Warning, TEXT("GridSize,Time (ms)"));

    int32 OriginalGridSize = GridSize;

    for (int32 TestSize = 10; TestSize <= 400; TestSize += 10)
    {
        // 1. Iðvalome praeità iteracijà
        ClearRocks();

        // 2. Nustatome naujà GridSize
        GridSize = TestSize;
        Grid.SetNum(GridSize * GridSize);

        // 3. Fiksuotas seed – vienodos sàlygos kiekvienai iteracijai
        FMath::RandInit(42);
        RandomStream.Initialize(42);

        // 4. Matuojame
        double StartTime = FPlatformTime::Seconds();

        InitializeGrid();
        RunCellularAutomata(5);
        GenerateRocks();

        double EndTime = FPlatformTime::Seconds();
        double ExecutionTimeMs = (EndTime - StartTime) * 1000.0;

        // 5. CSV formato eilutë
        UE_LOG(LogTemp, Warning, TEXT("%d,%f"), GridSize, ExecutionTimeMs);
    }
}

void ARockGenerationActorTest::InitializeGrid()
{
    for (int i = 0; i < Grid.Num(); i++)
    {
        Grid[i] = FMath::FRand() < 0.45f;
    }
}

int ARockGenerationActorTest::CountNeighbors(int X, int Y)
{
    int Count = 0;
    for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++)
        {
            if (dx == 0 && dy == 0) continue;
            int nx = X + dx;
            int ny = Y + dy;
            if (nx < 0 || ny < 0 || nx >= GridSize || ny >= GridSize)
                Count++;
            else if (Grid[nx + ny * GridSize])
                Count++;
        }
    return Count;
}

void ARockGenerationActorTest::RunCellularAutomata(int Iterations)
{
    for (int iter = 0; iter < Iterations; iter++)
    {
        TArray<bool> NewGrid;
        NewGrid.SetNum(Grid.Num());
        for (int y = 0; y < GridSize; y++)
            for (int x = 0; x < GridSize; x++)
            {
                int Neighbors = CountNeighbors(x, y);
                bool Alive = Grid[x + y * GridSize];
                if (Alive)
                    NewGrid[x + y * GridSize] = Neighbors >= 4;
                else
                    NewGrid[x + y * GridSize] = Neighbors >= 5;
            }
        Grid = NewGrid;
    }
}

void ARockGenerationActorTest::GenerateRocks()
{
    FVector Origin = GetActorLocation();
    for (int y = 0; y < GridSize; y++)
        for (int x = 0; x < GridSize; x++)
        {
            if (!Grid[x + y * GridSize]) continue;

            float HalfSize = GridSize * CellSize * 0.5f;
            FVector Pos = Origin + FVector(
                x * CellSize - HalfSize,
                y * CellSize - HalfSize,
                0
            );
            Pos.X += RandomStream.FRandRange(-CellSize * 0.4f, CellSize * 0.4f);
            Pos.Y += RandomStream.FRandRange(-CellSize * 0.4f, CellSize * 0.4f);
            SpawnRock(Pos);
        }
}

void ARockGenerationActorTest::SpawnRock(FVector Location)
{
    UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
    Mesh->RegisterComponent();
    Mesh->AttachToComponent(GetRootComponent(),
        FAttachmentTransformRules::KeepRelativeTransform);
    Mesh->SetWorldLocation(Location);

    float Scale = RandomStream.FRandRange(0.7f, 1.5f);
    Mesh->SetWorldScale3D(FVector(Scale));

    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    GenerateRockMesh(Vertices, Triangles, Normals);

    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
    TArray<FProcMeshTangent> Tangents;
    Mesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, true);

    if (RockMaterial)
        Mesh->SetMaterial(0, RockMaterial);

    // Iðsaugome komponentà, kad vëliau galëtume iðtrinti
    SpawnedRocks.Add(Mesh);
}

// GenerateRockMesh ir FractalNoise3D lieka nepakeisti
void ARockGenerationActorTest::GenerateRockMesh(
    TArray<FVector>& Vertices,
    TArray<int32>& Triangles,
    TArray<FVector>& Normals)
{
    const int LatSegments = 12;
    const int LonSegments = 12;
    const float Radius = 80.0f;

    for (int lat = 0; lat <= LatSegments; lat++)
    {
        float theta = lat * PI / LatSegments;
        for (int lon = 0; lon <= LonSegments; lon++)
        {
            float phi = lon * 2 * PI / LonSegments;
            FVector P;
            P.X = FMath::Sin(theta) * FMath::Cos(phi);
            P.Y = FMath::Sin(theta) * FMath::Sin(phi);
            P.Z = FMath::Cos(theta);

            float large = FractalNoise3D(P * 1.0f) * 20.0f;
            float medium = FractalNoise3D(P * 3.0f) * 10.0f;
            float small = FractalNoise3D(P * 8.0f) * 5.0f;
            float Noise = large + medium + small;

            Vertices.Add(P * (Radius + Noise));
            Normals.Add(P);
        }
    }

    for (int lat = 0; lat < LatSegments; lat++)
        for (int lon = 0; lon < LonSegments; lon++)
        {
            int A = lat * (LonSegments + 1) + lon;
            int B = A + LonSegments + 1;
            Triangles.Add(A);   Triangles.Add(A + 1); Triangles.Add(B);
            Triangles.Add(B);   Triangles.Add(A + 1); Triangles.Add(B + 1);
        }
}

float ARockGenerationActorTest::FractalNoise3D(FVector P)
{
    float n = 0;
    n += FMath::PerlinNoise3D(P * 1.0f) * 1.0f;
    n += FMath::PerlinNoise3D(P * 2.0f) * 0.5f;
    n += FMath::PerlinNoise3D(P * 4.0f) * 0.25f;
    n += FMath::PerlinNoise3D(P * 8.0f) * 0.125f;
    return n;
}