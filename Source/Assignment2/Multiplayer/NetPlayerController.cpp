// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetPlayerController.h"
#include "Multiplayer/NetBaseCharacter.h"
#include "Multiplayer/NetGameInstance.h"
#include "Multiplayer/NetGameState.h"
#include "Multiplayer/NetMatchHudWidget.h"
#include "Multiplayer/NetPlayerState.h"
#include "Multiplayer/NetCharCreationWidget.h"
#include "Blueprint/UserWidget.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"
#include "Assignment2.h"

namespace NetPlayerControllerPaths
{
	static const TCHAR* DefaultIMC = TEXT("/Game/Input/IMC_Default.IMC_Default");
	static const TCHAR* CharCreationWidget = TEXT("/Game/Blueprints/UMG/W_CharCreation.W_CharCreation_C");
	static const TCHAR* MatchHudWidget = TEXT("/Game/Blueprints/UMG/W_MatchHud.W_MatchHud_C");
}

ANetPlayerController::ANetPlayerController()
{
	bReplicates = true;

	static ConstructorHelpers::FClassFinder<UNetCharCreationWidget> CharWidgetFinder(NetPlayerControllerPaths::CharCreationWidget);
	if (CharWidgetFinder.Succeeded())
	{
		CharCreationWidgetClass = CharWidgetFinder.Class;
	}

	static ConstructorHelpers::FClassFinder<UNetMatchHudWidget> HudWidgetFinder(NetPlayerControllerPaths::MatchHudWidget);
	if (HudWidgetFinder.Succeeded())
	{
		MatchHudWidgetClass = HudWidgetFinder.Class;
	}

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultIMCFinder(NetPlayerControllerPaths::DefaultIMC);
	if (DefaultIMCFinder.Succeeded())
	{
		DefaultMappingContexts.Add(DefaultIMCFinder.Object);
	}
}

void ANetPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalPlayerController())
	{
		return;
	}

	AddDefaultMappingContexts();

	if (const UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>())
	{
		if (NetGameInstance->IsLobbyMap())
		{
			ShowCharCreationWidget();
		}
		else
		{
			SyncLocalNicknameToServer();
			SetupGameplayInput();
			EnablePawnInput(GetPawn());
			SetupMatchHud();
		}
	}
}

void ANetPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideCharCreationWidget();
	TeardownMatchHud();
	Super::EndPlay(EndPlayReason);
}

void ANetPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();

	if (!IsLocalPlayerController())
	{
		return;
	}

	const UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>();
	if (NetGameInstance && !NetGameInstance->IsLobbyMap())
	{
		SetupMatchHud();
	}
}

void ANetPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!IsLocalPlayerController())
	{
		return;
	}

	AddDefaultMappingContexts();
}

void ANetPlayerController::AddDefaultMappingContexts()
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	bool bAddedAnyContext = false;
	for (UInputMappingContext* MappingContext : DefaultMappingContexts)
	{
		if (MappingContext)
		{
			Subsystem->AddMappingContext(MappingContext, 0);
			bAddedAnyContext = true;
		}
	}

	if (!bAddedAnyContext)
	{
		if (UInputMappingContext* FallbackContext = Cast<UInputMappingContext>(
			StaticLoadObject(UInputMappingContext::StaticClass(), nullptr, NetPlayerControllerPaths::DefaultIMC)))
		{
			Subsystem->AddMappingContext(FallbackContext, 0);
			UE_LOG(LogAssignment2, Log, TEXT("Loaded fallback IMC_Default for %s"), *GetName());
		}
		else
		{
			UE_LOG(LogAssignment2, Warning, TEXT("No input mapping contexts assigned on %s"), *GetName());
		}
	}
}

void ANetPlayerController::RefreshGameplayInput(APawn* InPawn)
{
	if (!IsLocalPlayerController())
	{
		return;
	}

	AddDefaultMappingContexts();
	SetupGameplayInput();

	APawn* TargetPawn = InPawn;
	if (!TargetPawn)
	{
		TargetPawn = GetPawn();
	}
	EnablePawnInput(TargetPawn);
}

void ANetPlayerController::EnablePawnInput(APawn* InPawn)
{
	if (!IsLocalPlayerController() || !InPawn)
	{
		return;
	}

	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	InPawn->EnableInput(this);

	if (InPawn->InputComponent)
	{
		InPawn->InputComponent->bBlockInput = false;
	}
}

void ANetPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (!IsLocalPlayerController())
	{
		return;
	}

	AddDefaultMappingContexts();
	SyncLocalNicknameToServer();
	SetupGameplayInput();
	EnablePawnInput(InPawn);
}

void ANetPlayerController::AcknowledgePossession(APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);

	if (!IsLocalPlayerController())
	{
		return;
	}

	AddDefaultMappingContexts();
	SetupGameplayInput();
	EnablePawnInput(InPawn);
}

void ANetPlayerController::SetupGameplayInput()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;

	SetInputMode(FInputModeGameOnly());
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);

	if (UGameViewportClient* ViewportClient = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
	{
		ViewportClient->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
		ViewportClient->SetMouseLockMode(EMouseLockMode::DoNotLock);
	}
}

void ANetPlayerController::ShowCharCreationWidget()
{
	if (CharCreationWidget)
	{
		return;
	}

	TSubclassOf<UNetCharCreationWidget> WidgetClass = CharCreationWidgetClass;
	if (!WidgetClass)
	{
		WidgetClass = LoadClass<UNetCharCreationWidget>(nullptr, NetPlayerControllerPaths::CharCreationWidget);
	}

	if (!WidgetClass)
	{
		UE_LOG(LogAssignment2, Warning, TEXT("%s: CharCreationWidgetClass not set (expected W_CharCreation)."), *GetName());
		return;
	}

	CharCreationWidget = CreateWidget<UNetCharCreationWidget>(this, WidgetClass);
	if (!CharCreationWidget)
	{
		return;
	}

	CharCreationWidget->AddToViewport();

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(CharCreationWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void ANetPlayerController::HideCharCreationWidget()
{
	if (CharCreationWidget)
	{
		CharCreationWidget->RemoveFromParent();
		CharCreationWidget = nullptr;
	}

	SetupGameplayInput();
}

void ANetPlayerController::SyncLocalNicknameToServer()
{
	const UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>();
	if (!NetGameInstance)
	{
		return;
	}

	const FString Nickname = NetGameInstance->GetPlayerNickname();
	if (!Nickname.IsEmpty())
	{
		ServerSetPlayerNickname(Nickname);
	}
}

void ANetPlayerController::ServerSetPlayerNickname_Implementation(const FString& Nickname)
{
	if (ANetPlayerState* NetPlayerState = GetPlayerState<ANetPlayerState>())
	{
		NetPlayerState->SetNickname(Nickname);
	}
}

void ANetPlayerController::RequestDash()
{
	if (ANetBaseCharacter* Character = Cast<ANetBaseCharacter>(GetPawn()))
	{
		Character->DoDash();
	}
}

void ANetPlayerController::SetupMatchHud()
{
	if (!IsLocalPlayerController() || MatchHudWidget)
	{
		return;
	}

	TSubclassOf<UNetMatchHudWidget> WidgetClass = MatchHudWidgetClass;
	if (!WidgetClass)
	{
		WidgetClass = LoadClass<UNetMatchHudWidget>(nullptr, NetPlayerControllerPaths::MatchHudWidget);
	}

	if (!WidgetClass)
	{
		WidgetClass = UNetMatchHudWidget::StaticClass();
		UE_LOG(LogAssignment2, Log, TEXT("%s: Using built-in match HUD (no W_MatchHud Blueprint found)."), *GetName());
	}

	MatchHudWidget = CreateWidget<UNetMatchHudWidget>(this, WidgetClass);
	if (!MatchHudWidget)
	{
		return;
	}

	MatchHudWidget->AddToViewport(0);

	if (!TryBindMatchHudToGameState())
	{
		GetWorldTimerManager().SetTimer(
			GameStateBindTimerHandle,
			this,
			&ANetPlayerController::RetryBindMatchHudToGameState,
			0.1f,
			true);
	}
}

void ANetPlayerController::RetryBindMatchHudToGameState()
{
	if (TryBindMatchHudToGameState())
	{
		GetWorldTimerManager().ClearTimer(GameStateBindTimerHandle);
	}
}

void ANetPlayerController::TeardownMatchHud()
{
	GetWorldTimerManager().ClearTimer(GameStateBindTimerHandle);
	UnbindGameStateDelegates();

	if (MatchHudWidget)
	{
		MatchHudWidget->RemoveFromParent();
		MatchHudWidget = nullptr;
	}
}

bool ANetPlayerController::TryBindMatchHudToGameState()
{
	if (!IsLocalPlayerController() || !MatchHudWidget)
	{
		return false;
	}

	ANetGameState* NetGameState = GetWorld() ? GetWorld()->GetGameState<ANetGameState>() : nullptr;
	if (!NetGameState)
	{
		return false;
	}

	if (BoundGameState.Get() != NetGameState)
	{
		UnbindGameStateDelegates();
		BoundGameState = NetGameState;
		NetGameState->OnRoundTimerChanged.AddDynamic(this, &ANetPlayerController::HandleRoundTimerChanged);
		NetGameState->OnGameResultChanged.AddDynamic(this, &ANetPlayerController::HandleGameResultChanged);
	}

	HandleRoundTimerChanged(NetGameState->GetRoundTimer());
	HandleGameResultChanged(NetGameState->GetGameResult());

	GetWorldTimerManager().ClearTimer(GameStateBindTimerHandle);
	return true;
}

void ANetPlayerController::UnbindGameStateDelegates()
{
	if (ANetGameState* NetGameState = BoundGameState.Get())
	{
		NetGameState->OnRoundTimerChanged.RemoveDynamic(this, &ANetPlayerController::HandleRoundTimerChanged);
		NetGameState->OnGameResultChanged.RemoveDynamic(this, &ANetPlayerController::HandleGameResultChanged);
	}

	BoundGameState = nullptr;
}

void ANetPlayerController::HandleRoundTimerChanged(float TimeRemaining)
{
	if (MatchHudWidget)
	{
		MatchHudWidget->UpdateTimerDisplay(TimeRemaining);
	}
}

void ANetPlayerController::HandleGameResultChanged(EGameResult Result)
{
	if (!MatchHudWidget)
	{
		return;
	}

	if (Result == EGameResult::None)
	{
		MatchHudWidget->HideGameResult();
	}
	else
	{
		MatchHudWidget->ShowGameResult(Result);
	}
}
