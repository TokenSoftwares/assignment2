// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Multiplayer/NetGameMode.h"
#include "NetLobbyGameMode.generated.h"

class APlayerController;

/**
 * Lobby GameMode: no pawn spawn, no teams, no round timer.
 * Host/Join UI is shown by ANetPlayerController on the Lobby map.
 */
UCLASS()
class ASSIGNMENT2_API ANetLobbyGameMode : public ANetGameMode
{
	GENERATED_BODY()

public:
	ANetLobbyGameMode();

	virtual void StartPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
};
