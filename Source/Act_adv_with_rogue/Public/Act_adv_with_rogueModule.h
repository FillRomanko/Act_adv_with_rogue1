#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FAct_adv_with_rogueModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};