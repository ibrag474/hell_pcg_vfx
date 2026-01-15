#include "ProceduralHellFloor.h"
#include "Kismet/KismetMathLibrary.h"

AProceduralHellFloor::AProceduralHellFloor()
{
    PrimaryActorTick.bCanEverTick = false;

    ProcMesh = CreateDefaultSubobject<UProceduralMeshComponent>("ProceduralMesh");
    RootComponent = ProcMesh;

    ProcMesh->bUseAsyncCooking = true;
}

void AProceduralHellFloor::OnConstruction(const FTransform& Transform)
{
    GenerateFloor();
}

void AProceduralHellFloor::GenerateFloor()
{
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FColor> VertexColors;
    TArray<FProcMeshTangent> Tangents;

    int32 VertCount = (GridSize + 1) * (GridSize + 1);

    Vertices.SetNum(VertCount);
    UVs.SetNum(VertCount);
    Normals.SetNum(VertCount);

    int32 Index = 0;

    for (int32 Y = 0; Y <= GridSize; Y++)
    {
        for (int32 X = 0; X <= GridSize; X++)
        {
            float Noise = FMath::PerlinNoise2D(
                FVector2D(X, Y) * NoiseScale
            );

            // Crack shaping (Voronoi-like)
            float Crack = FMath::Abs(Noise);
            float Height = (1.f - Crack) * HeightStrength;

            Vertices[Index] = FVector(
                X * TileSize,
                Y * TileSize,
                Height
            );

            UVs[Index] = FVector2D(
                (float)X / GridSize,
                (float)Y / GridSize
            );

            Normals[Index] = FVector::UpVector;

            Index++;
        }
    }

    for (int32 Y = 0; Y < GridSize; Y++)
    {
        for (int32 X = 0; X < GridSize; X++)
        {
            int32 I0 = X + Y * (GridSize + 1);
            int32 I1 = I0 + 1;
            int32 I2 = I0 + (GridSize + 1);
            int32 I3 = I2 + 1;

            Triangles.Add(I0);
            Triangles.Add(I2);
            Triangles.Add(I1);

            Triangles.Add(I1);
            Triangles.Add(I2);
            Triangles.Add(I3);
        }
    }

    ProcMesh->ClearAllMeshSections();

    ProcMesh->CreateMeshSection(
        0,
        Vertices,
        Triangles,
        Normals,
        UVs,
        VertexColors,
        Tangents,
        true
    );

    ProcMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}