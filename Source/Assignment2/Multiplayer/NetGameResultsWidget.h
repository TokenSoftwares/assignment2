// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Multiplayer/NetTypes.h"
#include "NetGameResultsWidget.generated.h"

class UTextBlock;
class UWidget;

/**
 * Optional standalone victory overlay (Blueprint child: W_GameResults).
 * TextBlock "ResultsText", optional container "ResultsOverlay".
 */
UCLASS()
class ASSIGNMENT2_API UNetGameResultsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowGameResult(EGameResult Result);
	void HideGameResult();

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ResultsOverlay;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ResultsText;
};
