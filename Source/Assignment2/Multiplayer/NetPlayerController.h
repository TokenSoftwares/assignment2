O// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Multiplayer/NetTypes.h"
#include "NetPlayerController.generated.h"

class UInputMappingContext;
class UNetCharCreationWidget;
class UNetMatchHudWidget;
class ANetGameState;

/**
 * Per-player controller. Shows lobby UI and syncs local nickname to PlayerState.
 */
UCLASS()
class ASSIGNMENT2_API ANetPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANetPlayerController();

	/** Sends local GameInstance nickname to the server PlayerState. */
	void SyncLocalNicknameToServer();

	/** Optional dash input from controller-level binding (forwards to possessed pawn). */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void RequestDash();

	/** Re-applies game input mode and mapping contexts after possession/travel. */
	void RefreshGameplayInput(APawn* InPawn = nullptr);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void ReceivedPlayer() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* InPawn) override;

	/** Widget class for lobby host/join screen (Blueprint child: W_CharCreation). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Multiplayer|UI")
	TSubclassOf<UNetCharCreationWidget> CharCreationWidgetClass;

	/** Phase 3 HUD (timer + victory overlay). Blueprint child: W_MatchHud. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Multiplayer|UI")
	TSubclassOf<UNetMatchHudWidget> MatchHudWidgetClass;

	/** Input mapping contexts for gameplay maps. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	UPROPERTY()
	TObjectPtr<UNetCharCreationWidget> CharCreationWidget;

	UPROPERTY()
	TObjectPtr<UNetMatchHudWidget> MatchHudWidget;

	UPROPERTY()
	TWeakObjectPtr<ANetGameState> BoundGameState;

	FTimerHandle GameStateBindTimerHandle;

	void ShowCharCreationWidget();
	void HideCharCreationWidget();
	void SetupGameplayInput();
	void AddDefaultMappingContexts();
	void EnablePawnInput(APawn* InPawn);

	void SetupMatchHud();
	void TeardownMatchHud();
	bool TryBindMatchHudToGameState();
	void RetryBindMatchHudToGameState();
	void UnbindGameStateDelegates();

	UFUNCTION()
	void HandleRoundTimerChanged(float TimeRemaining);

	UFUNCTION()
	void HandleGameResultChanged(EGameResult Result);

	UFUNCTION(Server, Reliable)
	void ServerSetPlayerNickname(const FString& Nickname);
};
