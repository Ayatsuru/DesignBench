#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DuelManager.generated.h"

UCLASS()
class DESIGNBENCH_API ADuelManager : public AActor
{
	GENERATED_BODY()
	
public:	
	ADuelManager();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void Tick(float DeltaTime) override;

};
