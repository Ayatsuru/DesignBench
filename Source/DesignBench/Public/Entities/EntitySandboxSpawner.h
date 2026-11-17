#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Combat/EDuelSide.h"
#include "EntitySandboxSpawner.generated.h"

UCLASS()
class DESIGNBENCH_API AEntitySandboxSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	AEntitySandboxSpawner();

	UFUNCTION(BlueprintCallable, Category = "DesignBench|Sandbox")
	AActor* SpawnEntity(UEntityDefinition* EntityDefinition, bool bDeferReplacement = false);
	bool FinalizeSpawn(bool bAcceptSpawn);
	UFUNCTION(BlueprintCallable, Category = "DesignBench|Sandbox")
	void SnapCurrentActorToGround();
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "DesignBench|Sandbox")
	EDuelSide DuelSide;

private:
	TObjectPtr<AActor> CurrentSpawnedActor = nullptr;
	TObjectPtr<AActor> PendingSpawnedActor = nullptr;
	UEntityDefinition* CurrentSpawnedEnitityDefinition;
	void SnapActorToGround();
};
