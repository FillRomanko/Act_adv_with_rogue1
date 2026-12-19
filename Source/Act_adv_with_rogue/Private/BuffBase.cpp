#include "BuffBase.h"
#include "PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"

ABuffBase::ABuffBase()
{
	PrimaryActorTick.bCanEverTick = false;

	BuffMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BuffMesh"));
	RootComponent = BuffMesh;
	BuffMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupVolume = CreateDefaultSubobject<USphereComponent>(TEXT("PickupVolume"));
	PickupVolume->SetupAttachment(RootComponent);
	PickupVolume->SetSphereRadius(100.0f);
	PickupVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupVolume->SetCollisionResponseToAllChannels(ECR_Overlap);

	PickupParticles = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("PickupParticles"));
	PickupParticles->SetupAttachment(RootComponent);
	PickupParticles->bAutoActivate = true;
}

void ABuffBase::BeginPlay()
{
	Super::BeginPlay();

	if (PickupVolume)
	{
		PickupVolume->OnComponentBeginOverlap.AddDynamic(this, &ABuffBase::OnPickupOverlap);
	}

	// Add slight rotation for visual appeal
}

void ABuffBase::InitializeBuff(const FBuffData& InBuffData, float DurationOverride)
{
	BuffType = InBuffData.BuffType;
	Duration = DurationOverride > 0.0f ? DurationOverride : InBuffData.DefaultDuration;
	Magnitude = InBuffData.Magnitude;
	BuffDescription = InBuffData.Description;

}

void ABuffBase::OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor))
	{
		ApplyBuffToPlayer(Player);
		Destroy();
	}
}

void ABuffBase::ApplyBuffToPlayer(APlayerCharacter* Player)
{
	if (Player)
	{
		Player->ApplyBuff(BuffType, Duration, Magnitude);
	}
}