// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetGameState.h"
#include "Net/UnrealNetwork.h"

ANetGameState::ANetGameState()
{
	bReplicates = true;
}

void ANetGameState::SetRoundTimeRemaining(float NewTime)
{
	if (!HasAuthority())
	{
		return;
	}

	const float ClampedTime = FMath::Max(0.f, NewTime);
	if (FMath::IsNearlyEqual(RoundTimeRemaining, ClampedTime))
	{
		return;
	}

	RoundTimeRemaining = ClampedTime;
	ForceNetUpdate();

	// Listen-server host does not receive OnRep; broadcast locally as well.
	OnRoundTimerChanged.Broadcast(RoundTimeRemaining);
}

void ANetGameState::SetGameResult(EGameResult NewResult)
{
	if (!HasAuthority())
	{
		return;
	}

	if (GameResult == NewResult)
	{
		return;
	}

	GameResult = NewResult;
	ForceNetUpdate();

	// Listen-server host does not receive OnRep; broadcast locally as well.
	OnGameResultChanged.Broadcast(GameResult);
}

void ANetGameState::SetRoundActive(bool bActive)
{
	if (HasAuthority())
	{
		bRoundActive = bActive;
	}
}

bool ANetGameState::GetDashMapBounds(float& OutMinX, float& OutMaxX, float& OutMinY, float& OutMaxY) const
{
	if (!bUseDashMapBounds)
	{
		return false;
	}

	OutMinX = DashMapMinX;
	OutMaxX = DashMapMaxX;
	OutMinY = DashMapMinY;
	OutMaxY = DashMapMaxY;
	return true;
}

void ANetGameState::InitializeDashBounds(float MinX, float MaxX, float MinY, float MaxY, bool bEnabled)
{
	if (!HasAuthority())
	{
		return;
	}

	bUseDashMapBounds = bEnabled;
	DashMapMinX = MinX;
	DashMapMaxX = MaxX;
	DashMapMinY = MinY;
	DashMapMaxY = MaxY;
}

void ANetGameState::OnRep_RoundTimeRemaining()
{
	OnRoundTimerChanged.Broadcast(RoundTimeRemaining);
}

void ANetGameState::OnRep_GameResult()
{
	OnGameResultChanged.Broadcast(GameResult);
}

void ANetGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANetGameState, RoundTimeRemaining);
	DOREPLIFETIME(ANetGameState, GameResult);
	DOREPLIFETIME(ANetGameState, bRoundActive);
	DOREPLIFETIME(ANetGameState, bUseDashMapBounds);
	DOREPLIFETIME(ANetGameState, DashMapMinX);
	DOREPLIFETIME(ANetGameState, DashMapMaxX);
	DOREPLIFETIME(ANetGameState, DashMapMinY);
	DOREPLIFETIME(ANetGameState, DashMapMaxY);
}
