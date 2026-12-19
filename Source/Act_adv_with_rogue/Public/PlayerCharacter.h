#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "RoomData.h" // Для EBuffType, EDebuffType
#include "PlayerCharacter.generated.h"

class UInputMappingContext;
class UInputAction;
class UUserWidget;

USTRUCT(BlueprintType)
struct FActiveBuff
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	EBuffType Type = EBuffType::SlowTraps;

	UPROPERTY(BlueprintReadWrite)
	float RemainingTime = 0;

	UPROPERTY(BlueprintReadWrite)
	float Magnitude = 0;
};

USTRUCT(BlueprintType)
struct FActiveDebuff
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite)
	EDebuffType Type = EDebuffType::SlowPlayer;

	UPROPERTY(BlueprintReadWrite)
	float RemainingTime = 0;

	UPROPERTY(BlueprintReadWrite)
	float Magnitude = 0;
};

UCLASS()
class ACT_ADV_WITH_ROGUE_API APlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APlayerCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

public:
	virtual void Tick(float DeltaTime) override;

	// Movement
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void Move(const FInputActionValue& Value);

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void Look(const FInputActionValue& Value);

	UFUNCTION(BlueprintCallable, Category = "Movement")
	void JumpAction();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Attack();

	// Health System
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", Meta = (ClampMin = "0"))
	float MaxHealth = 100.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	float CurrentHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	TSubclassOf<UUserWidget> HealthWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Health")
	UUserWidget* HealthWidgetInstance = nullptr;

	// Правильный override виртуальной функции APawn::TakeDamage
	float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// Упрощенный метод для Blueprint
	UFUNCTION(BlueprintCallable, Category = "Health")
	void TakeDamageSimple(float DamageAmount);

	UFUNCTION(BlueprintCallable, Category = "Health")
	void Heal(float HealAmount);

	UFUNCTION(BlueprintCallable, Category = "Health")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintCallable, Category = "Health")
	bool IsDead() const;

	// Buff/Debuff System
	UFUNCTION(BlueprintCallable, Category = "Buffs")
	void ApplyBuff(EBuffType BuffType, float Duration, float Magnitude);

	UFUNCTION(BlueprintCallable, Category = "Buffs")
	void ApplyDebuff(EDebuffType DebuffType, float Duration, float Magnitude);

	UFUNCTION(BlueprintCallable, Category = "Buffs")
	bool HasActiveBuff(EBuffType BuffType) const;

	UFUNCTION(BlueprintCallable, Category = "Buffs")
	void ClearAllBuffs();

	// Combat
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackRange = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackDamage = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TSubclassOf<UDamageType> DamageTypeClass;

	// Components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	// Enhanced Input
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* JumpInputAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	UInputAction* AttackAction;

	float TrapSpeedScale() const;
	float EffectTime(EBuffType Type) const;
	float SlowTime() const;
	float HitGrace = 1.f;
	float AttackInterval = .35f;
private:
	float NextHit = 0.f;
	float NextAttack = 0.f;
	float WalkSpeed = 500.f;
	UPROPERTY()
	UInputMappingContext* MouseContext;
	UPROPERTY()
	UInputAction* MouseLook;
	UPROPERTY()
	TArray<FActiveBuff> ActiveBuffs;

	UPROPERTY()
	TArray<FActiveDebuff> ActiveDebuffs;

	void UpdateBuffs(float DeltaTime);
	void UpdateDebuffs(float DeltaTime);
	float GetMovementSpeedMultiplier() const;
	
};