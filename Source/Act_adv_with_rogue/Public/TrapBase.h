#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomData.h"
#include "TrapBase.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTrapTriggered, AActor*, TriggeredActor);

UCLASS()
class ACT_ADV_WITH_ROGUE_API ATrapBase : public AActor
{
	GENERATED_BODY()

public:
	ATrapBase();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	bool IsBreaking() const { return bIsDestroyed; }
	bool IsMovingTrap() const { return bIsMoving; }
	void RefreshCollision(class APlayerCharacter* Player);

	UFUNCTION(BlueprintCallable, Category = "Trap")
	void InitializeTrap(const FTrapData& InTrapData, float SpeedScale);

	UFUNCTION(BlueprintCallable, Category = "Trap")
	void TriggerTrap(AActor* TriggeredActor);

	UFUNCTION(BlueprintCallable, Category = "Trap")
	EObjectDurability GetDurability() const { return Durability; }

	UFUNCTION(BlueprintCallable, Category = "Trap")
	void TakeDamageFromSource(float Damage, AActor* DamageInstigator);

	UPROPERTY(BlueprintAssignable, Category = "Trap")
	FOnTrapTriggered OnTrapTriggered;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* TrapMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* TriggerVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPrimitiveComponent* RootPrimitive;

	UPROPERTY()
	FTrapData TrapData;

	UPROPERTY()
	EObjectDurability Durability = EObjectDurability::Wood;

	UPROPERTY()
	float CurrentHealth = 100.0f;

	UPROPERTY()
	float MaxHealth = 100.0f;

	UPROPERTY()
	float BaseDamage = 10.0f;

	UPROPERTY()
	float MoveSpeed = 100.0f;

	UPROPERTY()
	FVector MoveDirection = FVector::ForwardVector;

	UPROPERTY()
	float MoveDistance = 500.0f;

	UPROPERTY()
	FVector StartLocation;

	UPROPERTY()
	float MoveTimer = 0.0f;

	UPROPERTY()
	bool bIsMoving = true;

	

	UPROPERTY()
	bool bIsDestroyed = false;

	UPROPERTY(EditDefaultsOnly, Category="Trap", meta=(ClampMin="0.05"))
	float BreakDuration = .48f;
	float BreakTime = 0.f;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void UpdateMovement(float DeltaTime);
	
};