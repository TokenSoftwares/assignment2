// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/** Player team for Phase 2 tag gameplay. Replicated on ANetPlayerState. */
UENUM(BlueprintType)
enum class EPlayerTeam : uint8
{
	None UMETA(Hidden),
	Red  UMETA(DisplayName = "Red"),
	Blue UMETA(DisplayName = "Blue")
};

/** Authoritative round outcome set by ANetGameMode on the server. */
UENUM(BlueprintType)
enum class EGameResult : uint8
{
	None    UMETA(DisplayName = "None"),
	RedWin  UMETA(DisplayName = "Red Win"),
	BlueWin UMETA(DisplayName = "Blue Win")
};

#include "NetTypes.generated.h"

/** Broadcast when GameState replicates a new win result (Phase 3 UI hook). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGameResultChanged, EGameResult, Result);
