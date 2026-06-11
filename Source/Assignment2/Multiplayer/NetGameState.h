// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Multiplayer/NetTypes.h"
#include "NetGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundTimerChanged, float, TimeRemaining);

/**
 * Replicated global match state: round timer and win result.
 */
UCLASS()
class ASSIGNMENT2_API ANetGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ANetGameState();

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	float GetRoundTimeRemaining() const { return RoundTimeRemaining; }

	/** Alias for HUD binding (replicated seconds remaining). */
	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	float GetRoundTimer() const { return RoundTimeRemaining; }

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	EGameResult GetGameResult() const { return GameResult; }

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	bool IsRoundActive() const { return bRoundActive; }

	/** Replicated dash arena bounds (set by GameMode at match start). */
	UFUNCTION(BlueprintPure, Category = "Multiplayer|Dash")
	bool GetDashMapBounds(float& OutMinX, float& OutMaxX, float& OutMinY, float& OutMaxY) const;

	/** Server-only: copies bounds from GameMode so clients can clamp dash targets. */
	void InitializeDashBounds(float MinX, float MaxX, float MinY, float MaxY, bool bEnabled);

	/** Server-only setters */
	void SetRoundTimeRemaining(float NewTime);
	void SetGameResult(EGameResult NewResult);
	void SetRoundActive(bool bActive);

	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnRoundTimerChanged OnRoundTimerChanged;

	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnGameResultChanged OnGameResultChanged;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_RoundTimeRemaining, BlueprintReadOnly, Category = "Multiplayer")
	float RoundTimeRemaining = 30.f;

	UPROPERTY(ReplicatedUsing = OnRep_GameResult, BlueprintReadOnly, Category = "Multiplayer")
	EGameResult GameResult = EGameResult::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Multiplayer")
	bool bRoundActive = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Multiplayer|Dash")
	bool bUseDashMapBounds = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Multiplayer|Dash")
	float DashMapMinX = -2500.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Multiplayer|Dash")
	float DashMapMaxX = 2500.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Multiplayer|Dash")
	float DashMapMinY = -2500.f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Multiplayer|Dash")
	float DashMapMaxY = 2500.f;

	UFUNCTION()
	void OnRep_RoundTimeRemaining();

	UFUNCTION()
	void OnRep_GameResult();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
