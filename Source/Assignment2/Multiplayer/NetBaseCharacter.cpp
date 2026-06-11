// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetBaseCharacter.h"
#include "Multiplayer/NetGameInstance.h"
#include "Multiplayer/NetGameMode.h"
#include "Multiplayer/NetGameState.h"
#include "Multiplayer/NetNameplateWidget.h"
#include "Multiplayer/NetPlayerController.h"
#include "Multiplayer/NetPlayerState.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "InputAction.h"
#include "Assignment2.h"

namespace NetCharacterInputPaths
{
	static const TCHAR* DashAction = TEXT("/Game/Input/Actions/IA_Dash.IA_Dash");
	static const TCHAR* MoveAction = TEXT("/Game/Input/Actions/IA_Move.IA_Move");
	static const TCHAR* JumpAction = TEXT("/Game/Input/Actions/IA_Jump.IA_Jump");
	static const TCHAR* LookAction = TEXT("/Game/Input/Actions/IA_Look.IA_Look");
	static const TCHAR* MouseLookAction = TEXT("/Game/Input/Actions/IA_MouseLook.IA_MouseLook");
}

ANetBaseCharacter::ANetBaseCharacter()
{
	bReplicates = true;
	SetReplicateMovement(true);
	PrimaryActorTick.bCanEverTick = true;

	ConfigureCapsuleAndMesh();
	ConfigureNetworkMovement();

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	ConfigureNameplate();
	LoadDefaultInputActions();
}

void ANetBaseCharacter::LoadDefaultInputActions()
{
	auto LoadAction = [this](TObjectPtr<UInputAction>& ActionRef, const TCHAR* Path)
	{
		if (ActionRef)
		{
			return;
		}

		if (UInputAction* LoadedAction = Cast<UInputAction>(
			StaticLoadObject(UInputAction::StaticClass(), nullptr, Path)))
		{
			ActionRef = LoadedAction;
		}
	};

	LoadAction(DashAction, NetCharacterInputPaths::DashAction);
	LoadAction(MoveAction, NetCharacterInputPaths::MoveAction);
	LoadAction(JumpAction, NetCharacterInputPaths::JumpAction);
	LoadAction(LookAction, NetCharacterInputPaths::LookAction);
	LoadAction(MouseLookAction, NetCharacterInputPaths::MouseLookAction);

	if (!DashMontage)
	{
		if (UAnimMontage* LoadedMontage = Cast<UAnimMontage>(
			StaticLoadObject(UAnimMontage::StaticClass(), nullptr, TEXT("/Game/Mannequin/Animations/AM_Dash.AM_Dash"))))
		{
			DashMontage = LoadedMontage;
		}
	}
}

void ANetBaseCharacter::ConfigureCapsuleAndMesh()
{
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->InitCapsuleSize(42.f, 96.0f);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Capsule->SetCollisionObjectType(ECC_Pawn);
	Capsule->SetCollisionResponseToAllChannels(ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetRelativeLocation(MeshRelativeLocation);
		MeshComponent->SetRelativeRotation(MeshRelativeRotation);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		MeshComponent->SetCollisionProfileName(TEXT("CharacterMesh"));
		MeshComponent->SetGenerateOverlapEvents(false);
	}
}

void ANetBaseCharacter::ConfigureNameplate()
{
	NameplateWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("NameplateWidget"));
	// Follow the visible mesh (head), not the upright capsule — avoids floating tags when montages offset the mesh.
	NameplateWidget->SetupAttachment(GetMesh(), TEXT("head"));
	NameplateWidget->SetRelativeLocation(FVector(0.f, 0.f, 35.f));
	NameplateWidget->SetWidgetSpace(EWidgetSpace::Screen);
	NameplateWidget->SetDrawAtDesiredSize(true);
	NameplateWidget->SetDrawSize(FVector2D(220.f, 40.f));
	NameplateWidget->SetVisibility(false);

	NameplateText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("NameplateText"));
	NameplateText->SetupAttachment(GetMesh(), TEXT("head"));
	NameplateText->SetRelativeLocation(FVector(0.f, 0.f, 30.f));
	NameplateText->SetHorizontalAlignment(EHTA_Center);
	NameplateText->SetVerticalAlignment(EVRTA_TextCenter);
	NameplateText->SetWorldSize(18.f);
	NameplateText->SetTextRenderColor(FColor::White);
	NameplateText->SetVisibility(true);
}

void ANetBaseCharacter::ConfigureNetworkMovement()
{
	SetNetUpdateFrequency(100.f);
	SetMinNetUpdateFrequency(33.f);
	NetPriority = 3.f;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetIsReplicated(true);
		Movement->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
		Movement->NetworkMaxSmoothUpdateDistance = 256.f;
		Movement->NetworkNoSmoothUpdateDistance = 512.f;
	}
}

void ANetBaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetSimulatePhysics(false);
		MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		MeshComponent->SetRelativeLocation(MeshRelativeLocation);
		MeshComponent->SetRelativeRotation(MeshRelativeRotation);
	}

	ResetAnimationPose();
	ConfigureLobbyDisplayActor();

	if (HasAuthority() && !bIsLobbyDisplayActor)
	{
		GetCapsuleComponent()->SetGenerateOverlapEvents(true);
		GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ANetBaseCharacter::OnCapsuleOverlap);
	}

	if (!bIsLobbyDisplayActor)
	{
		TrySyncNicknameToServer();
		RefreshLocalInput();
		BindPlayerStateDelegates();
	}
}

void ANetBaseCharacter::ConfigureLobbyDisplayActor()
{
	const UNetGameInstance* NetGameInstance = GetGameInstance<UNetGameInstance>();
	if (!NetGameInstance || !NetGameInstance->IsLobbyMap())
	{
		return;
	}

	// Legacy: if BP_NetAvatar is still placed on the lobby map, freeze it (preview should be BP_StylizedCharacter).
	if (GetController() || IsPlayerControlled())
	{
		return;
	}

	bIsLobbyDisplayActor = true;
	SetActorTickEnabled(false);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->GravityScale = 0.f;
		Movement->SetMovementMode(MOVE_None);
		Movement->Deactivate();
	}

	if (NameplateWidget)
	{
		NameplateWidget->SetVisibility(false);
	}

	if (NameplateText)
	{
		NameplateText->SetVisibility(false);
	}

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		UCapsuleComponent* Capsule = GetCapsuleComponent();
		if (Capsule)
		{
			MeshComponent->SetupAttachment(Capsule);
			const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
			MeshComponent->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight));
			MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
		}

		MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		MeshComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
		MeshComponent->SetSimulatePhysics(false);
		MeshComponent->SetEnableGravity(false);
		MeshComponent->SetGenerateOverlapEvents(false);
	}

	ResetAnimationPose();
}

void ANetBaseCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindPlayerStateDelegates();
	Super::EndPlay(EndPlayReason);
}

void ANetBaseCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	TrySyncNicknameToServer();
	RefreshLocalInput();
	BindPlayerStateDelegates();
}

void ANetBaseCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	BindPlayerStateDelegates();
}

void ANetBaseCharacter::BindPlayerStateDelegates()
{
	ANetPlayerState* NetPlayerState = GetPlayerState<ANetPlayerState>();
	if (!NetPlayerState || NetPlayerState == BoundPlayerState)
	{
		if (NetPlayerState)
		{
			ApplyTeamVisuals(NetPlayerState->GetTeam());
			UpdateNameplate();
		}
		return;
	}

	UnbindPlayerStateDelegates();
	BoundPlayerState = NetPlayerState;

	BoundPlayerState->OnTeamChanged.AddDynamic(this, &ANetBaseCharacter::HandleTeamChanged);
	BoundPlayerState->OnNicknameChanged.AddDynamic(this, &ANetBaseCharacter::HandleNicknameChanged);

	ApplyTeamVisuals(BoundPlayerState->GetTeam());
	UpdateNameplate();
}

void ANetBaseCharacter::UnbindPlayerStateDelegates()
{
	if (!BoundPlayerState)
	{
		return;
	}

	BoundPlayerState->OnTeamChanged.RemoveDynamic(this, &ANetBaseCharacter::HandleTeamChanged);
	BoundPlayerState->OnNicknameChanged.RemoveDynamic(this, &ANetBaseCharacter::HandleNicknameChanged);
	BoundPlayerState = nullptr;
}

void ANetBaseCharacter::HandleTeamChanged(EPlayerTeam NewTeam)
{
	ResetAnimationPose();
	ApplyTeamVisuals(NewTeam);
	UpdateNameplate();
}

void ANetBaseCharacter::HandleNicknameChanged(FString NewNickname)
{
	UpdateNameplate();
}

void ANetBaseCharacter::ApplyTeamVisuals(EPlayerTeam Team)
{
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return;
	}

	FLinearColor TintColor = FLinearColor::White;
	UMaterialInterface* OverrideMaterial = nullptr;

	switch (Team)
	{
	case EPlayerTeam::Red:
		TintColor = RedTeamColor;
		OverrideMaterial = RedTeamMaterial;
		break;
	case EPlayerTeam::Blue:
		TintColor = BlueTeamColor;
		OverrideMaterial = BlueTeamMaterial;
		break;
	default:
		return;
	}

	const int32 MaterialCount = MeshComponent->GetNumMaterials();
	TeamMaterialInstances.SetNum(MaterialCount);

	for (int32 MaterialIndex = 0; MaterialIndex < MaterialCount; ++MaterialIndex)
	{
		if (OverrideMaterial)
		{
			MeshComponent->SetMaterial(MaterialIndex, OverrideMaterial);
			continue;
		}

		if (!TeamMaterialInstances[MaterialIndex])
		{
			TeamMaterialInstances[MaterialIndex] = MeshComponent->CreateAndSetMaterialInstanceDynamic(MaterialIndex);
		}

		if (UMaterialInstanceDynamic* MaterialInstance = TeamMaterialInstances[MaterialIndex])
		{
			MaterialInstance->SetVectorParameterValue(TEXT("BodyColor"), TintColor);
			MaterialInstance->SetVectorParameterValue(TEXT("Tint"), TintColor);
			MaterialInstance->SetVectorParameterValue(TEXT("BaseColor"), TintColor);
			MaterialInstance->SetVectorParameterValue(TEXT("Color"), TintColor);
		}
	}
}

void ANetBaseCharacter::UpdateNameplate()
{
	const ANetPlayerState* NetPlayerState = GetPlayerState<ANetPlayerState>();
	if (!NetPlayerState)
	{
		return;
	}

	const FString TeamName = NetPlayerState->GetTeamName();
	FString Nickname = NetPlayerState->GetNickname();
	if (Nickname.IsEmpty())
	{
		Nickname = NetPlayerState->GetPlayerName();
	}

	const FString DisplayText = FString::Printf(TEXT("%s | %s"), *Nickname, *TeamName);

	FLinearColor TeamColor = FLinearColor::White;
	switch (NetPlayerState->GetTeam())
	{
	case EPlayerTeam::Red:
		TeamColor = RedTeamColor;
		break;
	case EPlayerTeam::Blue:
		TeamColor = BlueTeamColor;
		break;
	default:
		break;
	}

	TSubclassOf<UNetNameplateWidget> NameplateClass = NameplateWidgetClass;
	if (!NameplateClass)
	{
		NameplateClass = UNetNameplateWidget::StaticClass();
	}

	if (NameplateClass && NameplateWidget)
	{
		if (!NameplateWidgetInstance)
		{
			NameplateWidgetInstance = CreateWidget<UNetNameplateWidget>(GetWorld(), NameplateClass);
			if (NameplateWidgetInstance)
			{
				NameplateWidget->SetWidget(NameplateWidgetInstance);
				NameplateWidget->SetVisibility(true);
				if (NameplateText)
				{
					NameplateText->SetVisibility(false);
				}
			}
		}

		if (NameplateWidgetInstance)
		{
			NameplateWidgetInstance->SetPlayerInfo(Nickname, TeamName, TeamColor);
		}
	}
	else if (NameplateText)
	{
		NameplateText->SetText(FText::FromString(DisplayText));
		NameplateText->SetTextRenderColor(TeamColor.ToFColor(true));
	}
}

void ANetBaseCharacter::RefreshLocalInput()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (ANetPlayerController* NetPlayerController = Cast<ANetPlayerController>(GetController()))
	{
		NetPlayerController->RefreshGameplayInput(this);
	}
}

void ANetBaseCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANetBaseCharacter, bIsDashing);
	DOREPLIFETIME(ANetBaseCharacter, DashStartLocation);
	DOREPLIFETIME(ANetBaseCharacter, DashTarget);
}

void ANetBaseCharacter::TrySyncNicknameToServer()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (ANetPlayerController* NetPlayerController = Cast<ANetPlayerController>(GetController()))
	{
		NetPlayerController->SyncLocalNicknameToServer();
	}
}

void ANetBaseCharacter::OnCapsuleOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	ANetBaseCharacter* OtherCharacter = Cast<ANetBaseCharacter>(OtherActor);
	if (!OtherCharacter || OtherCharacter == this)
	{
		return;
	}

	if (ANetGameMode* NetGameMode = GetWorld()->GetAuthGameMode<ANetGameMode>())
	{
		NetGameMode->HandlePlayerOverlap(this, OtherCharacter);
	}
}

void ANetBaseCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsLobbyDisplayActor)
	{
		return;
	}

	if (bIsDashing)
	{
		UpdateDashMovement(DeltaSeconds);
	}
}

void ANetBaseCharacter::UpdateDashMovement(float DeltaSeconds)
{
	if (DashDuration <= KINDA_SMALL_NUMBER)
	{
		if (HasAuthority())
		{
			FinishDash();
		}
		return;
	}

	DashElapsed += DeltaSeconds;
	const float SmoothAlpha = GetDashEaseAlpha();
	const FVector NewLocation = FMath::Lerp(DashStartLocation, DashTarget, SmoothAlpha);

	if (HasAuthority())
	{
		SetActorLocation(NewLocation, true);
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->Velocity = FVector::ZeroVector;
			Movement->ForceReplicationUpdate();
		}

		if (DashElapsed >= DashDuration)
		{
			FinishDash();
		}
	}
	else
	{
		// Clients follow the same eased path using replicated start/target.
		SetActorLocation(NewLocation, false);
	}
}

float ANetBaseCharacter::GetDashEaseAlpha() const
{
	const float LinearAlpha = FMath::Clamp(DashElapsed / DashDuration, 0.f, 1.f);
	// Ease-out cubic: fast start, smooth deceleration at the end.
	return 1.f - FMath::Pow(1.f - LinearAlpha, 3.f);
}

void ANetBaseCharacter::FinishDash()
{
	if (!HasAuthority())
	{
		return;
	}

	bIsDashing = false;
	DashElapsed = 0.f;
	SetActorLocation(DashTarget, true);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->Velocity = FVector::ZeroVector;
		Movement->SetMovementMode(MOVE_Walking);
	}

	ResetAnimationPose();
	ForceNetUpdate();
}

void ANetBaseCharacter::OnRep_DashStartLocation()
{
	DashElapsed = 0.f;
}

void ANetBaseCharacter::OnRep_DashTarget()
{
	// DashTarget replicated from server; Tick interpolates on clients.
}

void ANetBaseCharacter::ClampDashDestinationToMapBounds(FVector& InOutDestination) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const ANetGameState* NetGameState = World->GetGameState<ANetGameState>();
	if (!NetGameState)
	{
		return;
	}

	float MinX = 0.f;
	float MaxX = 0.f;
	float MinY = 0.f;
	float MaxY = 0.f;
	if (!NetGameState->GetDashMapBounds(MinX, MaxX, MinY, MaxY))
	{
		return;
	}

	const float CapsuleRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();
	InOutDestination.X = FMath::Clamp(InOutDestination.X, MinX + CapsuleRadius, MaxX - CapsuleRadius);
	InOutDestination.Y = FMath::Clamp(InOutDestination.Y, MinY + CapsuleRadius, MaxY - CapsuleRadius);
}

void ANetBaseCharacter::ResetForNewRound()
{
	bIsDashing = false;
	DashElapsed = 0.f;
	DashStartLocation = FVector::ZeroVector;
	DashTarget = FVector::ZeroVector;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_Walking);
	}

	ResetAnimationPose();

	if (HasAuthority())
	{
		MulticastResetAnimationPose();
	}
}

void ANetBaseCharacter::MulticastResetAnimationPose_Implementation()
{
	ResetAnimationPose();
}

void ANetBaseCharacter::OnRep_IsDashing()
{
	if (bIsDashing)
	{
		DashElapsed = 0.f;
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
			Movement->SetMovementMode(MOVE_None);
		}
		PlayDashMontage();
	}
	else
	{
		if (UCharacterMovementComponent* Movement = GetCharacterMovement())
		{
			Movement->StopMovementImmediately();
			Movement->SetMovementMode(MOVE_Walking);
		}

		ResetAnimationPose();
	}
}

void ANetBaseCharacter::ResetAnimationPose()
{
	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetSimulatePhysics(false);
		MeshComponent->SetPhysicsBlendWeight(0.f);
		MeshComponent->SetRelativeLocation(MeshRelativeLocation);
		MeshComponent->SetRelativeRotation(MeshRelativeRotation);

		if (UAnimInstance* AnimInstance = MeshComponent->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.1f);
		}
	}
}

void ANetBaseCharacter::PlayDashMontage()
{
	if (!DashMontage || !GetMesh())
	{
		return;
	}

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_Play(DashMontage);
	}
}

bool ANetBaseCharacter::IsRedTeam() const
{
	if (const ANetPlayerState* NetPlayerState = GetPlayerState<ANetPlayerState>())
	{
		return NetPlayerState->GetTeam() == EPlayerTeam::Red;
	}

	return false;
}

bool ANetBaseCharacter::CanDash() const
{
	const ANetPlayerState* NetPlayerState = GetPlayerState<ANetPlayerState>();
	if (!NetPlayerState || NetPlayerState->GetTeam() != EPlayerTeam::Red || bIsDashing)
	{
		return false;
	}

	if (const UWorld* World = GetWorld())
	{
		if (const ANetGameState* NetGameState = World->GetGameState<ANetGameState>())
		{
			return NetGameState->IsRoundActive();
		}
	}

	return false;
}

bool ANetBaseCharacter::ComputeDashDestination(const FRotator& ViewRotation, FVector& OutDestination) const
{
	const FVector Forward = FRotationMatrix(FRotator(0.f, ViewRotation.Yaw, 0.f)).GetUnitAxis(EAxis::X);
	const FVector TraceStart = GetActorLocation();
	const float CapsuleRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();

	const FVector TraceEnd = TraceStart + Forward * MaxDashDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(DashTrace), false, this);
	FHitResult HitResult;

	if (GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_WorldStatic, QueryParams))
	{
		OutDestination = HitResult.Location - Forward * CapsuleRadius;
	}
	else
	{
		OutDestination = TraceEnd;
	}

	// Never exceed MaxDashDistance even if the trace hits early geometry oddly.
	FVector FlatOffset(OutDestination.X - TraceStart.X, OutDestination.Y - TraceStart.Y, 0.f);
	const float FlatDistance = FlatOffset.Size();
	if (FlatDistance > MaxDashDistance)
	{
		FlatOffset = FlatOffset.GetSafeNormal() * MaxDashDistance;
		OutDestination = TraceStart + FlatOffset;
	}

	OutDestination.Z = TraceStart.Z;
	ClampDashDestinationToMapBounds(OutDestination);
	return true;
}

void ANetBaseCharacter::StartDashTo(const FVector& Destination)
{
	DashStartLocation = GetActorLocation();
	DashTarget = Destination;
	DashElapsed = 0.f;
	bIsDashing = true;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->SetMovementMode(MOVE_None);
	}

	PlayDashMontage();
	ForceNetUpdate();
}

void ANetBaseCharacter::ServerRequestDash_Implementation(FRotator ClientControlRotation)
{
	if (!CanDash())
	{
		return;
	}

	FVector Destination = FVector::ZeroVector;
	if (ComputeDashDestination(ClientControlRotation, Destination))
	{
		StartDashTo(Destination);
	}
}

void ANetBaseCharacter::DoDash()
{
	if (!IsLocallyControlled() || !CanDash())
	{
		return;
	}

	const FRotator ControlRotation = GetControlRotation();
	ServerRequestDash(ControlRotation);
}

void ANetBaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Legacy axis bindings (WASD) — works even if Enhanced Input assets are missing.
	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &ANetBaseCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ANetBaseCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ANetBaseCharacter::Turn);
	PlayerInputComponent->BindAxis(TEXT("Lookup"), this, &ANetBaseCharacter::LookUp);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &ACharacter::Jump);
	PlayerInputComponent->BindAction(TEXT("Jump"), IE_Released, this, &ACharacter::StopJumping);
	PlayerInputComponent->BindAction(TEXT("Dash"), IE_Pressed, this, &ANetBaseCharacter::OnDashPressed);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}

		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANetBaseCharacter::Move);
		}

		if (MouseLookAction)
		{
			EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ANetBaseCharacter::Look);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANetBaseCharacter::Look);
		}

		// Always bind Dash (loaded from IA_Dash in LoadDefaultInputActions if BP left it empty).
		if (DashAction)
		{
			EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Started, this, &ANetBaseCharacter::Dash);
		}
	}
	else if (!DashAction)
	{
		UE_LOG(LogAssignment2, Warning, TEXT("%s: DashAction missing — legacy Dash key binding still active."), *GetNameSafe(this));
	}
}

void ANetBaseCharacter::Dash(const FInputActionValue& Value)
{
	DoDash();
}

void ANetBaseCharacter::OnDashPressed()
{
	DoDash();
}

void ANetBaseCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void ANetBaseCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ANetBaseCharacter::MoveForward(float Value)
{
	DoMove(0.f, Value);
}

void ANetBaseCharacter::MoveRight(float Value)
{
	DoMove(Value, 0.f);
}

void ANetBaseCharacter::Turn(float Value)
{
	DoLook(Value, 0.f);
}

void ANetBaseCharacter::LookUp(float Value)
{
	DoLook(0.f, Value);
}

void ANetBaseCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ANetBaseCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ANetBaseCharacter::DoJumpStart()
{
	Jump();
}

void ANetBaseCharacter::DoJumpEnd()
{
	StopJumping();
}
