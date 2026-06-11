// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Multiplayer/NetTypes.h"
#include "NetGameMode.generated.h"

class ANetBaseCharacter;
class ANetGameState;
class ANetPlayerState;
class APlayerController;

/**
 * Server-only game authority. Teams, round timer, win conditions, and role swaps.
 */
UCLASS()
class ASSIGNMENT2_API ANetGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ANetGameMode();

	virtual void StartPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	/** Called from character overlap (server only). */
	void HandlePlayerOverlap(ANetBaseCharacter* CharacterA, ANetBaseCharacter* CharacterB);

protected:
	/** Red team capacity. Blue is always 1. */
	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Teams")
	int32 MaxRedPlayers = 4;

	/** Round length in seconds. */
	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Round")
	float RoundDuration = 30.f;

	/** How long victory UI stays up before server resets positions and starts a new round. */
	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Round")
	float RoundRestartDelay = 2.5f;

	/** Clamp Red dash destinations inside these XY bounds (replicated via GameState). */
	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Dash")
	bool bUseDashMapBounds = true;

	/** Fallback bounds when no NetDashBoundsVolume exists (DashCrash defaults). */
	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Dash", meta = (EditCondition = "bUseDashMapBounds"))
	float DashMapMinX = -1800.f;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Dash", meta = (EditCondition = "bUseDashMapBounds"))
	float DashMapMaxX = 1800.f;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Dash", meta = (EditCondition = "bUseDashMapBounds"))
	float DashMapMinY = -1200.f;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Dash", meta = (EditCondition = "bUseDashMapBounds"))
	float DashMapMaxY = 1200.f;

	/**
	 * Server-side team assignment — called once per player from PostLogin only.
	 * First joiner -> Blue, everyone else -> Red (up to MaxRedPlayers).
	 */
	void AssignTeamForPlayer(ANetPlayerState* PlayerState);

	void EnsurePlayerPossessed(APlayerController* PlayerController);

	void GetTeamCounts(int32& OutBlueCount, int32& OutRedCount) const;

	bool CanStartRound() const;

	void TryStartRound();

	void StartNewRound();

	void OnRoundTimerTick();

	void HandleRedVictory();

	/** Blue timer win: swap teams, then restart the round without destroying pawns. */
	void HandleBlueVictory();

	/**
	 * Phase 2 Blue-Red swap (Blue win only):
	 * Walk GameState->PlayerArray in order, find the current Blue player and the
	 * first Red player, then swap their replicated Team values exactly once.
	 * Pawns are NOT destroyed — only PlayerState::Team changes.
	 */
	void SwapBlueAndRedPlayer();

	static bool IsActiveNetPlayer(const ANetPlayerState* PlayerState);

	static FString GetPlayerDebugLabel(const ANetPlayerState* PlayerState);

	/** Reset dash state and teleport existing pawns; never destroys pawns. */
	void ResetPlayersForNewRound();

	void RestartRoundAfterVictory();

	/** Uses NetDashBoundsVolume in the level when present, otherwise EditDefaults bounds. */
	void InitializeDashBoundsFromLevel();

	ANetGameState* GetNetGameState() const;

	FTimerHandle RoundTimerHandle;
	FTimerHandle RoundRestartHandle;

	bool bRoundTimerRunning = false;
	bool bRoundRestartPending = false;
};
