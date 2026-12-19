#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HealthPickup.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UParticleSystemComponent;
class APlayerCharacter;

UCLASS()
class ACT_ADV_WITH_ROGUE_API AHealthPickup : public AActor
{
	GENERATED_BODY()

public:
	AHealthPickup();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "HealthPickup")
	void InitializePickup(float InHealAmount);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PickupMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* PickupVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UParticleSystemComponent* PickupParticles;

	UPROPERTY()
	float HealAmount = 25.0f;

	UFUNCTION()
	void OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ApplyHealToPlayer(APlayerCharacter* Player);
};