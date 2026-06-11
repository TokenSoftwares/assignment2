// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetNameplateWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

void UNetNameplateWidget::NativeConstruct()
{
	Super::NativeConstruct();
	EnsureDefaultWidgets();
}

void UNetNameplateWidget::EnsureDefaultWidgets()
{
	if (!WidgetTree || (NicknameLabel && TeamLabel))
	{
		return;
	}

	UVerticalBox* RootBox = Cast<UVerticalBox>(WidgetTree->RootWidget);
	if (!RootBox)
	{
		TeamOutline = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TeamOutline"));
		TeamOutline->SetPadding(FMargin(6.f, 4.f));
		TeamOutline->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.65f));

		RootBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
		TeamOutline->AddChild(RootBox);
		WidgetTree->RootWidget = TeamOutline;
	}

	if (!NicknameLabel)
	{
		NicknameLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NicknameLabel"));
		FSlateFontInfo NicknameFont = NicknameLabel->GetFont();
		NicknameFont.Size = 14;
		NicknameLabel->SetFont(NicknameFont);
		NicknameLabel->SetJustification(ETextJustify::Center);

		if (UVerticalBoxSlot* NicknameSlot = RootBox->AddChildToVerticalBox(NicknameLabel))
		{
			NicknameSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 2.f));
		}
	}

	if (!TeamLabel)
	{
		TeamLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TeamLabel"));
		FSlateFontInfo TeamFont = TeamLabel->GetFont();
		TeamFont.Size = 12;
		TeamLabel->SetFont(TeamFont);
		TeamLabel->SetJustification(ETextJustify::Center);
		RootBox->AddChildToVerticalBox(TeamLabel);
	}
}

void UNetNameplateWidget::SetDisplayText(const FString& InText)
{
	EnsureDefaultWidgets();

	if (NameLabel)
	{
		NameLabel->SetText(FText::FromString(InText));
		NameLabel->SetVisibility(ESlateVisibility::Visible);
	}

	if (NicknameLabel)
	{
		NicknameLabel->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (TeamLabel)
	{
		TeamLabel->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UNetNameplateWidget::SetPlayerInfo(
	const FString& Nickname,
	const FString& TeamName,
	const FLinearColor& TeamColor)
{
	EnsureDefaultWidgets();

	const bool bHasSplitLabels = NicknameLabel || TeamLabel;

	if (bHasSplitLabels)
	{
		if (NameLabel)
		{
			NameLabel->SetVisibility(ESlateVisibility::Collapsed);
		}

		if (NicknameLabel)
		{
			NicknameLabel->SetText(FText::FromString(Nickname.IsEmpty() ? TeamName : Nickname));
			NicknameLabel->SetVisibility(ESlateVisibility::Visible);
		}

		if (TeamLabel)
		{
			TeamLabel->SetText(FText::FromString(TeamName));
			TeamLabel->SetColorAndOpacity(FSlateColor(TeamColor));
			TeamLabel->SetVisibility(ESlateVisibility::Visible);
		}
	}
	else if (NameLabel)
	{
		const FString DisplayText = Nickname.IsEmpty()
			? TeamName
			: FString::Printf(TEXT("%s | %s"), *Nickname, *TeamName);
		NameLabel->SetText(FText::FromString(DisplayText));
		NameLabel->SetColorAndOpacity(FSlateColor(TeamColor));
		NameLabel->SetVisibility(ESlateVisibility::Visible);
	}

	if (TeamOutline)
	{
		TeamOutline->SetBrushColor(TeamColor.CopyWithNewOpacity(0.85f));
		TeamOutline->SetVisibility(ESlateVisibility::Visible);
	}
}
