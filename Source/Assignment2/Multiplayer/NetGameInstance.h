// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "NetGameInstance.generated.h"

/**
 * Persists across level loads. Stores local player data and provides Host/Join travel.
 */
UCLASS()
class ASSIGNMENT2_API UNetGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UNetGameInstance();

	/** Lobby map shown on startup (character creation / join UI). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Multiplayer|Maps")
	FString LobbyMapPath;

	/** Gameplay map used when hosting or joining. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Multiplayer|Maps")
	FString GameMapPath;

	/** Default address shown in the join IP field. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Multiplayer")
	FString DefaultServerAddress;

	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void SetPlayerNickname(const FString& Nickname);

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	FString GetPlayerNickname() const { return PlayerNickname; }

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	FName GetLobbyMapName() const { return FName(*LobbyMapPath); }

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	FName GetGameMapName() const { return FName(*GameMapPath); }

	/** Opens MapName as a listen server. */
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void HostGame(FName MapName);

	/** Travels to Address and loads MapName on a remote listen server. */
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void JoinGame(const FString& Address, FName MapName);

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	bool IsLobbyMap() const;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	FString PlayerNickname;
};
