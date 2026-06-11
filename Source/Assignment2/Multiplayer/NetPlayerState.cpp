// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "Assignment2.h"

ANetPlayerState::ANetPlayerState()
{
	bReplicates = true;
	SetNetUpdateFrequency(64.f);
	SetMinNetUpdateFrequency(32.f);
}

void ANetPlayerState::SetNickname(const FString& InNickname)
{
	if (HasAuthority())
	{
		Nickname = InNickname.TrimStartAndEnd();
		ForceNetUpdate();
	}
}

void ANetPlayerState::SetTeam(EPlayerTeam NewTeam)
{
	if (!HasAuthority())
	{
		return;
	}

	if (Team == NewTeam)
	{
		return;
	}

	Team = NewTeam;
	ForceNetUpdate();

	// Server applies visuals immediately; clients receive the same via OnRep_Team.
	OnTeamChanged.Broadcast(Team);
	OnTeamUpdated(Team);

	UE_LOG(LogAssignment2, Log, TEXT("PlayerState %s assigned team %s"), *GetPlayerName(), *GetTeamName());
}

FString ANetPlayerState::GetTeamName() const
{
	switch (Team)
	{
	case EPlayerTeam::Red:
		return TEXT("Red");
	case EPlayerTeam::Blue:
		return TEXT("Blue");
	default:
		return TEXT("None");
	}
}

void ANetPlayerState::OnRep_Nickname()
{
	OnNicknameChanged.Broadcast(Nickname);
}

void ANetPlayerState::OnRep_Team()
{
	OnTeamChanged.Broadcast(Team);
	OnTeamUpdated(Team);

	UE_LOG(LogAssignment2, Log, TEXT("OnRep_Team: %s is now %s"), *GetPlayerName(), *GetTeamName());
}

void ANetPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANetPlayerState, Nickname);
	DOREPLIFETIME(ANetPlayerState, Team);
}
