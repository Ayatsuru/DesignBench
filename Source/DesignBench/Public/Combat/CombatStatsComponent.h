// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Combat/CombatStats.h"
#include "Components/ActorComponent.h"
#include "CombatStatsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnHealthChangedSignature,
	int32, NewCurrentHealth,
	int32, NewMaxHealth
);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(
	FOnCombatantDiedSignature,
	AActor*, DeadCombatant
);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class DESIGNBENCH_API UCombatStatsComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UCombatStatsComponent();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	FCombatStats RuntimeCombatStats;
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	int32 CurrentHealth = 0;
	FCombatStats OriginalCombatStats;
	bool bIsDead = false;
	bool bIsInCombat = false;
	bool bIsInitialized = false;
	int32 MinimumMaxHealth = 1;
	int32 MinimumMaxSpeed = 0.01;
	void ResetCombatantState();
	void BroadcastHealthState();
	


public:
	UFUNCTION(BlueprintCallable, Category = "Combat", meta = (Tooltip = "Must be called once."))
	bool Init(const FCombatStats& EntityStats);
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool SetMaxHealth(int32 MaxHealth);
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool SetAttackDamage(int32 AttackDamage);
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool SetAttackSpeed(float AttackSpeed);
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool SetArmor(int32 Armor);
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetMaxHealth() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetAttackDamage() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetAttackSpeed() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetArmor() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetCurrentHealth() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	FCombatStats GetRuntimeCombatStats() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsCombatantAlive() const;
	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsCombatantValid() const;
	UFUNCTION(BlueprintCallable, Category = "Combat", meta = (Tooltip = "Returns the remaining hp"))
	int32 TakeDamage(int32 IncomingDamage);
	UFUNCTION(BlueprintCallable, Category = "Combat", meta = (Tooltip = "Updates variables to get ready for another combat"))
	void PostCombatReset();
	UFUNCTION(BlueprintCallable, Category = "Combat", meta = (Tooltip = "Resets variables back to editor values"))
	void ResetToDefault();
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnHealthChangedSignature OnHealthChanged;
	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnCombatantDiedSignature OnCombatantDied;
	void SetIsInCombat(bool bNewIsInCombat);

	void AcceptRuntimeStatsAsDefaults();
};
