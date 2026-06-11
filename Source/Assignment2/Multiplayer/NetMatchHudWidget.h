// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Multiplayer/NetTypes.h"
#include "NetMatchHudWidget.generated.h"

class UTextBlock;
class UWidget;

/**
 * Phase 3 HUD: round timer + victory overlay.
 * Blueprint child W_MatchHud should contain:
 *   - TextBlock "TimerText"
 *   - Widget "ResultsOverlay" (Canvas/Border)
 *   - TextBlock "ResultsText"
 */
UCLASS()
class ASSIGNMENT2_API UNetMatchHudWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateTimerDisplay(float TimeRemaining);
	void ShowGameResult(EGameResult Result);
	void HideGameResult();

	UFUNCTION(BlueprintPure, Category = "Multiplayer|UI")
	static FString GetResultMessage(EGameResult Result);

protected:
	virtual void NativeConstruct() override;

	/** Builds timer + results UI in C++ when no Blueprint child widgets exist. */
	void EnsureDefaultWidgets();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TimerText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ResultsOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultsText;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|UI")
	float WarningTimeThreshold = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|UI")
	FSlateColor NormalTimerColor = FSlateColor(FLinearColor::White);

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|UI")
	FSlateColor WarningTimerColor = FSlateColor(FLinearColor(1.f, 0.35f, 0.1f));

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|UI")
	FSlateColor RedWinColor = FSlateColor(FLinearColor(0.9f, 0.15f, 0.15f));

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|UI")
	FSlateColor BlueWinColor = FSlateColor(FLinearColor(0.15f, 0.45f, 1.f));
};
