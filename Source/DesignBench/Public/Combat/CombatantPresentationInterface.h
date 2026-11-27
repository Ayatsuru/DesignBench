#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EDuelSide.h"
#include "CombatantPresentationInterface.generated.h"


UINTERFACE(Blueprintable)
class UCombatantPresentationInterface : public UInterface
{
    GENERATED_BODY()
};

class DESIGNBENCH_API ICombatantPresentationInterface
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Combat")
    void SetDuelSide(EDuelSide Side);
};