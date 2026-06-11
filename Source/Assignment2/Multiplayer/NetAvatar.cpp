// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetAvatar.h"
#include "Multiplayer/NetNameplateWidget.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ANetAvatar::ANetAvatar()
{
	ConfigureMannequinDefaults();
}

void ANetAvatar::ConfigureMannequinDefaults()
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MannequinMesh(
		TEXT("/Game/Mannequin/Character/Mesh/SK_Mannequin.SK_Mannequin"));
	if (MannequinMesh.Succeeded())
	{
		MeshComponent->SetSkeletalMesh(MannequinMesh.Object);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> MannequinAnimBP(
		TEXT("/Game/Mannequin/Character/Mesh/AnimBP_Mannequin.AnimBP_Mannequin_C"));
	if (MannequinAnimBP.Succeeded())
	{
		MeshComponent->SetAnimInstanceClass(MannequinAnimBP.Class);
	}

	MeshComponent->SetAnimationMode(EAnimationMode::AnimationBlueprint);

	if (!NameplateWidgetClass)
	{
		if (TSubclassOf<UNetNameplateWidget> LoadedClass = LoadClass<UNetNameplateWidget>(
			nullptr, TEXT("/Game/Blueprints/UMG/W_Nameplate.W_Nameplate_C")))
		{
			NameplateWidgetClass = LoadedClass;
		}
	}
}
