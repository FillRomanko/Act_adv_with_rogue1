#include "MysteryPickup.h"
#include "PlayerCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"
#include "Kismet/KismetMathLibrary.h"
#include "RoomData.h"

AMysteryPickup::AMysteryPickup()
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

void AMysteryPickup::BeginPlay()
{
	Super::BeginPlay();

	if (PickupVolume)
	{
		PickupVolume->OnComponentBeginOverlap.AddDynamic(this, &AMysteryPickup::OnPickupOverlap);
	}

}

void AMysteryPickup::InitializePickup(UDataTable* InBuffTable, UDataTable* InDebuffTable)
{
	BuffDataTable = InBuffTable;
	DebuffDataTable = InDebuffTable;
}

void AMysteryPickup::OnPickupOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor))
	{
		ApplyRandomEffect(Player);
		Destroy();
	}
}

void AMysteryPickup::ApplyRandomEffect(APlayerCharacter* Player)
{
	if (!Player) return;

	// 50/50 chance for buff or debuff
	bool bGiveBuff = FMath::FRand() < 0.5f;

	if (bGiveBuff && BuffDataTable)
	{
		TArray<FBuffData*> AllBuffs;
		BuffDataTable->GetAllRows<FBuffData>(TEXT(""), AllBuffs);
		if (AllBuffs.Num() > 0)
		{
			FBuffData* RandomBuff = AllBuffs[FMath::RandRange(0, AllBuffs.Num() - 1)];
			if (RandomBuff)
			{
				Player->ApplyBuff(RandomBuff->BuffType, RandomBuff->DefaultDuration, RandomBuff->Magnitude);
			}
		}
	}
	else if (DebuffDataTable)
	{
		TArray<FDebuffData*> AllDebuffs;
		DebuffDataTable->GetAllRows<FDebuffData>(TEXT(""), AllDebuffs);
		if (AllDebuffs.Num() > 0)
		{
			FDebuffData* RandomDebuff = AllDebuffs[FMath::RandRange(0, AllDebuffs.Num() - 1)];
			if (RandomDebuff)
			{
				Player->ApplyDebuff(RandomDebuff->DebuffType, RandomDebuff->DefaultDuration, RandomDebuff->Magnitude);
			}
		}
	}
}