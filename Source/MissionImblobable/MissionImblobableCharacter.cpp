// Copyright Epic Games, Inc. All Rights Reserved.

#include "MissionImblobableCharacter.h"
#include "MissionImblobablePlayerController.h"
#include "BlobProjectile.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/CameraComponent.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/Material.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"

AMissionImblobableCharacter::AMissionImblobableCharacter()
{
	// Set size for player capsule
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->InitCapsuleSize(42.f, 96.0f);
	Capsule->SetGenerateOverlapEvents(true);

	// Bind OnPlayerHit to OnComponentHit for Collision handling
	Capsule->OnComponentHit.AddDynamic(this, &AMissionImblobableCharacter::OnPlayerHit);

	// Don't rotate character to camera direction
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true; // Rotate character to moving direction
	GetCharacterMovement()->RotationRate = FRotator(0.f, 640.f, 0.f);
	GetCharacterMovement()->bConstrainToPlane = true;
	GetCharacterMovement()->bSnapToPlaneAtStart = true;

	// Create a camera boom...
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetUsingAbsoluteRotation(true); // Don't want arm to rotate when character does
	CameraBoom->TargetArmLength = 800.f;
	CameraBoom->SetRelativeRotation(FRotator(-60.f, 0.f, 0.f));
	CameraBoom->bDoCollisionTest = false; // Don't want to pull camera in when it collides with level

	// Create a camera...
	TopDownCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("TopDownCamera"));
	TopDownCameraComponent->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	TopDownCameraComponent->bUsePawnControlRotation = false; // Camera does not rotate relative to arm

	// Activate ticking in order to update the cursor every frame.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	static ConstructorHelpers::FClassFinder<ABlobProjectile> ProjectileBP(TEXT("/Game/TopDown/Blueprints/BP_BlobProjectile"));
	if (ProjectileBP.Succeeded())
	{
		ProjectileClass = ProjectileBP.Class;
	}
}

void AMissionImblobableCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
}

void AMissionImblobableCharacter::BeginPlay()
{
	Super::BeginPlay();

	InitialSpawnLocation = GetActorLocation();
}

void AMissionImblobableCharacter::FellOutOfWorld(const UDamageType& dmgType)
{
	HandleDeath();
}

void AMissionImblobableCharacter::RemoveActiveProjectile(ABlobProjectile* Projectile)
{
	ActiveProjectiles.Remove(Projectile);
}

bool AMissionImblobableCharacter::IsDashing() const
{
	AMissionImblobablePlayerController* PlayerController = Cast<AMissionImblobablePlayerController>(GetController());

	// Check if the cast succeeded and the controller is valid
	if (PlayerController) {
		return PlayerController->IsDashing();
	}

	return false; // Default if controller is not valid

}

void AMissionImblobableCharacter::StopDashing() 
{
	AMissionImblobablePlayerController* PlayerController = Cast<AMissionImblobablePlayerController>(GetController());

	// Check if the cast succeeded and the controller is valid
	if (PlayerController) {
		PlayerController->StopDashing();
	}
}

void AMissionImblobableCharacter::HandleDeath()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	DisableInput(Cast<APlayerController>(GetController()));

	// Optional: Play death animation or sound
	FTimerHandle RespawnTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(RespawnTimerHandle, this, &AMissionImblobableCharacter::Respawn, 3.0f, false);

}

void AMissionImblobableCharacter::Respawn()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	EnableInput(Cast<APlayerController>(GetController()));
	SetActorLocation(InitialSpawnLocation);
}

void AMissionImblobableCharacter::PullBackBlobs()
{
	for (auto Blob : ActiveProjectiles) {
		Blob->PullBack();
	}
}

void AMissionImblobableCharacter::GetHit()
{
	bIsHit = true;
	FTimerHandle UnHitTimerHandle;
	GetWorld()->GetTimerManager().SetTimer(UnHitTimerHandle, this, &AMissionImblobableCharacter::UnHit, 2.0f, false);
}

FVector AMissionImblobableCharacter::GetClosestBlobPosition()
{
	FVector Result = FVector(100000.0f, 100000.0f, 100000.0f);
	float CurrentDistance = 0.0f;
	float Distance = 100000000.0f;
	for (auto Blob : ActiveProjectiles) {
		CurrentDistance = (Blob->GetActorLocation() - GetActorLocation()).Length();
		if (Blob->IsOnFloor() && CurrentDistance < Distance) {
			Distance = CurrentDistance;
			Result = Blob->GetActorLocation();
		}
	}
	return Result;
}

void AMissionImblobableCharacter::OnPlayerHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{

	// Check if the other actor is a player character
	AMissionImblobableCharacter* OtherPlayer = Cast<AMissionImblobableCharacter>(OtherActor);
	if (OtherPlayer && OtherPlayer != this) 
	{

		// Check if this player is dashing
		if (this->IsDashing()) 
		{
			// If both are dashing, stop dashing for both and apply little knockback in opposite directions
			if (OtherPlayer->IsDashing()) 
			{
				this->StopDashing();
				OtherPlayer->StopDashing();

				// Calculate knockback direction
				FVector KnockbackDirection = (OtherPlayer->GetActorLocation() - GetActorLocation()).GetSafeNormal();
				FVector KnockbackForce = KnockbackDirection * (KnockbackStrength / 30.0f); 

				OtherPlayer->LaunchCharacter(KnockbackForce, true, true);
				this->LaunchCharacter(KnockbackForce * -1.0f, true, true);
			}
			// If just 'this' is dashing, apply knockback to other player
			else {
				// Calculate knockback direction
				FVector KnockbackDirection = (OtherPlayer->GetActorLocation() - GetActorLocation()).GetSafeNormal();
				FVector KnockbackForce = KnockbackDirection * KnockbackStrength; 

				float ZMultiplier = 0.2f; // Can adjust based on testing, maybe between 0.1f and 0.3f
				KnockbackForce.Z += KnockbackStrength * ZMultiplier;

				OtherPlayer->LaunchCharacter(KnockbackForce, true, true);
				OtherPlayer->bIsHit = true;
			}
		}
	}
}

void AMissionImblobableCharacter::UnHit()
{
	bIsHit = false;
}
