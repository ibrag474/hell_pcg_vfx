#include "Poisson.h"
#include "Math/UnrealMathUtility.h"

TArray<FVector> Poisson::Generate2D(
	float Radius,
	float AreaSize,
	int32 MaxPoints,
	float FixedZ,
	int32 K
)
{
	TArray<FVector> Points;
	TArray<FVector> Active;

	const float CellSize = Radius / FMath::Sqrt(2.f);
	const int32 GridSize = FMath::CeilToInt((AreaSize * 2) / CellSize);

	TArray<int32> Grid;
	Grid.Init(-1, GridSize * GridSize);

	auto GridIndex = [&](int32 X, int32 Y)
		{
			return X + Y * GridSize;
		};

	auto ToGrid = [&](const FVector& P)
		{
			int32 GX = (P.X + AreaSize) / CellSize;
			int32 GY = (P.Y + AreaSize) / CellSize;
			return FIntPoint(GX, GY);
		};

	// --- Initial random point ---
	FVector First(
		FMath::FRandRange(-AreaSize, AreaSize),
		FMath::FRandRange(-AreaSize, AreaSize),
		FixedZ
	);

	Points.Add(First);
	Active.Add(First);

	FIntPoint G = ToGrid(First);
	Grid[GridIndex(G.X, G.Y)] = 0;

	// --- Bridson loop ---
	while (Active.Num() > 0 && Points.Num() < MaxPoints)
	{
		int32 ActiveIndex = FMath::RandRange(0, Active.Num() - 1);
		FVector Center = Active[ActiveIndex];
		bool bFound = false;

		for (int32 i = 0; i < K; ++i)
		{
			float Angle = FMath::FRand() * TWO_PI;
			float Distance = FMath::FRandRange(Radius, 2.f * Radius);

			FVector Candidate(
				Center.X + FMath::Cos(Angle) * Distance,
				Center.Y + FMath::Sin(Angle) * Distance,
				FixedZ
			);

			if (Candidate.X < -AreaSize || Candidate.X > AreaSize ||
				Candidate.Y < -AreaSize || Candidate.Y > AreaSize)
			{
				continue;
			}

			FIntPoint CG = ToGrid(Candidate);
			bool bValid = true;

			for (int32 y = -2; y <= 2 && bValid; ++y)
				for (int32 x = -2; x <= 2 && bValid; ++x)
				{
					int32 NX = CG.X + x;
					int32 NY = CG.Y + y;

					if (NX < 0 || NY < 0 || NX >= GridSize || NY >= GridSize)
						continue;

					int32 Index = Grid[GridIndex(NX, NY)];
					if (Index != -1)
					{
						if (FVector::DistSquared(Points[Index], Candidate) < Radius * Radius)
						{
							bValid = false;
						}
					}
				}

			if (bValid)
			{
				Points.Add(Candidate);
				Active.Add(Candidate);
				Grid[GridIndex(CG.X, CG.Y)] = Points.Num() - 1;
				bFound = true;
				break;
			}
		}

		if (!bFound)
		{
			Active.RemoveAtSwap(ActiveIndex);
		}
	}

	return Points;
}