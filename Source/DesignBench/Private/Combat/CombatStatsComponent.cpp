#include "Combat/CombatStatsComponent.h"
#include "Combat/CombatLog.h"



UCombatStatsComponent::UCombatStatsComponent()
{

}


void UCombatStatsComponent::BeginPlay()
{
	Super::BeginPlay();

}

bool UCombatStatsComponent::Init(const FCombatStats& EntityStats)
{
	if (bIsInitialized)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("CombatStatsComponent is already initialized"));
		return false;
	}
	if (!EntityStats.IsValid())
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Init cancelled - Invalid CombatStats"));
		return false;
	}

	OriginalCombatStats = EntityStats;
	RuntimeCombatStats = EntityStats;
	CurrentHealth = RuntimeCombatStats.MaxHealth;
	bIsDead = false;
	bIsInitialized = true;
	BroadcastHealthState();
	return true;
}

bool UCombatStatsComponent::SetMaxHealth(int32 MaxHealth)
{
	if(bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit MaxHealth while in combat"));
		return false;
	}
	if (!CombatStatsValidation::IsMaxHealthValid(MaxHealth))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized MaxHealth value"));
		return false;
	}
	int32 PreviousHealth = CurrentHealth;
	RuntimeCombatStats.MaxHealth = MaxHealth;
	CurrentHealth = MaxHealth;
	if (PreviousHealth != CurrentHealth)
	{
		BroadcastHealthState();
	}

	return true;
}

bool UCombatStatsComponent::SetAttackDamage(int32 AttackDamage)
{
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit AttackDamage while in combat"));
		return false;
	}
	if (!CombatStatsValidation::IsAttackDamageValid(AttackDamage))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized AttackDamage value"));
		return false;
	}
	RuntimeCombatStats.AttackDamage = AttackDamage;

	return true;
}

bool UCombatStatsComponent::SetAttackSpeed(float AttackSpeed)
{
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit AttackSpeed while in combat"));
		return false;
	}
	if (!CombatStatsValidation::IsAttackSpeedValid(AttackSpeed))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized AttackSpeed Value"));
		return false;
	}
	RuntimeCombatStats.AttackSpeed = AttackSpeed;

	return true;
}

bool UCombatStatsComponent::SetArmor(int32 Armor)
{
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit Armor while in combat"));
		return false;
	}
	if (!CombatStatsValidation::IsArmorValid(Armor))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized Armor value"));
		return false;
	}
	RuntimeCombatStats.Armor = Armor;

	return true;
}

int32 UCombatStatsComponent::GetMaxHealth() const
{
	return RuntimeCombatStats.MaxHealth;
}

int32 UCombatStatsComponent::GetAttackDamage() const
{
	return RuntimeCombatStats.AttackDamage;
}

float UCombatStatsComponent::GetAttackSpeed() const
{
	return RuntimeCombatStats.AttackSpeed;
}

int32 UCombatStatsComponent::GetArmor() const
{
	return RuntimeCombatStats.Armor;
}

int32 UCombatStatsComponent::GetCurrentHealth() const
{
	return CurrentHealth;
}

FCombatStats UCombatStatsComponent::GetRuntimeCombatStats() const
{
	return RuntimeCombatStats;
}

bool UCombatStatsComponent::IsCombatantAlive() const
{
	return !bIsDead;
}

bool UCombatStatsComponent::IsCombatantValid() const
{
	return bIsInitialized;
}

int32 UCombatStatsComponent::TakeDamage(int32 IncomingDamage)
{
	if (!bIsInitialized)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to damage a combatant before initialization"));
		return -1;
	}
	if(!bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to damage a combatant out of combat"));
		return -1;
	}
	if(bIsDead)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to damage a dead combatant"));
		return -1;
	}
	if(IncomingDamage <= 0)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Attempt to deal damage <= 0"));
		return -1;
	}
	const int32 PreviousHealth = CurrentHealth;
	const int32 DamageToDeal = FMath::Max(1, IncomingDamage - RuntimeCombatStats.Armor);
	CurrentHealth -= DamageToDeal;
	if (CurrentHealth <= 0)
	{
		CurrentHealth = 0;
		bIsDead = true;
	}

	BroadcastHealthState();

	if (bIsDead)
	{
		OnCombatantDied.Broadcast(GetOwner());
	}

	return CurrentHealth;
}

void UCombatStatsComponent::PostCombatReset()
{
	if (!bIsInitialized)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Attempt to PostCombatReset before initialization"));
		return;
	}
	ResetCombatantState();
}

void UCombatStatsComponent::ResetToDefault()
{
	if (!bIsInitialized)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Attempt to Reset to default before initialization"));
		return;
	}
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Attempt to Reset to default while in combat"));
		return;
	}
	RuntimeCombatStats = OriginalCombatStats;
	ResetCombatantState();
}

void UCombatStatsComponent::ResetCombatantState()
{
	const int32 PreviousHealth = CurrentHealth;
	CurrentHealth = RuntimeCombatStats.MaxHealth;
	bIsDead = false;
	if (CurrentHealth != PreviousHealth)
		BroadcastHealthState();
}

void UCombatStatsComponent::SetIsInCombat(bool bNewIsInCombat)
{
	bIsInCombat = bNewIsInCombat;
}

void UCombatStatsComponent::BroadcastHealthState()
{
	OnHealthChanged.Broadcast(
		CurrentHealth,
		RuntimeCombatStats.MaxHealth
	);
}

void UCombatStatsComponent::AcceptRuntimeStatsAsDefaults()
{
	OriginalCombatStats = RuntimeCombatStats;
}