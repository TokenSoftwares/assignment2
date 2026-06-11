// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetGameMode.h"
#include "Multiplayer/NetBaseCharacter.h"
#include "Multiplayer/NetDashBoundsVolume.h"
#include "Multiplayer/NetPlayerController.h"
#include "Multiplayer/NetPlayerState.h"
#include "Multiplayer/NetGameState.h"
#include "Multiplayer/NetAvatar.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerState.h"
#include "Assignment2.h"

ANetGameMode::ANetGameMode()
{
	PlayerControllerClass = ANetPlayerController::StaticClass();
	PlayerStateClass = ANetPlayerState::StaticClass();
	GameStateClass = ANetGameState::StaticClass();
	DefaultPawnClass = ANetAvatar::StaticClass();
	bStartPlayersAsSpectators = false;
}

void ANetGameMode::StartPlay()
{
	Super::StartPlay();

	if (!HasAuthority())
	{
		return;
	}

	if (ANetGameState* NetGameState = GetNetGameState())
	{
		NetGameState->SetGameResult(EGameResult::None);
		NetGameState->SetRoundTimeRemaining(RoundDuration);
		NetGameState->SetRoundActive(false);
		InitializeDashBoundsFromLevel();
	}
}

void ANetGameMode::InitializeDashBoundsFromLevel()
{
	float MinX = DashMapMinX;
	float MaxX = DashMapMaxX;
	float MinY = DashMapMinY;
	float MaxY = DashMapMaxY;
	bool bFoundVolume = false;

	for (TActorIterator<ANetDashBoundsVolume> It(GetWorld()); It; ++It)
	{
		if (It->bActiveDashBounds)
		{
			It->GetDashBoundsXY(MinX, MaxX, MinY, MaxY);
			bFoundVolume = true;
			break;
		}
	}

	if (ANetGameState* NetGameState = GetNetGameState())
	{
		NetGameState->InitializeDashBounds(MinX, MaxX, MinY, MaxY, bUseDashMapBounds);
	}

	if (bFoundVolume)
	{
		UE_LOG(
			LogAssignment2,
			Log,
			TEXT("Dash bounds from NetDashBoundsVolume: X[%.0f, %.0f] Y[%.0f, %.0f]"),
			MinX,
			MaxX,
			MinY,
			MaxY);
	}
	else
	{
		UE_LOG(
			LogAssignment2,
			Log,
			TEXT("Dash bounds from GameMode defaults: X[%.0f, %.0f] Y[%.0f, %.0f]"),
			MinX,
			MaxX,
			MinY,
			MaxY);
	}
}

void ANetGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (!HasAuthority() || !NewPlayer)
	{
		return;
	}

	// Assign team exactly once when the player joins (replicated via PlayerState).
	if (ANetPlayerState* NetPlayerState = NewPlayer->GetPlayerState<ANetPlayerState>())
	{
		AssignTeamForPlayer(NetPlayerState);
	}

	EnsurePlayerPossessed(NewPlayer);
	TryStartRound();
}

void ANetGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	if (!HasAuthority())
	{
		return;
	}

	// If a client leaves mid-match, pause the round until teams are valid again.
	if (bRoundTimerRunning && !CanStartRound())
	{
		GetWorldTimerManager().ClearTimer(RoundTimerHandle);
		bRoundTimerRunning = false;

		if (ANetGameState* NetGameState = GetNetGameState())
		{
			NetGameState->SetRoundActive(false);
		}

		UE_LOG(LogAssignment2, Log, TEXT("Round paused: waiting for players after disconnect."));
	}
}

bool ANetGameMode::IsActiveNetPlayer(const ANetPlayerState* PlayerState)
{
	return PlayerState && PlayerState->GetPlayerController() != nullptr;
}

FString ANetGameMode::GetPlayerDebugLabel(const ANetPlayerState* PlayerState)
{
	if (!PlayerState)
	{
		return TEXT("Unknown");
	}

	if (!PlayerState->GetNickname().IsEmpty())
	{
		return PlayerState->GetNickname();
	}

	return FString::Printf(TEXT("%s (PlayerId %d)"), *PlayerState->GetPlayerName(), PlayerState->GetPlayerId());
}

void ANetGameMode::EnsurePlayerPossessed(APlayerController* PlayerController)
{
	if (!PlayerController || !DefaultPawnClass)
	{
		return;
	}

	if (PlayerController->GetPawn())
	{
		return;
	}

	RestartPlayer(PlayerController);
}

void ANetGameMode::GetTeamCounts(int32& OutBlueCount, int32& OutRedCount) const
{
	OutBlueCount = 0;
	OutRedCount = 0;

	if (!GameState)
	{
		return;
	}

	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		const ANetPlayerState* NetPlayerState = Cast<ANetPlayerState>(PlayerState);
		if (!IsActiveNetPlayer(NetPlayerState))
		{
			continue;
		}

		switch (NetPlayerState->GetTeam())
		{
		case EPlayerTeam::Blue:
			++OutBlueCount;
			break;
		case EPlayerTeam::Red:
			++OutRedCount;
			break;
		default:
			break;
		}
	}
}

void ANetGameMode::AssignTeamForPlayer(ANetPlayerState* PlayerState)
{
	if (!PlayerState || !GameState)
	{
		return;
	}

	// Teams are assigned once at login. Swaps after Blue wins use SetTeam directly.
	if (PlayerState->GetTeam() != EPlayerTeam::None)
	{
		return;
	}

	int32 BlueCount = 0;
	int32 RedCount = 0;

	for (APlayerState* ExistingPlayerState : GameState->PlayerArray)
	{
		const ANetPlayerState* NetPlayerState = Cast<ANetPlayerState>(ExistingPlayerState);
		if (!NetPlayerState || NetPlayerState == PlayerState)
		{
			continue;
		}

		switch (NetPlayerState->GetTeam())
		{
		case EPlayerTeam::Blue:
			++BlueCount;
			break;
		case EPlayerTeam::Red:
			++RedCount;
			break;
		default:
			break;
		}
	}

	// Exactly one Blue. All other players become Red (up to MaxRedPlayers).
	if (BlueCount == 0)
	{
		PlayerState->SetTeam(EPlayerTeam::Blue);
	}
	else if (RedCount < MaxRedPlayers)
	{
		PlayerState->SetTeam(EPlayerTeam::Red);
	}
	else
	{
		PlayerState->SetTeam(EPlayerTeam::None);
		UE_LOG(LogAssignment2, Warning, TEXT("Player %s could not be assigned a team (Red team full)."), *PlayerState->GetPlayerName());
	}
}

bool ANetGameMode::CanStartRound() const
{
	int32 BlueCount = 0;
	int32 RedCount = 0;
	GetTeamCounts(BlueCount, RedCount);

	return BlueCount == 1 && RedCount >= 1;
}

void ANetGameMode::TryStartRound()
{
	if (!HasAuthority() || bRoundTimerRunning)
	{
		return;
	}

	if (!CanStartRound())
	{
		int32 BlueCount = 0;
		int32 RedCount = 0;
		GetTeamCounts(BlueCount, RedCount);
		UE_LOG(LogAssignment2, Log, TEXT("Waiting for teams before round start (Blue=%d, Red=%d)."), BlueCount, RedCount);
		return;
	}

	StartNewRound();
}

ANetGameState* ANetGameMode::GetNetGameState() const
{
	return GetGameState<ANetGameState>();
}

void ANetGameMode::StartNewRound()
{
	if (!HasAuthority() || !CanStartRound())
	{
		bRoundTimerRunning = false;
		bRoundRestartPending = false;

		if (ANetGameState* NetGameState = GetNetGameState())
		{
			NetGameState->SetGameResult(EGameResult::None);
			NetGameState->SetRoundActive(false);
		}

		UE_LOG(LogAssignment2, Log, TEXT("Round not started: need 1 Blue and at least 1 connected Red player."));
		return;
	}

	ANetGameState* NetGameState = GetNetGameState();
	if (!NetGameState)
	{
		return;
	}

	bRoundRestartPending = false;
	NetGameState->SetGameResult(EGameResult::None);
	NetGameState->SetRoundTimeRemaining(RoundDuration);
	NetGameState->SetRoundActive(true);

	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	GetWorldTimerManager().SetTimer(RoundTimerHandle, this, &ANetGameMode::OnRoundTimerTick, 1.0f, true);
	bRoundTimerRunning = true;

	UE_LOG(LogAssignment2, Log, TEXT("Round started: %0.f second timer."), RoundDuration);
}

void ANetGameMode::OnRoundTimerTick()
{
	ANetGameState* NetGameState = GetNetGameState();
	if (!NetGameState || !NetGameState->IsRoundActive())
	{
		return;
	}

	const float NewTime = NetGameState->GetRoundTimeRemaining() - 1.f;
	NetGameState->SetRoundTimeRemaining(NewTime);

	if (NewTime <= 0.f)
	{
		HandleBlueVictory();
	}
}

void ANetGameMode::HandlePlayerOverlap(ANetBaseCharacter* CharacterA, ANetBaseCharacter* CharacterB)
{
	if (!HasAuthority() || !CharacterA || !CharacterB)
	{
		return;
	}

	ANetGameState* NetGameState = GetNetGameState();
	if (!NetGameState || !NetGameState->IsRoundActive())
	{
		return;
	}

	const ANetPlayerState* PlayerStateA = CharacterA->GetPlayerState<ANetPlayerState>();
	const ANetPlayerState* PlayerStateB = CharacterB->GetPlayerState<ANetPlayerState>();
	if (!PlayerStateA || !PlayerStateB)
	{
		return;
	}

	const bool bRedTouchesBlue =
		(PlayerStateA->GetTeam() == EPlayerTeam::Red && PlayerStateB->GetTeam() == EPlayerTeam::Blue) ||
		(PlayerStateA->GetTeam() == EPlayerTeam::Blue && PlayerStateB->GetTeam() == EPlayerTeam::Red);

	if (bRedTouchesBlue)
	{
		HandleRedVictory();
	}
}

void ANetGameMode::HandleRedVictory()
{
	ANetGameState* NetGameState = GetNetGameState();
	if (!NetGameState || NetGameState->GetGameResult() != EGameResult::None)
	{
		return;
	}

	NetGameState->SetRoundActive(false);
	NetGameState->SetGameResult(EGameResult::RedWin);
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	bRoundTimerRunning = false;

	if (bRoundRestartPending)
	{
		return;
	}

	bRoundRestartPending = true;

	// Red win: no team swap — just reset and start a new round.
	GetWorldTimerManager().ClearTimer(RoundRestartHandle);
	GetWorldTimerManager().SetTimer(
		RoundRestartHandle,
		this,
		&ANetGameMode::RestartRoundAfterVictory,
		RoundRestartDelay,
		false);
}

void ANetGameMode::HandleBlueVictory()
{
	ANetGameState* NetGameState = GetNetGameState();
	if (!NetGameState || NetGameState->GetGameResult() != EGameResult::None)
	{
		return;
	}

	NetGameState->SetRoundActive(false);
	NetGameState->SetGameResult(EGameResult::BlueWin);
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	bRoundTimerRunning = false;

	if (bRoundRestartPending)
	{
		return;
	}

	bRoundRestartPending = true;

	// Blue win: swap one Red player into Blue, then restart the round.
	SwapBlueAndRedPlayer();

	GetWorldTimerManager().ClearTimer(RoundRestartHandle);
	GetWorldTimerManager().SetTimer(
		RoundRestartHandle,
		this,
		&ANetGameMode::RestartRoundAfterVictory,
		RoundRestartDelay,
		false);
}

void ANetGameMode::SwapBlueAndRedPlayer()
{
	if (!GameState)
	{
		return;
	}

	ANetPlayerState* BluePlayerState = nullptr;
	ANetPlayerState* FirstRedPlayerState = nullptr;

	// Iterate PlayerArray in join order. First connected Blue and first connected Red swap once.
	for (APlayerState* PlayerState : GameState->PlayerArray)
	{
		ANetPlayerState* NetPlayerState = Cast<ANetPlayerState>(PlayerState);
		if (!IsActiveNetPlayer(NetPlayerState))
		{
			continue;
		}

		if (NetPlayerState->GetTeam() == EPlayerTeam::Blue && !BluePlayerState)
		{
			BluePlayerState = NetPlayerState;
		}
		else if (NetPlayerState->GetTeam() == EPlayerTeam::Red && !FirstRedPlayerState)
		{
			FirstRedPlayerState = NetPlayerState;
		}
	}

	if (!BluePlayerState || !FirstRedPlayerState || BluePlayerState == FirstRedPlayerState)
	{
		UE_LOG(LogAssignment2, Warning, TEXT("SwapBlueAndRedPlayer: need two different connected players (one Blue, one Red)."));
		return;
	}

	const FString FormerBlueLabel = GetPlayerDebugLabel(BluePlayerState);
	const FString FormerRedLabel = GetPlayerDebugLabel(FirstRedPlayerState);

	// Single atomic swap on the server. PlayerState::Team replicates to all clients.
	BluePlayerState->SetTeam(EPlayerTeam::Red);
	FirstRedPlayerState->SetTeam(EPlayerTeam::Blue);

	UE_LOG(
		LogAssignment2,
		Log,
		TEXT("Team swap: %s (was Blue) <-> %s (was Red)"),
		*FormerBlueLabel,
		*FormerRedLabel);
}

void ANetGameMode::ResetPlayersForNewRound()
{
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PlayerController = Iterator->Get();
		if (!PlayerController)
		{
			continue;
		}

		APawn* Pawn = PlayerController->GetPawn();
		if (!Pawn)
		{
			EnsurePlayerPossessed(PlayerController);
			Pawn = PlayerController->GetPawn();
		}

		if (!Pawn)
		{
			continue;
		}

		if (ANetBaseCharacter* Character = Cast<ANetBaseCharacter>(Pawn))
		{
			Character->ResetForNewRound();
		}

		if (AActor* PlayerStart = FindPlayerStart(PlayerController))
		{
			const FVector SpawnLocation = PlayerStart->GetActorLocation();
			const FRotator SpawnRotation = PlayerStart->GetActorRotation();
			Pawn->SetActorLocationAndRotation(SpawnLocation, SpawnRotation, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

void ANetGameMode::RestartRoundAfterVictory()
{
	GetWorldTimerManager().ClearTimer(RoundRestartHandle);
	bRoundRestartPending = false;

	// Keep existing pawns possessed — reset state and teleport, do NOT call RestartPlayer.
	ResetPlayersForNewRound();

	bRoundTimerRunning = false;
	StartNewRound();
}
