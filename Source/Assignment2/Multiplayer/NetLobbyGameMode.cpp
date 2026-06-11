// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetLobbyGameMode.h"
#include "Multiplayer/NetPlayerController.h"
#include "Multiplayer/NetPlayerState.h"
#include "GameFramework/GameModeBase.h"

ANetLobbyGameMode::ANetLobbyGameMode()
{
	DefaultPawnClass = nullptr;
	bStartPlayersAsSpectators = true;
}

void ANetLobbyGameMode::StartPlay()
{
	// Skip match setup (timer, dash bounds, teams) on the lobby map.
	AGameModeBase::StartPlay();
}

void ANetLobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	// Skip team assignment and round start — lobby only needs the creation UI.
	AGameModeBase::PostLogin(NewPlayer);
}
