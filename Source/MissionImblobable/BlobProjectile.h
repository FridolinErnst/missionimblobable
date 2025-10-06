// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/SphereComponent.h" 
#include "GameFramework/ProjectileMovementComponent.h" 
#include "BlobProjectile.generated.h"

class AMissionImblobableCharacter;

UCLASS()
class MISSIONIMBLOBABLE_API ABlobProjectile : public AActor
{
    GENERATED_BODY()

    bool bOnFloor;
    bool bPulledBack;

    public:
        ABlobProjectile();

        bool IsOnFloor() const;

        void PullBack();

    protected:
        virtual void BeginPlay() override;

    public:
        virtual void Tick(float DeltaTime) override;

        /** Sphere Collision Component */
        UPROPERTY(VisibleAnywhere, Category = "Components")
        class USphereComponent* CollisionComp;

        /** Projectile Movement Component */
        UPROPERTY(VisibleAnywhere, Category = "Movement")
        class UProjectileMovementComponent* ProjectileMovement;

        UPROPERTY()
        AMissionImblobableCharacter* ProjectileOwner;

        /** Function to handle collisions */
        UFUNCTION()
        void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

};
