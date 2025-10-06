// Fill out your copyright notice in the Description page of Project Settings.


#include "BlobProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "MissionImblobableCharacter.h"

// Sets default values
ABlobProjectile::ABlobProjectile()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = true;

    // Create a Sphere Collision Component
    CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
    CollisionComp->InitSphereRadius(10.0f);
    CollisionComp->SetGenerateOverlapEvents(true);
    CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    CollisionComp->OnComponentHit.AddDynamic(this, &ABlobProjectile::OnHit);
    RootComponent = CollisionComp;

    // Create a Projectile Movement Component
    ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
    ProjectileMovement->InitialSpeed = 700.f;
    ProjectileMovement->MaxSpeed = 1500.f; 
    ProjectileMovement->bRotationFollowsVelocity = true;
    ProjectileMovement->bShouldBounce = false;
    ProjectileMovement->Friction = 0.2f; 
    ProjectileMovement->ProjectileGravityScale = 1.0f;
    ProjectileMovement->bIsHomingProjectile = false;

    bOnFloor = false;
    bPulledBack = false;

}

bool ABlobProjectile::IsOnFloor() const
{
    return bOnFloor;
}

void ABlobProjectile::PullBack()
{

    if (bOnFloor && !bPulledBack && ProjectileOwner) {

        bPulledBack = true;

        CollisionComp->SetCollisionResponseToChannel(ECollisionChannel(14), ECR_Ignore);

        UE_LOG(LogTemp, Warning, TEXT("Returning to player!"));

        DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        SetActorEnableCollision(true);

        ProjectileMovement->SetComponentTickEnabled(true);
        ProjectileMovement->SetUpdatedComponent(CollisionComp);

        // Enable Homing
        ProjectileMovement->bIsHomingProjectile = true;
        ProjectileMovement->HomingAccelerationMagnitude = 100000.0f; // Adjust speed

        // Set player as the homing target
        UPrimitiveComponent* PlayerRoot = Cast<UPrimitiveComponent>(ProjectileOwner->GetRootComponent());
        if (PlayerRoot)
        {
            UE_LOG(LogTemp, Warning, TEXT("Target set!"));
            ProjectileMovement->HomingTargetComponent = PlayerRoot;
        }
    }

}

// Called when the game starts or when spawned
void ABlobProjectile::BeginPlay()
{
	Super::BeginPlay();
}

// Called every frame
void ABlobProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

    if (bPulledBack && ProjectileOwner)
    {
        UPrimitiveComponent* PlayerRoot = Cast<UPrimitiveComponent>(ProjectileOwner->GetRootComponent());
        if (PlayerRoot)
        {
            ProjectileMovement->HomingTargetComponent = PlayerRoot;
        }
    }
}

void ABlobProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{

    if (!bPulledBack && OtherComp && OtherComp->GetCollisionObjectType() == 14) { // ECC_GameTraceChannel1 = Floor 
        // Stop the projectile's movement
        if (ProjectileMovement)
        {
            UE_LOG(LogTemp, Warning, TEXT("Blob hits floor"));
            CollisionComp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
            
            bOnFloor = true;
            //ProjectileMovement->StopMovementImmediately();
            ProjectileMovement->ProjectileGravityScale = 0.0f; // Disable gravity
            ProjectileMovement->Velocity = FVector::ZeroVector; // Stop velocity
            ProjectileMovement->SetComponentTickEnabled(false);
        }  

        // Attach to the floor
        AttachToComponent(OtherComp, FAttachmentTransformRules::KeepWorldTransform);

    }
    else {
        AMissionImblobableCharacter* Character = Cast<AMissionImblobableCharacter>(OtherActor);
        if ((bOnFloor || bPulledBack) && Character) 
        {
            if (Character == ProjectileOwner ) { // Ensure only the owner can pick it up
                UE_LOG(LogTemp, Warning, TEXT("Player steps on own Blob"));

                Character->RemoveActiveProjectile(this);
                Destroy(); // Remove the projectile

            }
            else if (bPulledBack) {
                FVector KnockbackDirection = (Character->GetActorLocation() - GetActorLocation()).GetSafeNormal();
                FVector KnockbackForce = KnockbackDirection * Character->KnockbackStrength;

                float ZMultiplier = 0.2f; // Can adjust based on testing, maybe between 0.1f and 0.3f
                KnockbackForce.Z += Character->KnockbackStrength * ZMultiplier;

                Character->LaunchCharacter(KnockbackForce, true, true);

                bPulledBack = false;
                FTimerHandle PullBackTimerHandle;
                GetWorld()->GetTimerManager().SetTimer(PullBackTimerHandle, this, &ABlobProjectile::PullBack, 0.0001f, false);
            }
        }
    }
}