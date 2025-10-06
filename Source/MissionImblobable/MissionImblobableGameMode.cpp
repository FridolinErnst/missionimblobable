// Copyright Epic Games, Inc. All Rights Reserved.

#include "MissionImblobableGameMode.h"
#include "MissionImblobablePlayerController.h"
#include "MissionImblobableCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include <Kismet/GameplayStatics.h>

AMissionImblobableGameMode::AMissionImblobableGameMode()
{
	// use our custom PlayerController class
	PlayerControllerClass = AMissionImblobablePlayerController::StaticClass();

	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/TopDown/Blueprints/BP_TopDownCharacter"));
	if (PlayerPawnBPClass.Class != nullptr)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}

	// set default controller to our Blueprinted controller
	static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerBPClass(TEXT("/Game/TopDown/Blueprints/BP_TopDownPlayerController"));
	if(PlayerControllerBPClass.Class != NULL)
	{
		PlayerControllerClass = PlayerControllerBPClass.Class;
	}
}

void AMissionImblobableGameMode::BeginPlay()
{
	// This creates a second Player in the Level. Make sure you have at least as many 
	// PlayerStart Objects in the Scene as players you want to create
	/*
	UWorld* World = GetWorld();
	if (!World)
		return;

	UGameplayStatics::CreatePlayer(World, -1, true);
	*/
}
