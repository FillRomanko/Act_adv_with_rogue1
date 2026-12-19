#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomData.h"
#include "MysteryPickup.generated.h"

class UStaticMeshComponent;
class USphereComponent;
class UParticleSystemComponent;
class APlayerCharacter;
class UDataTable;

UCLASS()
class ACT_ADV_WITH_ROGUE_API AMysteryPickup : public AActor
{
	GENERATED_BODY()

public:
	AMysteryPickup();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "MysteryPickup")
	void InitializePickup(UDataTable* BuffTable, UDataTable* DebuffTable);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PickupMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* PickupVolume;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UParticleSystemComponent* PickupParticles;

	UPROPERTY()
	UDataTable* BuffDataTable;

	UPROPERTY()
	UDataTable* DebuffDataTable;

	UFUNCTION()
	void OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void ApplyRandomEffect(APlayerCharacter* Player);
};