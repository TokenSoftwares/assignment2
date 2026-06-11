// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Multiplayer/NetTypes.h"
#include "NetPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNetPlayerTeamChanged, EPlayerTeam, NewTeam);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNetPlayerNicknameChanged, FString, NewNickname);

/**
 * Per-player replicated state visible to all clients.
 */
UCLASS()
class ASSIGNMENT2_API ANetPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ANetPlayerState();

	void SetNickname(const FString& Nickname);

	/** Server-only. Replicates team to all clients. */
	void SetTeam(EPlayerTeam NewTeam);

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	FString GetNickname() const { return Nickname; }

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	EPlayerTeam GetTeam() const { return Team; }

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	FString GetTeamName() const;

	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnNetPlayerTeamChanged OnTeamChanged;

	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnNetPlayerNicknameChanged OnNicknameChanged;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Nickname, BlueprintReadOnly, Category = "Multiplayer")
	FString Nickname;

	UPROPERTY(ReplicatedUsing = OnRep_Team, BlueprintReadOnly, Category = "Multiplayer")
	EPlayerTeam Team = EPlayerTeam::None;

	UFUNCTION()
	void OnRep_Nickname();

	UFUNCTION()
	void OnRep_Team();

	UFUNCTION(BlueprintImplementableEvent, Category = "Multiplayer")
	void OnTeamUpdated(EPlayerTeam NewTeam);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
