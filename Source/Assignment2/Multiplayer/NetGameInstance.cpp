// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetGameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Assignment2.h"

UNetGameInstance::UNetGameInstance()
{
	LobbyMapPath = TEXT("/Game/Maps/Lobby");
	GameMapPath = TEXT("/Game/Maps/DashCrash");
	DefaultServerAddress = TEXT("127.0.0.1");
}

void UNetGameInstance::SetPlayerNickname(const FString& Nickname)
{
	PlayerNickname = Nickname.TrimStartAndEnd();
}

void UNetGameInstance::HostGame(FName MapName)
{
	if (MapName.IsNone())
	{
		MapName = GetGameMapName();
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogAssignment2, Error, TEXT("HostGame failed: no world."));
		return;
	}

	const FString MapPath = MapName.ToString();
	UE_LOG(LogAssignment2, Log, TEXT("HostGame -> OpenLevel(%s, listen)"), *MapPath);

	UGameplayStatics::OpenLevel(World, FName(*MapPath), true, TEXT("listen"));
}

void UNetGameInstance::JoinGame(const FString& Address, FName MapName)
{
	if (Address.IsEmpty())
	{
		UE_LOG(LogAssignment2, Warning, TEXT("JoinGame failed: empty address."));
		return;
	}

	if (MapName.IsNone())
	{
		MapName = GetGameMapName();
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(LogAssignment2, Error, TEXT("JoinGame failed: no world."));
		return;
	}

	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (!PlayerController)
	{
		UE_LOG(LogAssignment2, Error, TEXT("JoinGame failed: no player controller."));
		return;
	}

	const FString TrimmedAddress = Address.TrimStartAndEnd();
	const FString MapPath = MapName.ToString();

	FString TravelURL;
	if (MapPath.StartsWith(TEXT("/")))
	{
		TravelURL = TrimmedAddress + MapPath;
	}
	else
	{
		TravelURL = FString::Printf(TEXT("%s/%s"), *TrimmedAddress, *MapPath);
	}

	UE_LOG(LogAssignment2, Log, TEXT("JoinGame -> ClientTravel(%s)"), *TravelURL);
	PlayerController->ClientTravel(TravelURL, ETravelType::TRAVEL_Absolute);
}

bool UNetGameInstance::IsLobbyMap() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FString CurrentMapName = World->GetMapName();
	const FString LobbyMapName = FPackageName::GetLongPackageAssetName(LobbyMapPath);

	return CurrentMapName.Contains(LobbyMapName);
}
