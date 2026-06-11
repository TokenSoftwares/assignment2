// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Multiplayer/NetLobbyPreviewCharacter.h"
#include "NetCharCreationWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;
class UVerticalBox;
class UWidget;

/**
 * C++ base for W_CharCreation. Works with labwork widget names (btnHostGame, btnJoinGame).
 * Host/Join call UNetGameInstance; customization drives ANetLobbyPreviewCharacter in the lobby map.
 */
UCLASS()
class ASSIGNMENT2_API UNetCharCreationWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void HostSession();

	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void JoinSession();

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> HostButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> JoinButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> btnHostGame;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> btnJoinGame;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> IPAddressText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UEditableTextBox> NicknameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> GenderButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> RandomizeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChestLeftButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ChestRightButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> LegsLeftButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> LegsRightButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> HandLeftButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> HandRightButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> FaceButton;

	UPROPERTY()
	TObjectPtr<ANetLobbyPreviewCharacter> PreviewCharacter;

	UPROPERTY()
	TObjectPtr<UVerticalBox> NetworkFieldsBox;

	UFUNCTION()
	void OnHostClicked();

	UFUNCTION()
	void OnJoinClicked();

	UFUNCTION()
	void OnGenderClicked();

	UFUNCTION()
	void OnRandomizeClicked();

	UFUNCTION()
	void OnChestLeftClicked();

	UFUNCTION()
	void OnChestRightClicked();

	UFUNCTION()
	void OnLegsLeftClicked();

	UFUNCTION()
	void OnLegsRightClicked();

	UFUNCTION()
	void OnHandLeftClicked();

	UFUNCTION()
	void OnHandRightClicked();

	UFUNCTION()
	void OnFaceClicked();

	void ResolveWidgetReferences();
	void EnsureNetworkFields();
	void BindLobbyButtons();
	void BindCustomizationButtons();
	void ResolvePreviewCharacter();
	void RefreshGenderLabel() const;
	void ApplyNicknameToGameInstance() const;
	FString GetIPAddress() const;
};
