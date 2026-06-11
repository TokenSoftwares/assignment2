// Copyright Epic Games, Inc. All Rights Reserved.

#include "Multiplayer/NetDashBoundsVolume.h"

ANetDashBoundsVolume::ANetDashBoundsVolume()
{
	bColored = true;
	BrushColor = FColor(0, 180, 255, 80);
}

void ANetDashBoundsVolume::GetDashBoundsXY(float& OutMinX, float& OutMaxX, float& OutMinY, float& OutMaxY) const
{
	const FBox BoundsBox = GetBounds().GetBox();
	OutMinX = BoundsBox.Min.X;
	OutMaxX = BoundsBox.Max.X;
	OutMinY = BoundsBox.Min.Y;
	OutMaxY = BoundsBox.Max.Y;
}
