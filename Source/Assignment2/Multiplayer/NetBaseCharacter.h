// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Multiplayer/NetTypes.h"
#include "NetBaseCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UAnimMontage;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UWidgetComponent;
class UTextRenderComponent;
class UNetNameplateWidget;
class ANetPlayerState;
struct FInputActionValue;
class UPrimitiveComponent;

/**
 * Multiplayer-ready third-person character with camera, dash (Red team), and overlap win detection.
 */
UCLASS()
class ASSIGNMENT2_API ANetBaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ANetBaseCharacter();

	virtual void Tick(float DeltaSeconds) override;

	/** Server resets dash state between rounds. */
	void ResetForNewRound();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void ConfigureCapsuleAndMesh();
	void ConfigureNetworkMovement();
	void ConfigureNameplate();
	void LoadDefaultInputActions();
	void TrySyncNicknameToServer();
	void RefreshLocalInput();
	void BindPlayerStateDelegates();
	void UnbindPlayerStateDelegates();
	void ApplyTeamVisuals(EPlayerTeam Team);
	void UpdateNameplate();
	void ResetAnimationPose();
	void ConfigureLobbyDisplayActor();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastResetAnimationPose();

	/** True for the level-placed mannequin on the lobby map (not a possessed player pawn). */
	bool bIsLobbyDisplayActor = false;

	UFUNCTION()
	void HandleTeamChanged(EPlayerTeam NewTeam);

	UFUNCTION()
	void HandleNicknameChanged(FString NewNickname);

	UFUNCTION()
	void OnCapsuleOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

protected:
	/** Offset mesh so mannequin feet sit on the floor (Z = -capsule half height). */
	UPROPERTY(EditDefaultsOnly, Category = "Character|Mesh")
	FVector MeshRelativeLocation = FVector(0.f, 0.f, -97.f);

	UPROPERTY(EditDefaultsOnly, Category = "Character|Mesh")
	FRotator MeshRelativeRotation = FRotator(0.f, -90.f, 0.f);

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Teams")
	FLinearColor RedTeamColor = FLinearColor(0.85f, 0.1f, 0.1f);

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Teams")
	FLinearColor BlueTeamColor = FLinearColor(0.1f, 0.35f, 0.95f);

	/** Optional full material swap (set in BP_NetAvatar if desired). */
	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Teams")
	TObjectPtr<UMaterialInterface> RedTeamMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|Teams")
	TObjectPtr<UMaterialInterface> BlueTeamMaterial;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> NameplateWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UTextRenderComponent> NameplateText;

	UPROPERTY(EditDefaultsOnly, Category = "Multiplayer|UI")
	TSubclassOf<UNetNameplateWidget> NameplateWidgetClass;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> TeamMaterialInstances;

	UPROPERTY()
	TObjectPtr<UNetNameplateWidget> NameplateWidgetInstance;

	UPROPERTY()
	TObjectPtr<ANetPlayerState> BoundPlayerState;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> DashAction;

	/** Maximum horizontal dash travel distance (Red team only). */
	UPROPERTY(EditAnywhere, Category = "Dash")
	float MaxDashDistance = 1000.f;

	/** How long the dash takes to complete (ease-out for a smooth stop). */
	UPROPERTY(EditAnywhere, Category = "Dash", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float DashDuration = 0.25f;

	/** Phase 2 asset: /Game/Mannequin/Animations/AM_Dash */
	UPROPERTY(EditAnywhere, Category = "Dash")
	TObjectPtr<UAnimMontage> DashMontage;

	UPROPERTY(ReplicatedUsing = OnRep_IsDashing)
	bool bIsDashing = false;

	UPROPERTY(ReplicatedUsing = OnRep_DashStartLocation)
	FVector DashStartLocation = FVector::ZeroVector;

	UPROPERTY(ReplicatedUsing = OnRep_DashTarget)
	FVector DashTarget = FVector::ZeroVector;

	/** Elapsed dash time (server authoritative; clients reset when dash starts). */
	float DashElapsed = 0.f;

	UFUNCTION()
	void OnRep_IsDashing();

	UFUNCTION()
	void OnRep_DashStartLocation();

	UFUNCTION()
	void OnRep_DashTarget();

	void UpdateDashMovement(float DeltaSeconds);
	void FinishDash();
	float GetDashEaseAlpha() const;
	void ClampDashDestinationToMapBounds(FVector& InOutDestination) const;

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Dash(const FInputActionValue& Value);
	void OnDashPressed();
	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);

	bool CanDash() const;
	bool ComputeDashDestination(const FRotator& ViewRotation, FVector& OutDestination) const;
	void StartDashTo(const FVector& Destination);
	void PlayDashMontage();

	UFUNCTION(Server, Reliable)
	void ServerRequestDash(FRotator ClientControlRotation);

public:
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	/** Blueprint / UI can call this for dash input. */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void DoDash();

	UFUNCTION(BlueprintPure, Category = "Multiplayer")
	bool IsRedTeam() const;

	FORCEINLINE USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FollowCamera; }
};
