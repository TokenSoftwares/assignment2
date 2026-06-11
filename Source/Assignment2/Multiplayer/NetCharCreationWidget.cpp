// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetCharCreationWidget.h"
#include "Multiplayer/NetGameInstance.h"
#include "Camera/CameraActor.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/PanelWidget.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UnrealType.h"
#include "Assignment2.h"

namespace NetLobbyWidget
{
	static const FName GameMapPath(TEXT("/Game/Maps/DashCrash"));
	static const FName CharAvatarTag(TEXT("CharAvatar"));
}

void UNetCharCreationWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ResolveWidgetReferences();
	EnsureNetworkFields();
	BindLobbyButtons();
	BindCustomizationButtons();
	ResolvePreviewCharacter();
	RefreshGenderLabel();

	if (UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>())
	{
		if (IPAddressText)
		{
			IPAddressText->SetText(FText::FromString(NetGameInstance->DefaultServerAddress));
		}

		const FString SavedNickname = NetGameInstance->GetPlayerNickname();
		if (NicknameText && !SavedNickname.IsEmpty())
		{
			NicknameText->SetText(FText::FromString(SavedNickname));
		}
	}
}

void UNetCharCreationWidget::ResolveWidgetReferences()
{
	if (!HostButton)
	{
		HostButton = btnHostGame;
	}
	if (!HostButton)
	{
		HostButton = Cast<UButton>(GetWidgetFromName(TEXT("btnHostGame")));
	}
	if (!HostButton)
	{
		HostButton = Cast<UButton>(GetWidgetFromName(TEXT("HostButton")));
	}

	if (!JoinButton)
	{
		JoinButton = btnJoinGame;
	}
	if (!JoinButton)
	{
		JoinButton = Cast<UButton>(GetWidgetFromName(TEXT("btnJoinGame")));
	}
	if (!JoinButton)
	{
		JoinButton = Cast<UButton>(GetWidgetFromName(TEXT("JoinButton")));
	}

	if (!IPAddressText)
	{
		IPAddressText = Cast<UEditableTextBox>(GetWidgetFromName(TEXT("IPAddressText")));
	}
	if (!NicknameText)
	{
		NicknameText = Cast<UEditableTextBox>(GetWidgetFromName(TEXT("NicknameText")));
	}

	if (!GenderButton)
	{
		GenderButton = Cast<UButton>(GetWidgetFromName(TEXT("GenderButton")));
	}
	if (!RandomizeButton)
	{
		RandomizeButton = Cast<UButton>(GetWidgetFromName(TEXT("RandomizeButton")));
	}
	if (!ChestLeftButton)
	{
		ChestLeftButton = Cast<UButton>(GetWidgetFromName(TEXT("Chest_L")));
	}
	if (!ChestRightButton)
	{
		ChestRightButton = Cast<UButton>(GetWidgetFromName(TEXT("Chest_R")));
	}
	if (!LegsLeftButton)
	{
		LegsLeftButton = Cast<UButton>(GetWidgetFromName(TEXT("Legs_L")));
	}
	if (!LegsRightButton)
	{
		LegsRightButton = Cast<UButton>(GetWidgetFromName(TEXT("Legs_R")));
	}
	if (!HandLeftButton)
	{
		HandLeftButton = Cast<UButton>(GetWidgetFromName(TEXT("Hand_L")));
	}
	if (!HandRightButton)
	{
		HandRightButton = Cast<UButton>(GetWidgetFromName(TEXT("Hand_R")));
	}
	if (!FaceButton)
	{
		FaceButton = Cast<UButton>(GetWidgetFromName(TEXT("FaceButton")));
	}
}

void UNetCharCreationWidget::EnsureNetworkFields()
{
	if (NicknameText && IPAddressText)
	{
		return;
	}

	UWidget* RootWidget = GetRootWidget();
	if (!RootWidget)
	{
		return;
	}

	NetworkFieldsBox = NewObject<UVerticalBox>(this);
	if (!NetworkFieldsBox)
	{
		return;
	}

	NetworkFieldsBox->SetVisibility(ESlateVisibility::Visible);

	if (!NicknameText)
	{
		NicknameText = NewObject<UEditableTextBox>(this);
		if (NicknameText)
		{
			NicknameText->SetHintText(FText::FromString(TEXT("Nickname")));
			if (UVerticalBoxSlot* NickSlot = NetworkFieldsBox->AddChildToVerticalBox(NicknameText))
			{
				NickSlot->SetPadding(FMargin(8.f, 8.f, 8.f, 4.f));
			}
		}
	}

	if (!IPAddressText)
	{
		IPAddressText = NewObject<UEditableTextBox>(this);
		if (IPAddressText)
		{
			IPAddressText->SetHintText(FText::FromString(TEXT("Server IP (e.g. 127.0.0.1:7777)")));
			if (UVerticalBoxSlot* IpSlot = NetworkFieldsBox->AddChildToVerticalBox(IPAddressText))
			{
				IpSlot->SetPadding(FMargin(8.f, 4.f, 8.f, 8.f));
			}
		}
	}

	if (UPanelWidget* Panel = Cast<UPanelWidget>(RootWidget))
	{
		Panel->AddChild(NetworkFieldsBox);
	}
}

void UNetCharCreationWidget::BindLobbyButtons()
{
	if (HostButton)
	{
		HostButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnHostClicked);
	}
	else
	{
		UE_LOG(LogAssignment2, Warning, TEXT("W_CharCreation: Host button not found (expected btnHostGame)."));
	}

	if (JoinButton)
	{
		JoinButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnJoinClicked);
	}
	else
	{
		UE_LOG(LogAssignment2, Warning, TEXT("W_CharCreation: Join button not found (expected btnJoinGame)."));
	}
}

void UNetCharCreationWidget::BindCustomizationButtons()
{
	if (GenderButton)
	{
		GenderButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnGenderClicked);
	}
	if (RandomizeButton)
	{
		RandomizeButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnRandomizeClicked);
	}
	if (ChestLeftButton)
	{
		ChestLeftButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnChestLeftClicked);
	}
	if (ChestRightButton)
	{
		ChestRightButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnChestRightClicked);
	}
	if (LegsLeftButton)
	{
		LegsLeftButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnLegsLeftClicked);
	}
	if (LegsRightButton)
	{
		LegsRightButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnLegsRightClicked);
	}
	if (HandLeftButton)
	{
		HandLeftButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnHandLeftClicked);
	}
	if (HandRightButton)
	{
		HandRightButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnHandRightClicked);
	}
	if (FaceButton)
	{
		FaceButton->OnClicked.AddDynamic(this, &UNetCharCreationWidget::OnFaceClicked);
	}
}

void UNetCharCreationWidget::ResolvePreviewCharacter()
{
	if (PreviewCharacter)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> TaggedActors;
	UGameplayStatics::GetAllActorsWithTag(World, NetLobbyWidget::CharAvatarTag, TaggedActors);
	for (AActor* Actor : TaggedActors)
	{
		if (ANetLobbyPreviewCharacter* Preview = Cast<ANetLobbyPreviewCharacter>(Actor))
		{
			PreviewCharacter = Preview;
			return;
		}
	}

	TArray<AActor*> PreviewActors;
	UGameplayStatics::GetAllActorsOfClass(World, ANetLobbyPreviewCharacter::StaticClass(), PreviewActors);
	if (PreviewActors.Num() > 0)
	{
		PreviewCharacter = Cast<ANetLobbyPreviewCharacter>(PreviewActors[0]);
	}
}

void UNetCharCreationWidget::RefreshGenderLabel() const
{
	const bool bIsMale = PreviewCharacter ? PreviewCharacter->GetIsMale() : true;
	const FText Label = FText::FromString(bIsMale ? TEXT("Male") : TEXT("Female"));

	if (UTextBlock* GenderLabel = Cast<UTextBlock>(GetWidgetFromName(TEXT("GenderText"))))
	{
		GenderLabel->SetText(Label);
	}

	if (FBoolProperty* IsMaleProp = FindFProperty<FBoolProperty>(GetClass(), TEXT("IsMale")))
	{
		IsMaleProp->SetPropertyValue_InContainer(const_cast<UNetCharCreationWidget*>(this), bIsMale);
	}
}

void UNetCharCreationWidget::HostSession()
{
	OnHostClicked();
}

void UNetCharCreationWidget::JoinSession()
{
	OnJoinClicked();
}

void UNetCharCreationWidget::OnHostClicked()
{
	UE_LOG(LogAssignment2, Log, TEXT("Host button clicked."));
	ApplyNicknameToGameInstance();

	if (UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>())
	{
		NetGameInstance->HostGame(NetGameInstance->GetGameMapName());
	}
	else if (UWorld* World = GetWorld())
	{
		UE_LOG(LogAssignment2, Warning, TEXT("NetGameInstance missing; using direct OpenLevel fallback."));
		UGameplayStatics::OpenLevel(World, NetLobbyWidget::GameMapPath, true, TEXT("listen"));
	}
}

void UNetCharCreationWidget::OnJoinClicked()
{
	UE_LOG(LogAssignment2, Log, TEXT("Join button clicked."));
	ApplyNicknameToGameInstance();

	if (UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>())
	{
		NetGameInstance->JoinGame(GetIPAddress(), NetGameInstance->GetGameMapName());
	}
	else if (APlayerController* PlayerController = GetOwningPlayer())
	{
		const FString TravelURL = FString::Printf(TEXT("%s/Game/Maps/DashCrash"), *GetIPAddress());
		UE_LOG(LogAssignment2, Warning, TEXT("NetGameInstance missing; ClientTravel fallback: %s"), *TravelURL);
		PlayerController->ClientTravel(TravelURL, ETravelType::TRAVEL_Absolute);
	}
}

void UNetCharCreationWidget::OnGenderClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->ToggleGender();
		RefreshGenderLabel();
	}
}

void UNetCharCreationWidget::OnRandomizeClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->RandomizeAppearance();
		RefreshGenderLabel();
	}
}

void UNetCharCreationWidget::OnChestLeftClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Chest, -1);
	}
}

void UNetCharCreationWidget::OnChestRightClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Chest, 1);
	}
}

void UNetCharCreationWidget::OnLegsLeftClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Legs, -1);
	}
}

void UNetCharCreationWidget::OnLegsRightClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Legs, 1);
	}
}

void UNetCharCreationWidget::OnHandLeftClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Hands, -1);
	}
}

void UNetCharCreationWidget::OnHandRightClicked()
{
	ResolvePreviewCharacter();
	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Hands, 1);
	}
}

void UNetCharCreationWidget::OnFaceClicked()
{
	ResolvePreviewCharacter();

	UWorld* World = GetWorld();
	APlayerController* PlayerController = GetOwningPlayer();
	if (!World || !PlayerController)
	{
		return;
	}

	ACameraActor* FaceCamera = nullptr;
	ACameraActor* BodyCamera = nullptr;

	TArray<AActor*> Cameras;
	UGameplayStatics::GetAllActorsOfClass(World, ACameraActor::StaticClass(), Cameras);
	for (AActor* Actor : Cameras)
	{
		const FString Label = Actor->GetActorLabel();
		if (Label.Contains(TEXT("FaceCamera")))
		{
			FaceCamera = Cast<ACameraActor>(Actor);
		}
		else if (Label.Contains(TEXT("BodyCamera")))
		{
			BodyCamera = Cast<ACameraActor>(Actor);
		}
	}

	ACameraActor* TargetCamera = FaceCamera ? FaceCamera : BodyCamera;
	if (TargetCamera)
	{
		PlayerController->SetViewTargetWithBlend(TargetCamera, 0.35f);
	}

	if (PreviewCharacter)
	{
		PreviewCharacter->CyclePart(ELobbyPreviewPart::Face, 1);
	}
}

void UNetCharCreationWidget::ApplyNicknameToGameInstance() const
{
	UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>();
	if (!NetGameInstance)
	{
		return;
	}

	if (NicknameText)
	{
		NetGameInstance->SetPlayerNickname(NicknameText->GetText().ToString());
	}
}

FString UNetCharCreationWidget::GetIPAddress() const
{
	if (IPAddressText)
	{
		const FString Address = IPAddressText->GetText().ToString().TrimStartAndEnd();
		if (!Address.IsEmpty())
		{
			return Address;
		}
	}

	if (const UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>())
	{
		return NetGameInstance->DefaultServerAddress;
	}

	return TEXT("127.0.0.1");
}
