// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NetNameplateWidget.generated.h"

class UTextBlock;
class UBorder;

/**
 * Floating nameplate above each player (nickname + team).
 * Blueprint child W_Nameplate:
 *   - TextBlock "NicknameLabel"
 *   - TextBlock "TeamLabel"
 *   - optional TextBlock "NameLabel" (single-line fallback)
 */
UCLASS()
class ASSIGNMENT2_API UNetNameplateWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetDisplayText(const FString& InText);

	void SetPlayerInfo(const FString& Nickname, const FString& TeamName, const FLinearColor& TeamColor);

protected:
	virtual void NativeConstruct() override;

	void EnsureDefaultWidgets();

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NicknameLabel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TeamLabel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NameLabel;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> TeamOutline;
};
