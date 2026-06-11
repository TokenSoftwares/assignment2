// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NetLobbyPreviewCharacter.generated.h"

class USkeletalMeshComponent;
class USkeletalMesh;
class UAnimInstance;

UENUM(BlueprintType)
enum class ELobbyPreviewPart : uint8
{
	Chest UMETA(DisplayName = "Chest"),
	Legs UMETA(DisplayName = "Legs"),
	Hands UMETA(DisplayName = "Hands"),
	Face UMETA(DisplayName = "Face")
};

/**
 * Lobby-only preview actor (BP_StylizedCharacter). Separate from BP_NetAvatar gameplay pawn.
 * Placed in Lobby map with actor tag "CharAvatar".
 */
UCLASS()
class ASSIGNMENT2_API ANetLobbyPreviewCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANetLobbyPreviewCharacter();

	UFUNCTION(BlueprintCallable, Category = "Lobby|Preview")
	void ToggleGender();

	UFUNCTION(BlueprintCallable, Category = "Lobby|Preview")
	void RandomizeAppearance();

	UFUNCTION(BlueprintCallable, Category = "Lobby|Preview")
	void CyclePart(ELobbyPreviewPart Part, int32 Direction);

	UFUNCTION(BlueprintPure, Category = "Lobby|Preview")
	bool GetIsMale() const { return bIsMale; }

	UFUNCTION(Server, Reliable)
	void ServerToggleGender();

	UFUNCTION(Server, Reliable)
	void ServerRandomizeAppearance();

	UFUNCTION(Server, Reliable)
	void ServerCyclePart(ELobbyPreviewPart Part, int32 Direction);

protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void ConfigurePreviewDefaults();
	void ConfigurePreviewMesh();
	void FreezeForLobbyDisplay();
	void LoadDefaultMeshes();
	void ApplyAppearance();

	UFUNCTION()
	void OnRep_Appearance();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> LegsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> HandsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> FaceMesh;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	bool bIsMale = true;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	int32 ChestIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	int32 LegsIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	int32 HandsIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_Appearance)
	int32 FaceIndex = 0;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> MaleChestMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> FemaleChestMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> MaleLegsMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> FemaleLegsMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> MaleHandsMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> FemaleHandsMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> MaleFaceMeshes;

	UPROPERTY()
	TArray<TObjectPtr<USkeletalMesh>> FemaleFaceMeshes;

	UPROPERTY(EditDefaultsOnly, Category = "Lobby|Preview")
	TSubclassOf<UAnimInstance> PreviewAnimClass;
};
