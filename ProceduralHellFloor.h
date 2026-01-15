// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "ProceduralMeshComponent.h"

#include "ProceduralHellFloor.generated.h"

UCLASS()
class HELL_API AProceduralHellFloor : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AProceduralHellFloor();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
    UPROPERTY(VisibleAnywhere)
    UProceduralMeshComponent* ProcMesh;

    void GenerateFloor();

    // Editable parameters
    UPROPERTY(EditAnywhere, Category = "Hell Floor")
    int32 GridSize = 100;

    UPROPERTY(EditAnywhere, Category = "Hell Floor")
    float TileSize = 100.f;

    UPROPERTY(EditAnywhere, Category = "Hell Floor")
    float HeightStrength = 120.f;

    UPROPERTY(EditAnywhere, Category = "Hell Floor")
    float NoiseScale = 0.05f;

};
