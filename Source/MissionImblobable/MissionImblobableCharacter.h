// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MissionImblobableCharacter.generated.h"

class ABlobProjectile;

UCLASS(Blueprintable)
class AMissionImblobableCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMissionImblobableCharacter();

	// Called every frame.
	virtual void Tick(float DeltaSeconds) override;
	void BeginPlay() override;
	void FellOutOfWorld(const UDamageType& dmgType) override;

	void RemoveActiveProjectile(ABlobProjectile* Projectile);

	bool IsDashing() const;
	void StopDashing();
	void HandleDeath();
	void Respawn();
	void PullBackBlobs();
	void GetHit();

	FVector GetClosestBlobPosition();

	/** Returns TopDownCameraComponent subobject **/
	FORCEINLINE class UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent; }
	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback")
	float KnockbackStrength = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Flag")
	bool bIsGettingCarriedByMe = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knockback")
	bool bIsHit = false;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TSubclassOf<ABlobProjectile> ProjectileClass;

	UPROPERTY()
	TArray<ABlobProjectile*> ActiveProjectiles;

	const int32 MaxProjectiles = 3;

private:
	/** Top down camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class UCameraComponent* TopDownCameraComponent;

	/** Camera boom positioning the camera above the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	class USpringArmComponent* CameraBoom;

	UFUNCTION()
	void OnPlayerHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	FVector InitialSpawnLocation;

	void UnHit();

};

