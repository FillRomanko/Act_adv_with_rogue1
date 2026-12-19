#include "PlayerCharacter.h"
#include "TrapBase.h"
#include "DungeonGameMode.h"
#include "EngineUtils.h"
#include "Animation/AnimInstance.h"
#include "UObject/ConstructorHelpers.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/DamageType.h"
#include "Engine/DamageEvents.h"
#include "RoomData.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Camera setup
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->SocketOffset = FVector(0.0f, 50.0f, 50.0f);

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 600.0f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.0f;

	// Capsule
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	CurrentHealth = MaxHealth;
	bUseControllerRotationYaw = false;
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"));
	static ConstructorHelpers::FClassFinder<UAnimInstance> Anim(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
	GetMesh()->SetSkeletalMesh(Body.Object);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-96), FRotator(0,-90,0));
	GetMesh()->SetAnimInstanceClass(Anim.Class);
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultMappingContextAsset(TEXT("/Game/Input/IMC_Default"));
	DefaultMappingContext = DefaultMappingContextAsset.Object;
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> MouseContextAsset(TEXT("/Game/Input/IMC_MouseLook"));
	MouseContext = MouseContextAsset.Object;
	static ConstructorHelpers::FObjectFinder<UInputAction> MouseLookAsset(TEXT("/Game/Input/Actions/IA_MouseLook"));
	MouseLook = MouseLookAsset.Object;
	static ConstructorHelpers::FObjectFinder<UInputAction> LookActionAsset(TEXT("/Game/Input/Actions/IA_Look"));
	LookAction = LookActionAsset.Object;
	static ConstructorHelpers::FObjectFinder<UInputAction> MoveActionAsset(TEXT("/Game/Input/Actions/IA_Move"));
	MoveAction = MoveActionAsset.Object;
	static ConstructorHelpers::FObjectFinder<UInputAction> JumpInputActionAsset(TEXT("/Game/Input/Actions/IA_Jump"));
	JumpInputAction = JumpInputActionAsset.Object;

}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
				if (MouseContext) Subsystem->AddMappingContext(MouseContext, 1);
			}
		}
	}

	// Create Health Widget
	if (HealthWidgetClass && IsLocallyControlled())
	{
		HealthWidgetInstance = CreateWidget<UUserWidget>(GetWorld(), HealthWidgetClass);
		if (HealthWidgetInstance)
		{
			HealthWidgetInstance->AddToViewport();
		}
	}
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		if (MouseLook) EnhancedInput->BindAction(MouseLook, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		if (LookAction)
			EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		if (JumpInputAction)
			EnhancedInput->BindAction(JumpInputAction, ETriggerEvent::Started, this, &APlayerCharacter::JumpAction);
		if (!AttackAction) AttackAction = NewObject<UInputAction>(this);
		if (auto* PC = Cast<APlayerController>(GetController()))
		{
			if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
			{
				auto* Combat = NewObject<UInputMappingContext>(this);
				Combat->MapKey(AttackAction,EKeys::LeftMouseButton);
				Subsystem->AddMappingContext(Combat,2);
			}
		}
		if (AttackAction)
			EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &APlayerCharacter::Attack);
	}
}

void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdateBuffs(DeltaTime);
	UpdateDebuffs(DeltaTime);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * GetMovementSpeedMultiplier();
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	FVector2D MovementVector = Value.Get<FVector2D>();
	if (Controller && !MovementVector.IsNearlyZero())
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		
		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller)
	{
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void APlayerCharacter::JumpAction()
{
	Jump();
}

void APlayerCharacter::Attack()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < NextAttack || IsDead()) return;
	NextAttack = Now + AttackInterval;
	ATrapBase* Target = nullptr;
	float Best = AttackRange;
	for (TActorIterator<ATrapBase> It(GetWorld()); It; ++It)
	{
		if (It->IsBreaking()) continue;
		const FVector Delta = It->GetActorLocation() - GetActorLocation();
		if (Delta.Size() <= Best && FVector::DotProduct(Delta.GetSafeNormal2D(), GetActorForwardVector()) > .5f)
		{
			Target = *It;
			Best = Delta.Size();
		}
	}
	if (Target) Target->TakeDamageFromSource(AttackDamage, this);
}

float APlayerCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	TakeDamageSimple(ActualDamage);
	return ActualDamage;
}

void APlayerCharacter::TakeDamageSimple(float DamageAmount)
{
	if (IsDead() || GetWorld()->GetTimeSeconds() < NextHit) return;
	NextHit = GetWorld()->GetTimeSeconds() + HitGrace;
	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.f, MaxHealth);
	if (IsDead())
	{
		if (auto* Mode = GetWorld()->GetAuthGameMode<ADungeonGameMode>()) Mode->FinishRun(false);
	}
}

void APlayerCharacter::Heal(float HealAmount)
{
	CurrentHealth = FMath::Clamp(CurrentHealth + HealAmount, 0.0f, MaxHealth);
}

float APlayerCharacter::GetHealthPercent() const
{
	return MaxHealth > 0 ? CurrentHealth / MaxHealth : 0.0f;
}

bool APlayerCharacter::IsDead() const
{
	return CurrentHealth <= 0.0f;
}

void APlayerCharacter::ApplyBuff(EBuffType BuffType, float Duration, float Magnitude)
{
	ActiveBuffs.RemoveAll([BuffType](const FActiveBuff& B){return B.Type == BuffType;});
	FActiveBuff NewBuff;
	NewBuff.Type = BuffType;
	NewBuff.RemainingTime = Duration;
	NewBuff.Magnitude = Magnitude;
	ActiveBuffs.Add(NewBuff);
	if (BuffType == EBuffType::PhaseThroughStatic)
		for (TActorIterator<ATrapBase> It(GetWorld()); It; ++It) It->RefreshCollision(this);
}

void APlayerCharacter::ApplyDebuff(EDebuffType DebuffType, float Duration, float Magnitude)
{
	ActiveDebuffs.Reset();
	FActiveDebuff NewDebuff;
	NewDebuff.Type = DebuffType;
	NewDebuff.RemainingTime = Duration;
	NewDebuff.Magnitude = Magnitude;
	ActiveDebuffs.Add(NewDebuff);
}

bool APlayerCharacter::HasActiveBuff(EBuffType BuffType) const
{
	for (const auto& Buff : ActiveBuffs)
	{
		if (Buff.Type == BuffType && Buff.RemainingTime > 0.0f)
			return true;
	}
	return false;
}

void APlayerCharacter::ClearAllBuffs()
{
	ActiveBuffs.Empty();
	ActiveDebuffs.Empty();
}

void APlayerCharacter::UpdateBuffs(float DeltaTime)
{
	for (int32 i = ActiveBuffs.Num() - 1; i >= 0; --i)
	{
		ActiveBuffs[i].RemainingTime -= DeltaTime;
		if (ActiveBuffs[i].RemainingTime <= 0.0f)
		{
			ActiveBuffs.RemoveAt(i);
		}
	}
}

void APlayerCharacter::UpdateDebuffs(float DeltaTime)
{
	for (int32 i = ActiveDebuffs.Num() - 1; i >= 0; --i)
	{
		ActiveDebuffs[i].RemainingTime -= DeltaTime;
		if (ActiveDebuffs[i].RemainingTime <= 0.0f)
		{
			ActiveDebuffs.RemoveAt(i);
		}
	}
}

float APlayerCharacter::EffectTime(EBuffType Type) const
{
	for (const auto& B : ActiveBuffs) if (B.Type == Type) return B.RemainingTime;
	return 0.f;
}

float APlayerCharacter::SlowTime() const
{
	return ActiveDebuffs.IsEmpty() ? 0.f : ActiveDebuffs[0].RemainingTime;
}

float APlayerCharacter::TrapSpeedScale() const
{
	for (const auto& B : ActiveBuffs)
		if (B.Type == EBuffType::SlowTraps) return FMath::Clamp(1.f-B.Magnitude, .05f, 1.f);
	return 1.f;
}

float APlayerCharacter::GetMovementSpeedMultiplier() const
{
	for (const auto& D : ActiveDebuffs)
		if (D.Type == EDebuffType::SlowPlayer) return FMath::Clamp(1.f-D.Magnitude, .05f, 1.f);
	return 1.f;
}
