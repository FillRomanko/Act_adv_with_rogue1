#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomData.h"
#include "DebuffBase.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UParticleSystemComponent;
class APlayerCharacter;

UCLASS()
class ACT_ADV_WITH_ROGUE_API ADebuffBase : public AActor
{
	GENERATED_BODY()

public:
	ADebuffBase();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Debuff")
	void InitializeDebuff(const FDebuffData& InDebuffData, float DurationOverride = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Debuff")
	EDebuffType GetDebuffType() const { return DebuffType; }

	UFUNCTION(BlueprintCallable, Category = "Debuff")
	float GetDuration() const { return Duration; }

	UFUNCTION(BlueprintCallable, Category = "Debuff")
	float GetMagnitude() const { return Magnitude; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* DebuffMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* PickupVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UParticleSystemComponent* PickupParticles;

	UPROPERTY()
	EDebuffType DebuffType = EDebuffType::SlowPlayer;

	UPROPERTY()
	float Duration = 10.0f;

	UPROPERTY()
	float Magnitude = 0.5f;

	UPROPERTY()
	FString DebuffDescription;

	UFUNCTION()
	void OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ApplyDebuffToPlayer(APlayerCharacter* Player);
};