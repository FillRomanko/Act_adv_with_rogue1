#include "DebuffBase.h"
#include "PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"

ADebuffBase::ADebuffBase()
{
	PrimaryActorTick.bCanEverTick = false;

	DebuffMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DebuffMesh"));
	RootComponent = DebuffMesh;
	DebuffMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupVolume = CreateDefaultSubobject<USphereComponent>(TEXT("PickupVolume"));
	PickupVolume->SetupAttachment(RootComponent);
	PickupVolume->SetSphereRadius(100.0f);
	PickupVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupVolume->SetCollisionResponseToAllChannels(ECR_Overlap);

	PickupParticles = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("PickupParticles"));
	PickupParticles->SetupAttachment(RootComponent);
	PickupParticles->bAutoActivate = true;
}

void ADebuffBase::BeginPlay()
{
	Super::BeginPlay();

	if (PickupVolume)
	{
		PickupVolume->OnComponentBeginOverlap.AddDynamic(this, &ADebuffBase::OnPickupOverlap);
	}

}

void ADebuffBase::InitializeDebuff(const FDebuffData& InDebuffData, float DurationOverride)
{
	DebuffType = InDebuffData.DebuffType;
	Duration = DurationOverride > 0.0f ? DurationOverride : InDebuffData.DefaultDuration;
	Magnitude = InDebuffData.Magnitude;
	DebuffDescription = InDebuffData.Description;

}

void ADebuffBase::OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor))
	{
		ApplyDebuffToPlayer(Player);
		Destroy();
	}
}

void ADebuffBase::ApplyDebuffToPlayer(APlayerCharacter* Player)
{
	if (Player)
	{
		Player->ApplyDebuff(DebuffType, Duration, Magnitude);
	}
}