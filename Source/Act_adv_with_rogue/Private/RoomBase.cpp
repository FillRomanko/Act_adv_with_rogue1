#include "RoomBase.h"
#include "DungeonVisuals.h"
#include "DungeonGameMode.h"
#include "PlayerCharacter.h"
#include "TrapBase.h"
#include "BuffBase.h"
#include "DebuffBase.h"
#include "MysteryPickup.h"
#include "HealthPickup.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetMathLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

ARoomBase::ARoomBase()
{
	PrimaryActorTick.bCanEverTick = false;

	RoomRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RoomRoot"));
	RootComponent = RoomRoot;

	RoomBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("RoomBounds"));
	RoomBounds->SetupAttachment(RoomRoot);
	RoomBounds->SetBoxExtent(FVector(1000.0f, 1000.0f, 250.0f));
	RoomBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RoomBounds->SetCollisionResponseToAllChannels(ECR_Overlap);

	EntranceTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("EntranceTrigger"));
	EntranceTrigger->SetupAttachment(RoomRoot);
	EntranceTrigger->SetBoxExtent(FVector(90,150,200));
	EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntranceTrigger->SetCollisionResponseToAllChannels(ECR_Overlap);

	NormalExitTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("NormalExitTrigger"));
	NormalExitTrigger->SetupAttachment(RoomRoot);
	NormalExitTrigger->SetBoxExtent(FVector(90,150,200));
	NormalExitTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	NormalExitTrigger->SetCollisionResponseToAllChannels(ECR_Overlap);

	HardExitTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("HardExitTrigger"));
	HardExitTrigger->SetupAttachment(RoomRoot);
	HardExitTrigger->SetBoxExtent(FVector(90,150,200));
	HardExitTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HardExitTrigger->SetCollisionResponseToAllChannels(ECR_Overlap);

	NormalExitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NormalExitMesh"));
	NormalExitMesh->SetupAttachment(RoomRoot);

	HardExitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HardExitMesh"));
	HardExitMesh->SetupAttachment(RoomRoot);

	GoalTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("GoalTrigger"));
	GoalTrigger->SetupAttachment(RoomRoot);
	GoalTrigger->SetBoxExtent(FVector(90,150,200));
	GoalTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GoalTrigger->SetCollisionResponseToAllChannels(ECR_Overlap);

	GoalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GoalMesh"));
	GoalMesh->SetupAttachment(RoomRoot);
}

void ARoomBase::BeginPlay()
{
	Super::BeginPlay();

	// Bind overlap events
	if (EntranceTrigger)
	{
		EntranceTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARoomBase::OnPlayerEntered);
	}
	if (NormalExitTrigger)
	{
		NormalExitTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARoomBase::OnNormalExitOverlap);
	}
	if (HardExitTrigger)
	{
		HardExitTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARoomBase::OnHardExitOverlap);
	}
	if (GoalTrigger)
	{
		GoalTrigger->OnComponentBeginOverlap.AddDynamic(this, &ARoomBase::OnGoalOverlap);
	}

}

void ARoomBase::InitializeRoom(ERoomDifficulty InDifficulty, int32 Index, int32 Count, ADungeonGameMode* Mode)
{
	GameModeRef = Mode;
	Difficulty = InDifficulty;
	RoomIndex = Index;
	TotalRooms = Count;
	const auto Config = Mode->GetGenerationParams();
	RoomWidth = RoomHeight = FMath::Max(2600.f,Config.RoomSize);
	WallThickness = Config.WallThickness;
	DoorWidth = Config.DoorWidth;
	DoorHeight = Config.DoorHeight;
	CurrentDifficultyParams = Mode->GetDifficultyParams(Difficulty);
	SetAsFinalRoom(Index+1 == Count);
	CreateRoomGeometry();
	GenerateRoomContent();
}

void ARoomBase::SetAsFinalRoom(bool bFinal)
{
	bIsFinalRoom = bFinal;
	for (auto* Exit : {NormalExitTrigger,HardExitTrigger})
		Exit->SetCollisionEnabled(bFinal ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
	GoalTrigger->SetCollisionEnabled(bFinal ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
}

FVector ARoomBase::GetEntranceLocation() const
{
	return GetActorLocation()+FVector(-RoomWidth*.5f+470,0,100);
}

FVector ARoomBase::GetExitLocation(bool bHard) const
{
	return GetActorLocation()+FVector(RoomWidth*.5f-130,(bHard?1:-1)*RoomHeight*.25f,100);
}

void ARoomBase::CreateRoomGeometry()
{
	const float R = RoomWidth*.5f;
	auto* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
	const FLinearColor Rock(.055f,.105f,.17f), Trim(.14f,.28f,.36f), Aqua(.025f,.85f,.85f), Gold(1,.48f,.04f);
	auto Block = [&](FVector Pos, FVector Size, FLinearColor Color, bool Solid=true){
		auto* Part = NewObject<UStaticMeshComponent>(this);
		Part->SetupAttachment(RoomRoot);
		Part->SetStaticMesh(Cube);
		Part->SetRelativeLocation(Pos);
		Part->SetRelativeScale3D(Size/100.);
		if (!Solid) Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		Dungeon::Paint(Part,Color);
	};
	Block({0,0,-30},{2*R,2*R,60},Trim);
	// A clear central lane remains between the two side galleries.
	const int Layout = FMath::RandRange(0,2);
	const auto Accent = Difficulty == ERoomDifficulty::Hard ? Gold : Aqua;
	for (int Side : {-1,1})
	{
		for (int j=-1; j<=1; ++j)
		{
			if (Layout == 1 && j==0) continue;
			if (Layout == 2 && j!=0) continue;
			const double X = j*R*.55;
			const double Y = Side*(R-133);
			Block({X,Y,200},{160,175,400},Rock);
			Block({X,Y,390},{174,185,24},Accent,false);
			Block({X,Y,40},{174,185,80},Trim);
		}
		Block({R-15,Side*R*.85,380},{30,65,620},Trim,false);
		Block({R-35,Side*R*.85,385},{12,14,470},Accent,false);
		Block({0,Side*R*.5,2},{2*R,9,3},Accent,false);
	}
	Block({R-30,0,350},{60,220,700},Trim,false);
	for (int i=-1;i<=1;++i)
		Block({R-63,i*50.,420},{8,14,200.-90*FMath::Abs(i)},Accent,false);

	for (int Side : {-1,1})
	{
		const float Edge = Side*(R+WallThickness*.5f);
		Block({Edge,0,350},{WallThickness,2*R,700},Rock);
		Block({0,Edge,350},{2*R,WallThickness,700},Rock);
		Block({0,Side*(R-4),90},{2*R,8,12},Aqua,false);
		for (int i=-2;i<=2;++i)
			Block({i*R*.4f,Side*(R-24),350},{68,48,700},Trim);
		for (int i=-4;i<=4;++i)
			Block({i*R*.21f,Side*R*.5f,1},{5,R,2},Rock,false);
	}
	Block({-R+12,0,DoorHeight*.5f},{24,DoorWidth,DoorHeight},Trim,false);
	Dungeon::Label(this,{-R+40,0,DoorHeight+100},TEXT("SEALED"),FColor::White);
	if (bIsFinalRoom)
	{
		GoalTrigger->SetRelativeLocation({R-275,0,100});
		GoalMesh->SetStaticMesh(Cube);
		GoalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GoalMesh->SetRelativeLocationAndRotation({R-275,0,130},FRotator(45,0,45));
		Dungeon::Paint(GoalMesh,Gold);
		Dungeon::Label(this,{R-275,0,270},TEXT("THE STONE"),FColor::Yellow);
		return;
	}
	for (bool Hard : {false,true})
	{
		auto* Exit = Hard ? HardExitTrigger : NormalExitTrigger;
		Exit->SetWorldLocation(GetExitLocation(Hard));
		Exit->SetBoxExtent({90,DoorWidth*.5f,200});
		const double Y = Exit->GetRelativeLocation().Y;
		const auto Tint = Hard ? Gold : Aqua;
		for (int Side : {-1,1})
			Block({R-36,Y+Side*DoorWidth*.5f,DoorHeight*.5f},{70,32,DoorHeight},Tint,false);
		Block({R-12,Y,DoorHeight*.5},{18,DoorWidth,DoorHeight},FLinearColor(.004f,.008f,.025f),false);
		Block({R-36,Y,DoorHeight},{70,DoorWidth+32,32},Tint,false);
		Block({R-120,Y,3},{240,DoorWidth,6},Tint,false);
		Dungeon::Label(this,{R-80,Y,DoorHeight+110},Hard?TEXT("HARD  + HP"):TEXT("NORMAL"),Tint.ToFColor(true));
	}
}

// Reserve one cell per object. Keep spawn and both exits clear.
void ARoomBase::GenerateRoomContent()
{
	TArray<FVector> Cells;
	const float R = RoomWidth*.5f;
	for (int X=-2; X<=2; ++X)
		for (int Y=-2; Y<=2; ++Y)
			Cells.Add(GetActorLocation()+FVector(X*(R-760)/2,Y*(R-320)/2,65));
	auto Next = [&](){
		const int32 Index = FMath::RandRange(0,Cells.Num()-1);
		FVector Pos = Cells[Index];
		Cells.RemoveAtSwap(Index);
		return Pos;
	};
	const auto& P = CurrentDifficultyParams;
	TArray<FTrapData*> Traps;
	if (GameModeRef->TrapDataTable) GameModeRef->TrapDataTable->GetAllRows(TEXT("Room"),Traps);
	// Keep a free cell for guaranteed healing, even with custom table values.
	const int Capacity = Cells.Num() - ((Difficulty == ERoomDifficulty::Hard || P.bHasHealthPickup) ? 1 : 0);
	const int Count = FMath::Clamp(FMath::RandRange(P.MinTrapCount,P.MaxTrapCount),1,Capacity);
	for (int i=0; i<Count; ++i)
	{
		FTrapData Data;
		if (Traps.Num()) Data = *Traps[i<Traps.Num()?i:FMath::RandRange(0,Traps.Num()-1)];
		Data.BaseDamage *= P.TrapDamage / 10.f;
		auto* Trap = GetWorld()->SpawnActor<ATrapBase>(Next(),FRotator::ZeroRotator);
		Trap->InitializeTrap(Data,P.MovingTrapSpeedMultiplier);
		SpawnedTraps.Add(Trap);
	}
	if (Difficulty == ERoomDifficulty::Hard || P.bHasHealthPickup)
	{
		HealthPickup = GetWorld()->SpawnActor<AHealthPickup>(Next(),FRotator::ZeroRotator);
		HealthPickup->InitializePickup(P.HealthPickupAmount);
		Dungeon::Pickup(this,HealthPickup,TEXT("+ HP"),{.02f,1,.25f});
	}
	TArray<FBuffData*> Buffs;
	if (GameModeRef->BuffDataTable) GameModeRef->BuffDataTable->GetAllRows(TEXT("Room"),Buffs);
	const int NumBuffs = FMath::RandRange(P.MinBuffCount,P.MaxBuffCount);
	for (int i=0; P.bAllowBuffs && Buffs.Num() && Cells.Num() && i<NumBuffs; ++i)
	{
		const auto& Data = *Buffs[FMath::RandRange(0,Buffs.Num()-1)];
		auto* Item = GetWorld()->SpawnActor<ABuffBase>(Next(),FRotator::ZeroRotator);
		Item->InitializeBuff(Data,P.BuffDuration);
		SpawnedBuffs.Add(Item);
		Dungeon::Pickup(this,Item,Data.BuffType==EBuffType::SlowTraps?TEXT("SLOW TRAPS"):TEXT("PHASE"),{.02f,.85f,1});
	}
	TArray<FDebuffData*> Debuffs;
	if (GameModeRef->DebuffDataTable) GameModeRef->DebuffDataTable->GetAllRows(TEXT("Room"),Debuffs);
	const int NumDebuffs = FMath::RandRange(P.MinDebuffCount,P.MaxDebuffCount);
	for (int i=0; P.bAllowDebuffs && Debuffs.Num() && Cells.Num() && i<NumDebuffs; ++i)
	{
		auto* Item = GetWorld()->SpawnActor<ADebuffBase>(Next(),FRotator::ZeroRotator);
		Item->InitializeDebuff(*Debuffs[0],P.DebuffDuration);
		SpawnedDebuffs.Add(Item);
		Dungeon::Pickup(this,Item,TEXT("HEAVY"),{1,.12f,.25f});
	}
	if (Cells.Num() && P.bAllowMysteryPickup && FMath::FRand()<P.MysteryPickupChance)
	{
		MysteryPickup = GetWorld()->SpawnActor<AMysteryPickup>(Next(),FRotator::ZeroRotator);
		MysteryPickup->InitializePickup(GameModeRef->BuffDataTable,GameModeRef->DebuffDataTable);
		Dungeon::Pickup(this,MysteryPickup,TEXT("RANDOM"),{.85f,.2f,1});
	}
}

void ARoomBase::Destroyed()
{
	for (auto* Item : SpawnedTraps) if (IsValid(Item)) Item->Destroy();
	for (auto* Item : SpawnedBuffs) if (IsValid(Item)) Item->Destroy();
	for (auto* Item : SpawnedDebuffs) if (IsValid(Item)) Item->Destroy();
	if (IsValid(HealthPickup)) HealthPickup->Destroy();
	if (IsValid(MysteryPickup)) MysteryPickup->Destroy();
	Super::Destroyed();
}

void ARoomBase::OnGoalOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsFinalRoom) return;

	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (Player)
	{
		OnGoalReached.Broadcast(this);
	}
}

void ARoomBase::OnPlayerEntered(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bPlayerEntered) return;

	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (!Player) return;

	bPlayerEntered = true;

	// Disable entrance trigger (no backtracking)
	if (EntranceTrigger)
	{
		EntranceTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
}

void ARoomBase::OnNormalExitOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bRoomCompleted || bIsFinalRoom) return;

	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (Player)
	{
		bRoomCompleted = true;
		OnRoomCompleted.Broadcast(this, false);
	}
}

void ARoomBase::OnHardExitOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bRoomCompleted || bIsFinalRoom) return;

	APlayerCharacter* Player = Cast<APlayerCharacter>(OtherActor);
	if (Player)
	{
		bRoomCompleted = true;
		OnRoomCompleted.Broadcast(this, true);
	}
}

void ARoomBase::OnPlayerExited(bool bHardPath)
{
	// Cleanup if needed
}