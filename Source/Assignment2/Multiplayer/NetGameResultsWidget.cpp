// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetGameResultsWidget.h"
#include "Multiplayer/NetMatchHudWidget.h"
#include "Components/TextBlock.h"

void UNetGameResultsWidget::ShowGameResult(EGameResult Result)
{
	if (Result == EGameResult::None)
	{
		HideGameResult();
		return;
	}

	const FString Message = UNetMatchHudWidget::GetResultMessage(Result);
	if (Message.IsEmpty())
	{
		HideGameResult();
		return;
	}

	if (ResultsOverlay)
	{
		ResultsOverlay->SetVisibility(ESlateVisibility::Visible);
	}

	if (ResultsText)
	{
		ResultsText->SetText(FText::FromString(Message));
	}
}

void UNetGameResultsWidget::HideGameResult()
{
	if (ResultsOverlay)
	{
		ResultsOverlay->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (ResultsText)
	{
		ResultsText->SetText(FText::GetEmpty());
	}
}
