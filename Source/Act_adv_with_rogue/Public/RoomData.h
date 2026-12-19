#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "RoomData.generated.h"

UENUM(BlueprintType)
enum class ERoomDifficulty : uint8
{
	Normal UMETA(DisplayName = "Normal"),
	Hard UMETA(DisplayName = "Hard")
};

UENUM(BlueprintType)
enum class EObjectDurability : uint8
{
	Wood UMETA(DisplayName = "Wood - Destructible"),
	Metal UMETA(DisplayName = "Metal - Indestructible"),
	None UMETA(DisplayName = "None - No Durability")
};

UENUM(BlueprintType)
enum class ETrapType : uint8
{
	Moving UMETA(DisplayName = "Moving - Trajectory"),
	Static UMETA(DisplayName = "Static")
};

UENUM(BlueprintType)
enum class EBuffType : uint8
{
	SpeedBoost UMETA(DisplayName = "Speed Boost"),
	DamageReduction UMETA(DisplayName = "Damage Reduction"),
	SlowTraps UMETA(DisplayName = "Slow All Moving Objects"),
	PhaseThroughStatic UMETA(DisplayName = "Phase Through Static Traps"),
	HealthRegen UMETA(DisplayName = "Health Regeneration")
};

UENUM(BlueprintType)
enum class EDebuffType : uint8
{
	SlowPlayer UMETA(DisplayName = "Slow Player"),
	IncreasedTrapDamage UMETA(DisplayName = "Increased Trap Damage"),
	DisableAbilities UMETA(DisplayName = "Disable Abilities"),
	Blindness UMETA(DisplayName = "Blindness"),
	Vulnerability UMETA(DisplayName = "Vulnerability")
};

USTRUCT(BlueprintType)
struct FRoomGenerationParams : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MinRooms = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxRooms = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RoomSize = 2000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float WallThickness = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DoorWidth = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DoorHeight = 400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackInterval = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Reach = 330.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AttackPower = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float HitGrace = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxHP = 100.f;
};

USTRUCT(BlueprintType)
struct FDifficultyParams : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ERoomDifficulty Difficulty = ERoomDifficulty::Normal;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traps")
	float MovingTrapSpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traps")
	int32 MinTrapCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traps")
	int32 MaxTrapCount = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Traps")
	float TrapDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buffs")
	bool bAllowBuffs = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buffs")
	int32 MinBuffCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buffs")
	int32 MaxBuffCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buffs")
	float BuffDuration = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debuffs")
	bool bAllowDebuffs = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debuffs")
	int32 MinDebuffCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debuffs")
	int32 MaxDebuffCount = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debuffs")
	float DebuffDuration = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bHasHealthPickup = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	float HealthPickupAmount = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mystery")
	bool bAllowMysteryPickup = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mystery")
	float MysteryPickupChance = 0.3f;
};

USTRUCT(BlueprintType)
struct FTrapData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RowName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ETrapType TrapType = ETrapType::Static;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float BaseDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MoveSpeed = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MoveDistance = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EObjectDurability Durability = EObjectDurability::Wood;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftClassPtr<AActor> TrapClass;
};

USTRUCT(BlueprintType)
struct FBuffData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RowName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EBuffType BuffType = EBuffType::SpeedBoost;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DefaultDuration = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Magnitude = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UParticleSystem> ParticleEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftClassPtr<AActor> BuffClass;
};

USTRUCT(BlueprintType)
struct FDebuffData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName RowName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDebuffType DebuffType = EDebuffType::SlowPlayer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DefaultDuration = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Magnitude = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftObjectPtr<UParticleSystem> ParticleEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSoftClassPtr<AActor> DebuffClass;
};