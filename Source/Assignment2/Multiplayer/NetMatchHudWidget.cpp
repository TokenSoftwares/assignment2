// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetMatchHudWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"

void UNetMatchHudWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureDefaultWidgets();
	HideGameResult();
	UpdateTimerDisplay(0.f);
}

void UNetMatchHudWidget::EnsureDefaultWidgets()
{
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* RootCanvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!RootCanvas)
	{
		RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		WidgetTree->RootWidget = RootCanvas;
	}

	if (!TimerText)
	{
		TimerText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TimerText"));
		FSlateFontInfo TimerFont = TimerText->GetFont();
		TimerFont.Size = 56;
		TimerText->SetFont(TimerFont);
		TimerText->SetJustification(ETextJustify::Center);
		TimerText->SetColorAndOpacity(NormalTimerColor);

		if (UCanvasPanelSlot* TimerSlot = RootCanvas->AddChildToCanvas(TimerText))
		{
			TimerSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			TimerSlot->SetAlignment(FVector2D(0.5f, 0.f));
			TimerSlot->SetPosition(FVector2D(-120.f, 36.f));
			TimerSlot->SetSize(FVector2D(240.f, 80.f));
		}
	}

	if (!ResultsText)
	{
		ResultsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ResultsText"));
		FSlateFontInfo ResultsFont = ResultsText->GetFont();
		ResultsFont.Size = 64;
		ResultsText->SetFont(ResultsFont);
		ResultsText->SetJustification(ETextJustify::Center);
	}

	if (!ResultsOverlay)
	{
		UBorder* ResultsBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ResultsOverlay"));
		ResultsBorder->SetPadding(FMargin(24.f));
		ResultsBorder->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
		ResultsBorder->AddChild(ResultsText);
		ResultsOverlay = ResultsBorder;

		if (UCanvasPanelSlot* ResultSlot = RootCanvas->AddChildToCanvas(ResultsBorder))
		{
			ResultSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			ResultSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			ResultSlot->SetPosition(FVector2D(-240.f, -60.f));
			ResultSlot->SetSize(FVector2D(480.f, 120.f));
		}
	}
}

void UNetMatchHudWidget::UpdateTimerDisplay(float TimeRemaining)
{
	EnsureDefaultWidgets();

	if (!TimerText)
	{
		return;
	}

	const int32 Seconds = FMath::Max(0, FMath::CeilToInt(TimeRemaining));
	TimerText->SetText(FText::AsNumber(Seconds));

	const bool bWarning = Seconds > 0 && Seconds <= FMath::CeilToInt(WarningTimeThreshold);
	TimerText->SetColorAndOpacity(bWarning ? WarningTimerColor : NormalTimerColor);
}

void UNetMatchHudWidget::ShowGameResult(EGameResult Result)
{
	EnsureDefaultWidgets();

	if (Result == EGameResult::None)
	{
		HideGameResult();
		return;
	}

	const FString Message = GetResultMessage(Result);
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
		ResultsText->SetColorAndOpacity(
			Result == EGameResult::RedWin ? RedWinColor : BlueWinColor);
	}
}

void UNetMatchHudWidget::HideGameResult()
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

FString UNetMatchHudWidget::GetResultMessage(EGameResult Result)
{
	switch (Result)
	{
	case EGameResult::RedWin:
		return TEXT("Red Wins!");
	case EGameResult::BlueWin:
		return TEXT("Blue Wins!");
	default:
		return FString();
	}
}
