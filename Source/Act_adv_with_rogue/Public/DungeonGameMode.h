#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/DataTable.h"
#include "RoomData.h"
#include "DungeonGameMode.generated.h"

class ARoomBase;
class APlayerCharacter;

UCLASS()
class ACT_ADV_WITH_ROGUE_API ADungeonGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADungeonGameMode();

	virtual void BeginPlay() override;

	// Room Generation
	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void StartNewRun();

	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void OnRoomCompleted(ARoomBase* CompletedRoom, bool bTookHardPath);

	UFUNCTION(BlueprintCallable, Category = "Dungeon")
	void OnPlayerReachedGoal(ARoomBase* Room);

	// Data Tables
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data Tables")
	UDataTable* RoomGenerationParamsTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data Tables")
	UDataTable* DifficultyParamsTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data Tables")
	UDataTable* TrapDataTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data Tables")
	UDataTable* BuffDataTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Data Tables")
	UDataTable* DebuffDataTable;

	// Room Classes
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rooms")
	TSubclassOf<ARoomBase> RoomClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rooms")
	TSubclassOf<ARoomBase> FinalRoomClass;

	UPROPERTY()
	int32 TotalRoomsToGenerate = 8;

	UPROPERTY()
	int32 CurrentRoomIndex = 0;

	UPROPERTY()
	ARoomBase* CurrentRoom = nullptr;

	void FinishRun(bool bWon);
	int32 Result = 0;
protected:
	int32 HardChoices = 0;
	void EnterRoom(ERoomDifficulty Difficulty);
	void LoadDataTableParams();
public:
	FRoomGenerationParams GetGenerationParams() const;
	FDifficultyParams GetDifficultyParams(ERoomDifficulty Difficulty) const;

};
