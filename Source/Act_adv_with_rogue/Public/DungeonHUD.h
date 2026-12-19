#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DungeonHUD.generated.h"

UCLASS()
class ADungeonHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
