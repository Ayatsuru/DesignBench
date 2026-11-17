#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EDuelState.h"
#include "EDuelSide.h"
#include "DuelManager.generated.h"

class UEntityDefinition;
class UCombatStatsComponent;
class AEntitySandboxSpawner;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnDuelStateChangedSignature,
	EDuelState, PreviousState,
	EDuelState, NewState);

UCLASS()
class DESIGNBENCH_API ADuelManager : public AActor
{
	GENERATED_BODY()

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	EDuelState DuelState = EDuelState::None;
	bool bIsInitialized = false;
	UPROPERTY(Transient)
	TObjectPtr<AEntitySandboxSpawner> SpawnerA;
	UPROPERTY(Transient)
	TObjectPtr<AEntitySandboxSpawner> SpawnerB;
	UPROPERTY(Transient)
	TObjectPtr<AActor> CombatantA = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<AActor> CombatantB = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCombatStatsComponent> CombatStatsA = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCombatStatsComponent> CombatStatsB = nullptr;
	float TimerA = 0.0f;
	float TimerB = 0.0f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	float DuelTimer = 0.0f;
	float AttackIntervalA = 1.0f;
	float AttackIntervalB = 1.0f;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	float SimulationSpeed = 1.0f;
	EDuelState SetDuelState(EDuelState NewState);
	UFUNCTION()
	void OnAnyCombatantDied(AActor* DeadCombatant);
	void ResetTimers();

protected:
	virtual void BeginPlay() override;

public:	
	ADuelManager();
	virtual void Tick(float DeltaTime) override;
	bool Initialize();
	EDuelState GetDuelState() const;
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool InitializeCombatant(UEntityDefinition* Entity, EDuelSide DuelSide);
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool AreBothCombatantValid() const;
	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnDuelStateChangedSignature OnDuelStateChanged;
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool StartDuel();
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool SetSimulationSpeed(float NewSimulationSpeed);
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void PauseDuel();
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void UnpauseDuel();
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void StopDuel();
};
