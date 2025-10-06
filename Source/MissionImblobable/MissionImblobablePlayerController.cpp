// Copyright Epic Games, Inc. All Rights Reserved.

#include "MissionImblobablePlayerController.h"
#include "GameFramework/Pawn.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "MissionImblobableCharacter.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "BlobProjectile.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

AMissionImblobablePlayerController::AMissionImblobablePlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
	CachedDestination = FVector::ZeroVector;
	FollowTime = 0.f;
	bIsDashing = false;
}

void AMissionImblobablePlayerController::Tick(float DeltaSeconds)
{
	if (bIsDashing) {

		// Launch Character
		ACharacter* ControlledCharacter = GetCharacter();
		if (ControlledCharacter != nullptr)
		{
			FVector Destination2D = FVector(ClosestBlobPosition.X, ClosestBlobPosition.Y, 0.0f);
			FVector Location2D = FVector(ControlledCharacter->GetActorLocation().X, ControlledCharacter->GetActorLocation().Y, 0.0f);
			FVector Direction2D = (Destination2D - Location2D);

			float FDistance = Direction2D.Length();

			if (FDistance <= 120.0f)
			{
				this->StopDashing();
			}
			else
			{ 
				ControlledCharacter->LaunchCharacter(Direction2D.GetSafeNormal() * DeltaSeconds * 50000.0f, true, false);
			}
				
		}
	}
}

bool AMissionImblobablePlayerController::IsDashing() const
{
	return bIsDashing;
}

void AMissionImblobablePlayerController::StopDashing() 
{
	bIsDashing = false;
}

void AMissionImblobablePlayerController::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();
}

void AMissionImblobablePlayerController::SetupInputComponent()
{
	// set up gameplay key bindings
	Super::SetupInputComponent();

	// Add Input Mapping Context
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		// Setup mouse input events
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Started, this, &AMissionImblobablePlayerController::OnInputStarted);
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Triggered, this, &AMissionImblobablePlayerController::OnSetDestinationTriggered);
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Completed, this, &AMissionImblobablePlayerController::OnSetDestinationReleased);
		EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Canceled, this, &AMissionImblobablePlayerController::OnSetDestinationReleased);

		// Setup touch input events
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Started, this, &AMissionImblobablePlayerController::OnInputStarted);
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Triggered, this, &AMissionImblobablePlayerController::OnTouchTriggered);
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Completed, this, &AMissionImblobablePlayerController::OnTouchReleased);
		EnhancedInputComponent->BindAction(SetDestinationTouchAction, ETriggerEvent::Canceled, this, &AMissionImblobablePlayerController::OnTouchReleased);

		// Setup dash input events
		EnhancedInputComponent->BindAction(DashAction, ETriggerEvent::Triggered, this, &AMissionImblobablePlayerController::OnDashTriggered);
		
		//Move
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMissionImblobablePlayerController::MoveEvent);

		//Throw
		EnhancedInputComponent->BindAction(ThrowAction, ETriggerEvent::Started, this, &AMissionImblobablePlayerController::OnThrowTriggered);

		//Acio
		EnhancedInputComponent->BindAction(AcioAction, ETriggerEvent::Triggered, this, &AMissionImblobablePlayerController::OnAcioTriggered);
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AMissionImblobablePlayerController::OnInputStarted()
{
	StopMovement();
}

// Triggered every frame when the input is held down
void AMissionImblobablePlayerController::OnSetDestinationTriggered()
{
	// We flag that the input is being pressed
	FollowTime += GetWorld()->GetDeltaSeconds();
	
	// We look for the location in the world where the player has pressed the input
	FHitResult Hit;
	bool bHitSuccessful = false;
	if (bIsTouch)
	{
		bHitSuccessful = GetHitResultUnderFinger(ETouchIndex::Touch1, ECollisionChannel::ECC_Visibility, true, Hit);
	}
	else
	{
		bHitSuccessful = GetHitResultUnderCursor(ECollisionChannel::ECC_Visibility, true, Hit);
	}

	// If we hit a surface, cache the location
	if (bHitSuccessful)
	{
		CachedDestination = Hit.Location;
	}
	
	// Move towards mouse pointer or touch
	APawn* ControlledPawn = GetPawn();
	if (ControlledPawn != nullptr)
	{
		FVector WorldDirection = (CachedDestination - ControlledPawn->GetActorLocation()).GetSafeNormal();
		ControlledPawn->AddMovementInput(WorldDirection, 1.0, false);
	}
}

void AMissionImblobablePlayerController::OnSetDestinationReleased()
{
	// If it was a short press
	if (FollowTime <= ShortPressThreshold)
	{
		// We move there and spawn some particles
		//UAIBlueprintHelperLibrary::SimpleMoveToLocation(this, CachedDestination);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, FXCursor, CachedDestination, FRotator::ZeroRotator, FVector(1.f, 1.f, 1.f), true, true, ENCPoolMethod::None, true);
	}

	FollowTime = 0.f;
}

void AMissionImblobablePlayerController::OnDashTriggered()
{

	UE_LOG(LogTemp, Warning, TEXT("Dash triggered"));

	AMissionImblobableCharacter* ControlledPawn = Cast<AMissionImblobableCharacter>(GetPawn());
	if (!(ControlledPawn->bIsGettingCarriedByMe) && ControlledPawn->ActiveProjectiles.Num() > 0 && !bIsDashing) {
		FVector Position = ControlledPawn->GetClosestBlobPosition();
		if (FVector(100000.0f, 100000.0f, 100000.0f) != Position) {
			UE_LOG(LogTemp, Warning, TEXT("Player Dash is triggered"));
			bIsDashing = true;
			ClosestBlobPosition = Position;
		}
	}
}

// Triggered every frame when the input is held down
void AMissionImblobablePlayerController::OnTouchTriggered()
{
	bIsTouch = true;
	OnSetDestinationTriggered();
}

void AMissionImblobablePlayerController::OnTouchReleased()
{
	bIsTouch = false;
	OnSetDestinationReleased();
}

void AMissionImblobablePlayerController::MoveEvent(const FInputActionValue& Value)
{
	//message
	/*GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("Length: %f"), Value.Get<FVector2D>().Length()));*/
	/*GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("D: %f"), Value.Get<FVector2D>().Y)); */

	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (MovementVector.Length() >= 0.1f)
	{
		if (APawn* ControlledPawn = GetPawn())
		{
			// find out which way is forward
			const FRotator Rotation = GetControlRotation();
			const FRotator YawRotation(0, Rotation.Yaw, 0);

			// get forward vector
			const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

			// get right vector 
			const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

			float SlownessFactor = 1.0f;

			AMissionImblobableCharacter* MyCharacter = Cast<AMissionImblobableCharacter>(ControlledPawn);
			if (MyCharacter && MyCharacter->bIsGettingCarriedByMe) {
				SlownessFactor = 0.9f;
			}

			// add movement 
			ControlledPawn->AddMovementInput(ForwardDirection, MovementVector.Y * SlownessFactor);
			ControlledPawn->AddMovementInput(RightDirection, MovementVector.X * SlownessFactor);
		}
	}
}

void AMissionImblobablePlayerController::OnThrowTriggered()
{

	UE_LOG(LogTemp, Warning, TEXT("Throw triggered"));
	
	AMissionImblobableCharacter* ControlledPawn = Cast<AMissionImblobableCharacter>(GetPawn());

	if (ControlledPawn->ProjectileClass)
		UE_LOG(LogTemp, Warning, TEXT("Class Instat"));

	if (!(ControlledPawn->bIsGettingCarriedByMe) && ControlledPawn->ProjectileClass && ControlledPawn->ActiveProjectiles.Num() < ControlledPawn->MaxProjectiles) {

		UE_LOG(LogTemp, Warning, TEXT("Throw if"));

		FVector BlobSpawnLocation = ControlledPawn->GetActorLocation() + ControlledPawn->GetActorForwardVector() * 70.f;
		FRotator BlobSpawnRotation = ControlledPawn->GetActorRotation();

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		SpawnParams.Instigator = ControlledPawn;

		ABlobProjectile* SpawnedProjectile = GetWorld()->SpawnActor<ABlobProjectile>(ControlledPawn->ProjectileClass, BlobSpawnLocation, BlobSpawnRotation, SpawnParams);
		
		if (SpawnedProjectile) {

			UE_LOG(LogTemp, Warning, TEXT("Proj spawned"));

			FVector ThrowDirection = ControlledPawn->GetActorForwardVector() * 500.f + FVector(0, 0, 600.f); // Forward and upward force
			SpawnedProjectile->ProjectileMovement->Velocity = ThrowDirection;
			SpawnedProjectile->ProjectileOwner = ControlledPawn;

			ControlledPawn->ActiveProjectiles.Add(SpawnedProjectile);

		}
	}
}

void AMissionImblobablePlayerController::OnAcioTriggered()
{
	AMissionImblobableCharacter* ControlledPawn = Cast<AMissionImblobableCharacter>(GetPawn());

	if (ControlledPawn && !(ControlledPawn->bIsGettingCarriedByMe)) {
		ControlledPawn->PullBackBlobs();
	}
}
