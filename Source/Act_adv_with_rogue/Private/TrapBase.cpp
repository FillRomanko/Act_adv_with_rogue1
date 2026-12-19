#include "TrapBase.h"
#include "DungeonVisuals.h"
#include "Kismet/GameplayStatics.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "DrawDebugHelpers.h"
#include "PlayerCharacter.h"

ATrapBase::ATrapBase()
{
	PrimaryActorTick.bCanEverTick = true;

	auto* Body = CreateDefaultSubobject<USphereComponent>(TEXT("TrapBody"));
	Body->InitSphereRadius(65.f);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Body->SetCollisionObjectType(ECC_WorldDynamic);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Block);
	Body->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
	Body->CanCharacterStepUpOn = ECB_No;
	Body->SetGenerateOverlapEvents(false);
	RootPrimitive = Body;
	RootComponent = RootPrimitive;

	TrapMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TrapMesh"));
	TrapMesh->SetupAttachment(RootPrimitive);
	TrapMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);


	TriggerVolume = CreateDefaultSubobject<USphereComponent>(TEXT("TriggerVolume"));
	TriggerVolume->SetupAttachment(RootPrimitive);
	TriggerVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerVolume->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerVolume->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
	TriggerVolume->InitSphereRadius(74.f);
}

void ATrapBase::BeginPlay()
{
	Super::BeginPlay();

	StartLocation = GetActorLocation();

	if (TriggerVolume)
	{
		TriggerVolume->OnComponentBeginOverlap.AddDynamic(this, &ATrapBase::OnOverlapBegin);
	}

	
}

void ATrapBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDestroyed)
	{
		BreakTime += DeltaTime;
		const float T = FMath::Clamp(BreakTime / BreakDuration, 0.f, 1.f);
		if (T >= 1.f) { Destroy(); return; }
		const float Scale = 1.f - FMath::SmoothStep(0.f,1.f,T);
		TrapMesh->SetRelativeScale3D(FVector(1.44,1.44,1.3)*Scale);
		TrapMesh->SetRelativeLocation(FVector(0,0,-65*(1-Scale)));
		return;
	}
	if (!bIsMoving && RootPrimitive->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore)
		RefreshCollision(Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0)));
	if (bIsMoving)
	{
		UpdateMovement(DeltaTime);
	}
}

void ATrapBase::InitializeTrap(const FTrapData& Data, float SpeedScale)
{
	TrapData = Data;
	Durability = Data.Durability;
	BaseDamage = Data.BaseDamage;
	bIsMoving = Data.TrapType == ETrapType::Moving;
	MoveSpeed = Data.MoveSpeed * SpeedScale;
	MoveDirection = FVector::RightVector;
	MoveDistance = FMath::Clamp(Data.MoveDistance,0.f,190.f);
	MaxHealth = CurrentHealth = Data.MaxHealth;
	auto* Shape = Data.Mesh.LoadSynchronous();
	if (!Shape) Shape = LoadObject<UStaticMesh>(nullptr, bIsMoving ?
		TEXT("/Engine/BasicShapes/Sphere.Sphere") : TEXT("/Engine/BasicShapes/Cone.Cone"));
	TrapMesh->SetStaticMesh(Shape);
	TrapMesh->SetRelativeScale3D(FVector(1.44,1.44,1.3));
	Dungeon::Paint(TrapMesh, Durability == EObjectDurability::Metal ?
		FLinearColor(.84f,.004f,.012f) : FLinearColor(1.f,.72f,.005f));
	RefreshCollision(Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0)));
}

void ATrapBase::RefreshCollision(APlayerCharacter* Player)
{
	if (bIsDestroyed || bIsMoving || !Player) return;
	const bool bPhase = Player->HasActiveBuff(EBuffType::PhaseThroughStatic);
	// Let the pawn leave safely if PHASE expires inside a cone.
	if (!bPhase && TriggerVolume->IsOverlappingActor(Player)) return;
	RootPrimitive->SetCollisionResponseToChannel(ECC_Pawn, bPhase ? ECR_Ignore : ECR_Block);
}

void ATrapBase::TriggerTrap(AActor* TriggeredActor)
{
	auto* Player = Cast<APlayerCharacter>(TriggeredActor);
	if (!Player || bIsDestroyed || (!bIsMoving && Player->HasActiveBuff(EBuffType::PhaseThroughStatic))) return;
	OnTrapTriggered.Broadcast(Player);
	Player->TakeDamageSimple(BaseDamage);
}

void ATrapBase::TakeDamageFromSource(float Damage, AActor* DamageInstigator)
{
	if (bIsDestroyed || Durability == EObjectDurability::Metal) return;

	CurrentHealth -= Damage;

	if (CurrentHealth <= 0.0f)
	{
		bIsDestroyed = true;
		SetActorEnableCollision(false);
		Dungeon::Paint(TrapMesh,FLinearColor(1.f,.94f,.65f));
	}
}

void ATrapBase::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor != this)
	{
		if (Cast<APlayerCharacter>(OtherActor))
		{
			TriggerTrap(OtherActor);
		}
	}
}

void ATrapBase::UpdateMovement(float DeltaTime)
{
	const auto* Player = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
	MoveTimer += DeltaTime * MoveSpeed / FMath::Max(MoveDistance,1.f) * (Player ? Player->TrapSpeedScale() : 1.f);

	float Alpha = FMath::Sin(MoveTimer);
	float Offset = Alpha * MoveDistance;

	FVector NewLocation = StartLocation + MoveDirection * Offset;
	SetActorLocation(NewLocation,true);
}