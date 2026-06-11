// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Volume.h"
#include "NetDashBoundsVolume.generated.h"

/**
 * Place in DashCrash (or any gameplay map) to define Red dash clamp bounds.
 * NetGameMode reads the first active volume at match start and replicates bounds via GameState.
 */
UCLASS()
class ASSIGNMENT2_API ANetDashBoundsVolume : public AVolume
{
	GENERATED_BODY()

public:
	ANetDashBoundsVolume();

	UFUNCTION(BlueprintPure, Category = "Multiplayer|Dash")
	void GetDashBoundsXY(float& OutMinX, float& OutMaxX, float& OutMinY, float& OutMaxY) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Multiplayer|Dash")
	bool bActiveDashBounds = true;
};
