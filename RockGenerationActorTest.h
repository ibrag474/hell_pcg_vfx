// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"
#include "RockGenerationActorTest.generated.h"

UCLASS()
class HELL_API ARockGenerationActorTest : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARockGenerationActorTest();

protected:
	// Called when the game starts or when spawned
	virtual void OnConstruction(const FTransform& Transform) override;

public:

	UPROPERTY(EditAnywhere, Category = "Rock Generation")
	UMaterialInterface* RockMaterial;

	/* --- Cellular Automata --- */

	UPROPERTY(EditAnywhere, Category = "Rock Generation")
	int GridSize = 10;

	UPROPERTY()
	TArray<UProceduralMeshComponent*> SpawnedRocks;

	UPROPERTY(EditAnywhere, Category = "Rock Generation")
	float CellSize = 200.0f;

	TArray<bool> Grid;

	void ClearRocks();
	void InitializeGrid();
	void RunCellularAutomata(int Iterations);
	int CountNeighbors(int X, int Y);

	/* --- Rock Generation --- */

	void GenerateRocks();
	void SpawnRock(FVector Location);

	void GenerateRockMesh(
		TArray<FVector>& Vertices,
		TArray<int32>& Triangles,
		TArray<FVector>& Normals
	);

	float FractalNoise3D(FVector P);

private:
	FRandomStream RandomStream;
};
