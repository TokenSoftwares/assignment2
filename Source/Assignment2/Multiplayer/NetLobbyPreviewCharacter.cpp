// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetLobbyPreviewCharacter.h"
#include "Multiplayer/NetGameInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"
#include "Assignment2.h"

namespace NetLobbyPreviewPaths
{
	static const TCHAR* MaleMannequin = TEXT("/Game/Mannequin/Character/Mesh/SK_Mannequin.SK_Mannequin");
	static const TCHAR* FemaleMannequin = TEXT("/Game/Mannequin/Character/Mesh/SK_Mannequin_Female.SK_Mannequin_Female");
	static const TCHAR* AnimBP = TEXT("/Game/Mannequin/Character/Mesh/AnimBP_Mannequin.AnimBP_Mannequin_C");

	static const TCHAR* MaleChest = TEXT("/Game/StylizedModularChar/Meshes/Male/Chest/SK_Body_Chest.SK_Body_Chest");
	static const TCHAR* MaleLegs = TEXT("/Game/StylizedModularChar/Meshes/Male/Legs/SK_Body_Legs.SK_Body_Legs");
	static const TCHAR* MaleHands = TEXT("/Game/StylizedModularChar/Meshes/Male/Hands/SK_Body_Hands.SK_Body_Hands");
	static const TCHAR* MaleFace = TEXT("/Game/StylizedModularChar/Meshes/Male/Face/SK_Body_Face.SK_Body_Face");
	static const TCHAR* MaleFaceAsian = TEXT("/Game/StylizedModularChar/Meshes/Male/Face/SK_BodyFace_Asian.SK_BodyFace_Asian");
	static const TCHAR* MaleFaceAfrican = TEXT("/Game/StylizedModularChar/Meshes/Male/Face/SK_BodyFace_African.SK_BodyFace_African");

	static const TCHAR* FemaleChest = TEXT("/Game/StylizedModularChar/Meshes/Female/Chest/SK_Female_Body_Chest.SK_Female_Body_Chest");
	static const TCHAR* FemaleLegs = TEXT("/Game/StylizedModularChar/Meshes/Female/Legs/SK_Female_Body_Legs.SK_Female_Body_Legs");
	static const TCHAR* FemaleHands = TEXT("/Game/StylizedModularChar/Meshes/Female/Hands/SK_Female_Body_Hands.SK_Female_Body_Hands");
	static const TCHAR* FemaleFace = TEXT("/Game/StylizedModularChar/Meshes/Female/Face/SK_FemaleBody_Face.SK_FemaleBody_Face");
	static const TCHAR* FemaleFaceAsian = TEXT("/Game/StylizedModularChar/Meshes/Female/Face/SK_FemaleBody_AsianFace.SK_FemaleBody_AsianFace");
	static const TCHAR* FemaleFaceAfrican = TEXT("/Game/StylizedModularChar/Meshes/Female/Face/SK_FemaleBody_AfricanFace.SK_FemaleBody_AfricanFace");
}

ANetLobbyPreviewCharacter::ANetLobbyPreviewCharacter()
{
	bReplicates = true;
	SetReplicateMovement(false);
	PrimaryActorTick.bCanEverTick = false;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->InitCapsuleSize(42.f, 96.f);
	Capsule->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);

	USkeletalMeshComponent* LeaderMesh = GetMesh();
	LeaderMesh->SetupAttachment(GetCapsuleComponent());
	ConfigurePreviewMesh();

	LegsMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("LegsMesh"));
	LegsMesh->SetupAttachment(LeaderMesh);
	LegsMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HandsMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HandsMesh"));
	HandsMesh->SetupAttachment(LeaderMesh);
	HandsMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FaceMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FaceMesh"));
	FaceMesh->SetupAttachment(LeaderMesh);
	FaceMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FClassFinder<UAnimInstance> AnimFinder(NetLobbyPreviewPaths::AnimBP);
	if (AnimFinder.Succeeded())
	{
		PreviewAnimClass = AnimFinder.Class;
	}

	ConfigurePreviewDefaults();
	LoadDefaultMeshes();

	Tags.Add(TEXT("CharAvatar"));
}

void ANetLobbyPreviewCharacter::ConfigurePreviewDefaults()
{
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->GravityScale = 0.f;
		Movement->SetMovementMode(MOVE_None);
	}
}

void ANetLobbyPreviewCharacter::LoadDefaultMeshes()
{
	auto LoadMesh = [](const TCHAR* Path) -> USkeletalMesh*
	{
		return Cast<USkeletalMesh>(StaticLoadObject(USkeletalMesh::StaticClass(), nullptr, Path));
	};

	auto LoadMeshes = [&](TArray<TObjectPtr<USkeletalMesh>>& OutArray, std::initializer_list<const TCHAR*> Paths)
	{
		for (const TCHAR* Path : Paths)
		{
			if (USkeletalMesh* Mesh = LoadMesh(Path))
			{
				OutArray.Add(Mesh);
			}
		}
	};

	// Mannequin first so gender toggle shows a stable idle body with AnimBP_Mannequin.
	LoadMeshes(MaleChestMeshes, { NetLobbyPreviewPaths::MaleMannequin, NetLobbyPreviewPaths::MaleChest });
	LoadMeshes(FemaleChestMeshes, { NetLobbyPreviewPaths::FemaleMannequin, NetLobbyPreviewPaths::FemaleChest });
	LoadMeshes(MaleLegsMeshes, { NetLobbyPreviewPaths::MaleLegs });
	LoadMeshes(FemaleLegsMeshes, { NetLobbyPreviewPaths::FemaleLegs });
	LoadMeshes(MaleHandsMeshes, { NetLobbyPreviewPaths::MaleHands });
	LoadMeshes(FemaleHandsMeshes, { NetLobbyPreviewPaths::FemaleHands });
	LoadMeshes(MaleFaceMeshes, {
		NetLobbyPreviewPaths::MaleFace,
		NetLobbyPreviewPaths::MaleFaceAsian,
		NetLobbyPreviewPaths::MaleFaceAfrican });
	LoadMeshes(FemaleFaceMeshes, {
		NetLobbyPreviewPaths::FemaleFace,
		NetLobbyPreviewPaths::FemaleFaceAsian,
		NetLobbyPreviewPaths::FemaleFaceAfrican });
}

void ANetLobbyPreviewCharacter::BeginPlay()
{
	Super::BeginPlay();

	ConfigurePreviewMesh();
	FreezeForLobbyDisplay();
	ApplyAppearance();
}

void ANetLobbyPreviewCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ANetLobbyPreviewCharacter, bIsMale);
	DOREPLIFETIME(ANetLobbyPreviewCharacter, ChestIndex);
	DOREPLIFETIME(ANetLobbyPreviewCharacter, LegsIndex);
	DOREPLIFETIME(ANetLobbyPreviewCharacter, HandsIndex);
	DOREPLIFETIME(ANetLobbyPreviewCharacter, FaceIndex);
}

void ANetLobbyPreviewCharacter::ConfigurePreviewMesh()
{
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	USkeletalMeshComponent* LeaderMesh = GetMesh();
	if (!Capsule || !LeaderMesh)
	{
		return;
	}

	LeaderMesh->SetupAttachment(Capsule);
	const float HalfHeight = Capsule->GetUnscaledCapsuleHalfHeight();
	LeaderMesh->SetRelativeLocation(FVector(0.f, 0.f, -HalfHeight));
	LeaderMesh->SetRelativeRotation(FRotator::ZeroRotator);
	LeaderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LeaderMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	LeaderMesh->SetSimulatePhysics(false);
	LeaderMesh->SetEnableGravity(false);
	LeaderMesh->SetGenerateOverlapEvents(false);

	auto ConfigureFollower = [](USkeletalMeshComponent* Follower)
	{
		if (!Follower)
		{
			return;
		}

		Follower->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Follower->SetCollisionResponseToAllChannels(ECR_Ignore);
		Follower->SetSimulatePhysics(false);
		Follower->SetEnableGravity(false);
		Follower->SetGenerateOverlapEvents(false);
	};

	ConfigureFollower(LegsMesh);
	ConfigureFollower(HandsMesh);
	ConfigureFollower(FaceMesh);
}

void ANetLobbyPreviewCharacter::FreezeForLobbyDisplay()
{
	SetActorTickEnabled(false);

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->GravityScale = 0.f;
		Movement->SetMovementMode(MOVE_None);
		Movement->Deactivate();
	}

	if (USkeletalMeshComponent* LeaderMesh = GetMesh())
	{
		LeaderMesh->SetSimulatePhysics(false);
		LeaderMesh->SetEnableGravity(false);
	}
}

void ANetLobbyPreviewCharacter::OnRep_Appearance()
{
	ApplyAppearance();
}

namespace NetLobbyPreviewUtil
{
	template <typename TArrayType>
	int32 WrapIndex(int32 Index, const TArrayType& Array)
	{
		if (Array.Num() == 0)
		{
			return 0;
		}

		Index %= Array.Num();
		if (Index < 0)
		{
			Index += Array.Num();
		}
		return Index;
	}

	USkeletalMesh* PickMesh(const TArray<TObjectPtr<USkeletalMesh>>& Meshes, int32 Index)
	{
		if (Meshes.Num() == 0)
		{
			return nullptr;
		}
		return Meshes[WrapIndex(Index, Meshes)];
	}

	void SetupFollowerMesh(USkeletalMeshComponent* Follower, USkeletalMeshComponent* Leader, USkeletalMesh* MeshAsset)
	{
		if (!Follower || !Leader)
		{
			return;
		}

		if (MeshAsset)
		{
			Follower->SetSkeletalMesh(MeshAsset);
			Follower->SetLeaderPoseComponent(Leader);
			Follower->SetVisibility(true);
			Follower->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Follower->SetSimulatePhysics(false);
			Follower->SetEnableGravity(false);
		}
		else
		{
			Follower->SetSkeletalMesh(nullptr);
			Follower->SetVisibility(false);
		}
	}
}

void ANetLobbyPreviewCharacter::ApplyAppearance()
{
	using namespace NetLobbyPreviewUtil;

	USkeletalMeshComponent* LeaderMesh = GetMesh();
	if (!LeaderMesh)
	{
		return;
	}

	const TArray<TObjectPtr<USkeletalMesh>>& ChestPool = bIsMale ? MaleChestMeshes : FemaleChestMeshes;
	const TArray<TObjectPtr<USkeletalMesh>>& LegsPool = bIsMale ? MaleLegsMeshes : FemaleLegsMeshes;
	const TArray<TObjectPtr<USkeletalMesh>>& HandsPool = bIsMale ? MaleHandsMeshes : FemaleHandsMeshes;
	const TArray<TObjectPtr<USkeletalMesh>>& FacePool = bIsMale ? MaleFaceMeshes : FemaleFaceMeshes;

	ChestIndex = WrapIndex(ChestIndex, ChestPool);
	LegsIndex = WrapIndex(LegsIndex, LegsPool);
	HandsIndex = WrapIndex(HandsIndex, HandsPool);
	FaceIndex = WrapIndex(FaceIndex, FacePool);

	USkeletalMesh* ChestMesh = PickMesh(ChestPool, ChestIndex);
	if (ChestMesh)
	{
		LeaderMesh->SetSkeletalMesh(ChestMesh);
		if (PreviewAnimClass)
		{
			LeaderMesh->SetAnimInstanceClass(PreviewAnimClass);
			LeaderMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		}
	}

	SetupFollowerMesh(LegsMesh, LeaderMesh, PickMesh(LegsPool, LegsIndex));
	SetupFollowerMesh(HandsMesh, LeaderMesh, PickMesh(HandsPool, HandsIndex));
	SetupFollowerMesh(FaceMesh, LeaderMesh, PickMesh(FacePool, FaceIndex));

	ConfigurePreviewMesh();
}

void ANetLobbyPreviewCharacter::ToggleGender()
{
	if (!HasAuthority())
	{
		ServerToggleGender();
		return;
	}

	bIsMale = !bIsMale;
	ChestIndex = 0;
	LegsIndex = 0;
	HandsIndex = 0;
	FaceIndex = 0;
	ApplyAppearance();
}

void ANetLobbyPreviewCharacter::ServerToggleGender_Implementation()
{
	ToggleGender();
}

void ANetLobbyPreviewCharacter::RandomizeAppearance()
{
	if (!HasAuthority())
	{
		ServerRandomizeAppearance();
		return;
	}

	const auto RandomIndex = [](int32 Count) -> int32
	{
		return Count > 0 ? FMath::RandRange(0, Count - 1) : 0;
	};

	bIsMale = FMath::RandBool();
	ChestIndex = RandomIndex(bIsMale ? MaleChestMeshes.Num() : FemaleChestMeshes.Num());
	LegsIndex = RandomIndex(bIsMale ? MaleLegsMeshes.Num() : FemaleLegsMeshes.Num());
	HandsIndex = RandomIndex(bIsMale ? MaleHandsMeshes.Num() : FemaleHandsMeshes.Num());
	FaceIndex = RandomIndex(bIsMale ? MaleFaceMeshes.Num() : FemaleFaceMeshes.Num());
	ApplyAppearance();
}

void ANetLobbyPreviewCharacter::ServerRandomizeAppearance_Implementation()
{
	RandomizeAppearance();
}

void ANetLobbyPreviewCharacter::CyclePart(const ELobbyPreviewPart Part, const int32 Direction)
{
	if (Direction == 0)
	{
		return;
	}

	if (!HasAuthority())
	{
		ServerCyclePart(Part, Direction);
		return;
	}

	auto BumpIndex = [Direction](int32& Index, const int32 Count)
	{
		if (Count <= 0)
		{
			Index = 0;
			return;
		}
		Index = (Index + Direction) % Count;
		if (Index < 0)
		{
			Index += Count;
		}
	};

	switch (Part)
	{
	case ELobbyPreviewPart::Chest:
		BumpIndex(ChestIndex, bIsMale ? MaleChestMeshes.Num() : FemaleChestMeshes.Num());
		break;
	case ELobbyPreviewPart::Legs:
		BumpIndex(LegsIndex, bIsMale ? MaleLegsMeshes.Num() : FemaleLegsMeshes.Num());
		break;
	case ELobbyPreviewPart::Hands:
		BumpIndex(HandsIndex, bIsMale ? MaleHandsMeshes.Num() : FemaleHandsMeshes.Num());
		break;
	case ELobbyPreviewPart::Face:
		BumpIndex(FaceIndex, bIsMale ? MaleFaceMeshes.Num() : FemaleFaceMeshes.Num());
		break;
	default:
		break;
	}

	ApplyAppearance();
}

void ANetLobbyPreviewCharacter::ServerCyclePart_Implementation(const ELobbyPreviewPart Part, const int32 Direction)
{
	CyclePart(Part, Direction);
}
