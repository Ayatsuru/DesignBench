#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"
#include "Combat/CombatStats.h"

DECLARE_DELEGATE_RetVal_ThreeParams(
    bool, FApplyCombatStatsToSource,
    const FSoftObjectPath&,
    const FCombatStats&,
    FString&
);

class DESIGNBENCH_API FDesignBenchEditorBridge
{
public:
    static FApplyCombatStatsToSource OnApplyToSource;
};