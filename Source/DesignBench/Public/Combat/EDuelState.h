#pragma once

#include "CoreMinimal.h"
#include "EDuelState.generated.h"

UENUM(BlueprintType)
enum class EDuelState : uint8
{
	None,
	Ready,
	Running,
	Paused,
	Finished
};