#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/BoxComponent.h"
#include "RoomData.h"
#include "RoomBase.generated.h"

class ADungeonGameMode;
class APlayerCharacter;
class ATrapBase;
class ABuffBase;
class ADebuffBase;
class AMysteryPickup;
class AHealthPickup;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRoomCompleted, ARoomBase*, Room, bool, bHardPath);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGoalReached, ARoomBase*, Room);

struct FDungeonSign
{
	TWeakObjectPtr<AActor> Anchor;
	FVector Offset;
	FString Text;
	FLinearColor Tint;
	bool bPortal;
};

UCLASS()
class ACT_ADV_WITH_ROGUE_API ARoomBase : public AActor
{
	GENERATED_BODY()

public:
	ARoomBase();
	TArray<FDungeonSign> Signs;

	virtual void BeginPlay() override;

	// Room Initialization
	UFUNCTION(BlueprintCallable, Category = "Room")
	void InitializeRoom(ERoomDifficulty InDifficulty, int32 InRoomIndex, int32 InTotalRooms, ADungeonGameMode* InGameMode);

	UFUNCTION(BlueprintCallable, Category = "Room")
	void SetAsFinalRoom(bool bIsFinal);

	// Location getters
	UFUNCTION(BlueprintCallable, Category = "Room")
	FVector GetEntranceLocation() const;

	UFUNCTION(BlueprintCallable, Category = "Room")
	FVector GetExitLocation(bool bHardPath) const;

	// Room Content Generation
	UFUNCTION(BlueprintCallable, Category = "Room")
	void GenerateRoomContent();

	// Called when player enters (correct signature for OnComponentBeginOverlap)
	UFUNCTION()
	void OnPlayerEntered(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Called when player exits through an exit
	UFUNCTION(BlueprintCallable, Category = "Room")
	void OnPlayerExited(bool bHardPath);

	// Properties
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	ERoomDifficulty Difficulty = ERoomDifficulty::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	int32 RoomIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	int32 TotalRooms = 8;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	bool bIsFinalRoom = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	FDifficultyParams CurrentDifficultyParams;

	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* RoomRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* RoomBounds;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* EntranceTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* NormalExitTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* HardExitTrigger;

	// Goal trigger for final room
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* GoalTrigger;

	// Visual indicators for difficulty
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	UStaticMeshComponent* NormalExitMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	UStaticMeshComponent* HardExitMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	UStaticMeshComponent* GoalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	UMaterialInterface* NormalExitMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	UMaterialInterface* HardExitMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visuals")
	UMaterialInterface* GoalMaterial;

	// Spawned Actors
	UPROPERTY()
	TArray<ATrapBase*> SpawnedTraps;

	UPROPERTY()
	TArray<ABuffBase*> SpawnedBuffs;

	UPROPERTY()
	TArray<ADebuffBase*> SpawnedDebuffs;

	UPROPERTY()
	AMysteryPickup* MysteryPickup = nullptr;

	UPROPERTY()
	AHealthPickup* HealthPickup = nullptr;

	// Pickup Classes (set in editor)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickups")
	TSubclassOf<AMysteryPickup> MysteryPickupClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pickups")
	TSubclassOf<AHealthPickup> HealthPickupClass;

	// GameMode reference
	UPROPERTY()
	ADungeonGameMode* GameModeRef = nullptr;

	// Events
	UPROPERTY(BlueprintAssignable, Category = "Room")
	FOnRoomCompleted OnRoomCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Room")
	FOnGoalReached OnGoalReached;

protected:
	void CreateRoomGeometry();
	virtual void Destroyed() override;

	// Overlap callbacks
	UFUNCTION()
	void OnNormalExitOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnHardExitOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnGoalOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	// Room dimensions
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	float RoomWidth = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	float RoomHeight = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	float RoomDepth = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	float WallThickness = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	float DoorWidth = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room")
	float DoorHeight = 400.0f;

	bool bPlayerEntered = false;
	bool bRoomCompleted = false;
};