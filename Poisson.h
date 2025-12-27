#pragma once

#include "CoreMinimal.h"

namespace Poisson
{
	TArray<FVector> Generate2D(
		float Radius,
		float AreaSize,
		int32 MaxPoints,
		float FixedZ,
		int32 K = 30
	);
}