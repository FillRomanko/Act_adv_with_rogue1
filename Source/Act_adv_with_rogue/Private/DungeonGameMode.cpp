#include "DungeonGameMode.h"
#include "DungeonHUD.h"
#include "TrapBase.h"
#include "BuffBase.h"
#include "DebuffBase.h"
#include "UnrealClient.h"
#include "HealthPickup.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "RoomBase.h"
#include "PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/DataTable.h"

ADungeonGameMode::ADungeonGameMode()
{
	DefaultPawnClass = APlayerCharacter::StaticClass();

	HUDClass = ADungeonHUD::StaticClass();
	RoomClass = ARoomBase::StaticClass();
	FinalRoomClass = ARoomBase::StaticClass();
}

void ADungeonGameMode::BeginPlay()
{
	Super::BeginPlay();
	LoadDataTableParams();
	StartNewRun();
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(),TEXT("DungeonSmoke")))
	{
		const bool bCapture = FParse::Param(FCommandLine::Get(),TEXT("DungeonCapture"));
		if (bCapture)
		{
			FTimerHandle Capture;
			GetWorldTimerManager().SetTimer(Capture,FTimerDelegate::CreateLambda([]{
				FScreenshotRequest::RequestScreenshot(true);
			}),5.f,false);
		}
		FTimerHandle Step;
		GetWorldTimerManager().SetTimer(Step, FTimerDelegate::CreateWeakLambda(this,[this]{
			auto* P = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this,0));
			bool Ok = P && CurrentRoom && RoomGenerationParamsTable && DifficultyParamsTable && TrapDataTable &&
				BuffDataTable && DebuffDataTable && TotalRoomsToGenerate>=6 && TotalRoomsToGenerate<=10;
			if (Ok)
			{
				Ok = P->MoveAction && P->JumpInputAction && P->DefaultMappingContext && P->GetMesh()->GetSkeletalMeshAsset();
				const bool bAllHard = FParse::Param(FCommandLine::Get(),TEXT("AllHard"));
				for (int i=1; Ok && i<=TotalRoomsToGenerate; ++i)
				{
					auto* Room = CurrentRoom;
					const int32 Extra = bAllHard ? i-1 : i/2;
					Ok = CurrentRoomIndex==i && IsValid(Room->HealthPickup)==(i>1 && (bAllHard || i%2==0))
						&& Room->CurrentDifficultyParams.MinTrapCount == 3+Extra
						&& Room->CurrentDifficultyParams.MaxTrapCount == 5+Extra
						&& FMath::IsWithinInclusive(Room->SpawnedTraps.Num(),3+Extra,5+Extra);
					if (!Ok) break;
					if (i==1)
					{
						P->ApplyBuff(EBuffType::SlowTraps,5,.5);
						Ok = P->TrapSpeedScale()==.5f;
						P->ClearAllBuffs();
						ATrapBase* Wood = nullptr;
						ATrapBase* Metal = nullptr;
						ATrapBase* Ball = nullptr;
						auto Blocks = [this,P](ATrapBase* Trap){
							FHitResult Hit;
							const FVector Center = Trap->GetActorLocation();
							return GetWorld()->SweepSingleByChannel(Hit,Center-FVector(155,0,0),Center,
								FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(35),FCollisionQueryParams(NAME_None,false,P))
								&& Hit.GetActor()==Trap;
						};
						for (auto* Trap : Room->SpawnedTraps)
						{
							if (Trap->GetDurability()==EObjectDurability::Wood) Wood = Trap;
							else if (Trap->IsMovingTrap()) Ball = Trap;
							else Metal = Trap;
							Ok &= Blocks(Trap);
						}
						if (!Wood || !Metal || !Ball || Room->SpawnedBuffs.IsEmpty()) { Ok=false; break; }
						P->ApplyBuff(EBuffType::PhaseThroughStatic,5,1);
						Ok &= !Blocks(Wood) && !Blocks(Metal) && Blocks(Ball);
						P->SetActorLocation(Wood->GetActorLocation());
						Ok &= P->GetHealthPercent()==1;
						P->ClearAllBuffs();
						auto* Item = Room->SpawnedBuffs[0];
						const auto Type = Item->GetBuffType();
						P->SetActorLocation(Item->GetActorLocation());
						Ok &= P->HasActiveBuff(Type) && !IsValid(Item);
						P->ClearAllBuffs();
						Wood->TakeDamageFromSource(999,P);
						Metal->TakeDamageFromSource(999,P);
						Metal->RefreshCollision(P);
						Ok &= Wood->IsBreaking() && !Blocks(Wood) && !Metal->IsBreaking() && Blocks(Metal);
						Wood->Tick(.2f);
						Ok &= IsValid(Wood);
						Wood->Tick(.4f);
						Ok &= !IsValid(Wood);
						P->SetActorLocation(Metal->GetActorLocation());
						Ok &= P->GetHealthPercent()<1;
					}
					if (i==2)
					{
						P->SetActorLocation(Room->HealthPickup->GetActorLocation());
						Ok &= P->GetHealthPercent()==1;
						if (Room->SpawnedDebuffs.IsEmpty()) { Ok=false; break; }
						P->SetActorLocation(Room->SpawnedDebuffs[0]->GetActorLocation());
						Ok &= P->SlowTime()>0;
					}
					const FVector Goal = Room->bIsFinalRoom ? Room->GoalTrigger->GetComponentLocation() : Room->GetExitLocation(bAllHard || i%2==1);
					P->SetActorLocation(Goal,false,nullptr,ETeleportType::TeleportPhysics);
				}
			}
			UE_LOG(LogTemp, Display, TEXT("DUNGEON_SMOKE_%s"), Ok && Result==1 ? TEXT("PASS") : TEXT("FAIL"));
			FPlatformMisc::RequestExit(false);
		}),bCapture ? 7.f : 1.f,false);
	}
#endif
}

void ADungeonGameMode::LoadDataTableParams()
{
	if (!RoomGenerationParamsTable) RoomGenerationParamsTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Dungeon/Data/DT_RoomGeneration.DT_RoomGeneration"));
	if (!DifficultyParamsTable) DifficultyParamsTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Dungeon/Data/DT_Difficulty.DT_Difficulty"));
	if (!TrapDataTable) TrapDataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Dungeon/Data/DT_Traps.DT_Traps"));
	if (!BuffDataTable) BuffDataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Dungeon/Data/DT_Buffs.DT_Buffs"));
	if (!DebuffDataTable) DebuffDataTable = LoadObject<UDataTable>(nullptr, TEXT("/Game/Dungeon/Data/DT_Debuffs.DT_Debuffs"));
}

FRoomGenerationParams ADungeonGameMode::GetGenerationParams() const
{
	if (RoomGenerationParamsTable)
	{
		if (const FRoomGenerationParams* Params = RoomGenerationParamsTable->FindRow<FRoomGenerationParams>(FName("Default"), TEXT("")))
		{
			return *Params;
		}
	}
	return FRoomGenerationParams();
}

FDifficultyParams ADungeonGameMode::GetDifficultyParams(ERoomDifficulty Difficulty) const
{
	FDifficultyParams Base;
	if (DifficultyParamsTable)
	{
		if (const auto* Normal = DifficultyParamsTable->FindRow<FDifficultyParams>(TEXT("Normal"), TEXT("Starting trap range")))
			Base = *Normal;
	}
	FDifficultyParams Params = Base;
	if (Difficulty == ERoomDifficulty::Hard && DifficultyParamsTable)
	{
		if (const auto* Hard = DifficultyParamsTable->FindRow<FDifficultyParams>(TEXT("Hard"), TEXT("Room modifiers")))
			Params = *Hard;
	}
	// The range persists across doors. Damage, speed and rewards belong to the selected room.
	Params.MinTrapCount = Base.MinTrapCount + HardChoices;
	Params.MaxTrapCount = Base.MaxTrapCount + HardChoices;
	return Params;
}

void ADungeonGameMode::StartNewRun()
{
	const auto Config = GetGenerationParams();
	const int32 Min = FMath::Clamp(Config.MinRooms, 6, 10);
	TotalRoomsToGenerate = FMath::RandRange(Min, FMath::Clamp(Config.MaxRooms, Min, 10));
	CurrentRoomIndex = Result = 0;
	HardChoices = 0;
#if WITH_EDITOR
	if (FParse::Param(FCommandLine::Get(),TEXT("DungeonSmoke")) && FParse::Param(FCommandLine::Get(),TEXT("AllHard")))
		TotalRoomsToGenerate = 10;
#endif
	if (auto* Player = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Player->MaxHealth = Player->CurrentHealth = Config.MaxHP;
		Player->AttackDamage = Config.AttackPower;
		Player->AttackRange = Config.Reach;
		Player->AttackInterval = Config.AttackInterval;
		Player->HitGrace = Config.HitGrace;
		Player->ClearAllBuffs();
	}
	EnterRoom(ERoomDifficulty::Normal);
}

void ADungeonGameMode::OnRoomCompleted(ARoomBase* Room, bool bHard)
{
	if (Room != CurrentRoom || Result || CurrentRoomIndex >= TotalRoomsToGenerate) return;
	EnterRoom(bHard ? ERoomDifficulty::Hard : ERoomDifficulty::Normal);
}

void ADungeonGameMode::EnterRoom(ERoomDifficulty Difficulty)
{
	auto* Player = Cast<APlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player) return;
	const float Size = FMath::Max(2600.f, GetGenerationParams().RoomSize);
	const bool bLast = CurrentRoomIndex+1 == TotalRoomsToGenerate;
	// Alternate two isolated slots. Only the chosen path exists.
	const FVector Center((CurrentRoomIndex % 2) * (Size + 1200.f), 0, 0);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	auto* Room = GetWorld()->SpawnActor<ARoomBase>(bLast ? FinalRoomClass : RoomClass, Center, FRotator::ZeroRotator, Params);
	if (!Room) return;
	auto* Previous = CurrentRoom;
	CurrentRoom = Room;
	Room->OnRoomCompleted.AddDynamic(this, &ADungeonGameMode::OnRoomCompleted);
	Room->OnGoalReached.AddDynamic(this, &ADungeonGameMode::OnPlayerReachedGoal);
	if (Difficulty == ERoomDifficulty::Hard) ++HardChoices;
	Room->InitializeRoom(Difficulty, CurrentRoomIndex, TotalRoomsToGenerate, this);
	++CurrentRoomIndex;
	Player->GetCharacterMovement()->StopMovementImmediately();
	Player->SetActorLocationAndRotation(Room->GetEntranceLocation(), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	if (Player->GetController()) Player->GetController()->SetControlRotation(FRotator(-14,0,0));
	if (Previous) Previous->Destroy();
	UE_LOG(LogTemp, Display, TEXT("Dungeon room %d/%d hard=%d range=%d-%d traps=%d"), CurrentRoomIndex, TotalRoomsToGenerate, Difficulty == ERoomDifficulty::Hard, Room->CurrentDifficultyParams.MinTrapCount, Room->CurrentDifficultyParams.MaxTrapCount, Room->SpawnedTraps.Num());
}

void ADungeonGameMode::OnPlayerReachedGoal(ARoomBase* Room)
{
	if (CurrentRoom == Room && Room->bIsFinalRoom) FinishRun(true);
}

void ADungeonGameMode::FinishRun(bool bWon)
{
	if (Result) return;
	Result = bWon ? 1 : -1;
	if (auto* PC = GetWorld()->GetFirstPlayerController()) PC->SetCinematicMode(true, false, false, true, true);
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]{
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
	}), 3.f, false);
}
