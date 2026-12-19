#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomData.h"
#include "BuffBase.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UParticleSystemComponent;
class APlayerCharacter;

UCLASS()
class ACT_ADV_WITH_ROGUE_API ABuffBase : public AActor
{
	GENERATED_BODY()

public:
	ABuffBase();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Buff")
	void InitializeBuff(const FBuffData& InBuffData, float DurationOverride = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Buff")
	EBuffType GetBuffType() const { return BuffType; }

	UFUNCTION(BlueprintCallable, Category = "Buff")
	float GetDuration() const { return Duration; }

	UFUNCTION(BlueprintCallable, Category = "Buff")
	float GetMagnitude() const { return Magnitude; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* BuffMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* PickupVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UParticleSystemComponent* PickupParticles;

	UPROPERTY()
	EBuffType BuffType = EBuffType::SpeedBoost;

	UPROPERTY()
	float Duration = 10.0f;

	UPROPERTY()
	float Magnitude = 1.0f;

	UPROPERTY()
	FString BuffDescription;

	UFUNCTION()
	void OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ApplyBuffToPlayer(APlayerCharacter* Player);
};