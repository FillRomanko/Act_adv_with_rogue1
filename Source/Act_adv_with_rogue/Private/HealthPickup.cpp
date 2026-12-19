#include "HealthPickup.h"
#include "PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"

AHealthPickup::AHealthPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	PickupMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PickupMesh"));
	RootComponent = PickupMesh;
	PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PickupVolume = CreateDefaultSubobject<USphereComponent>(TEXT("PickupVolume"));
	PickupVolume->SetupAttachment(RootComponent);
	PickupVolume->SetSphereRadius(100.0f);
	PickupVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupVolume->SetCollisionResponseToAllChannels(ECR_Overlap);

	PickupParticles = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("PickupParticles"));
	PickupParticles->SetupAttachment(RootComponent);
	PickupParticles->bAutoActivate = true;
}

void AHealthPickup::BeginPlay()
{
	Super::BeginPlay();

	if (PickupVolume)
	{
		PickupVolume->OnComponentBeginOverlap.AddDynamic(this, &AHealthPickup::OnPickupOverlap);
	}

}

void AHealthPickup::InitializePickup(float InHealAmount)
{
	HealAmount = InHealAmount;
}

void AHealthPickup::OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor))
	{
		ApplyHealToPlayer(Player);
		Destroy();
	}
}

void AHealthPickup::ApplyHealToPlayer(APlayerCharacter* Player)
{
	if (Player)
	{
		Player->Heal(HealAmount);
	}
}