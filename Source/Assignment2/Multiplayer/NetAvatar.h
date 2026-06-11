// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Multiplayer/NetBaseCharacter.h"
#include "NetAvatar.generated.h"

/**
 * Playable multiplayer avatar. BP_NetAvatar is the Blueprint used in lobby previews and gameplay.
 */
UCLASS()
class ASSIGNMENT2_API ANetAvatar : public ANetBaseCharacter
{
	GENERATED_BODY()

public:
	ANetAvatar();

protected:
	void ConfigureMannequinDefaults();
};
