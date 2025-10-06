// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MissionImblobableGameMode.generated.h"

UCLASS(minimalapi)
class AMissionImblobableGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMissionImblobableGameMode();

protected:
	// To add mapping context
	virtual void BeginPlay();
};



