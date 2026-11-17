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
	return true;
}

void UCombatStatsComponent::SetMaxHealth(int32 MaxHealth)
{
	if(bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit MaxHealth while in combat"));
		return;
	}
	if (!CombatStatsValidation::IsMaxHealthValid(MaxHealth))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized MaxHealth value"));
		return;
	}
	int32 PreviousHealth = CurrentHealth;
	RuntimeCombatStats.MaxHealth = MaxHealth;
	CurrentHealth = MaxHealth;
	if (PreviousHealth != CurrentHealth)
	{
		OnHealthChanged.Broadcast(PreviousHealth, CurrentHealth);
	}
}

void UCombatStatsComponent::SetAttackDamage(int32 AttackDamage)
{
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit AttackDamage while in combat"));
		return;
	}
	if (!CombatStatsValidation::IsAttackDamageValid(AttackDamage))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized AttackDamage value"));
		return;
	}
	RuntimeCombatStats.AttackDamage = AttackDamage;
}

void UCombatStatsComponent::SetAttackSpeed(float AttackSpeed)
{
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit AttackSpeed while in combat"));
		return;
	}
	if (!CombatStatsValidation::IsAttackSpeedValid(AttackSpeed))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized AttackSpeed Value"));
		return;
	}
	RuntimeCombatStats.AttackSpeed = AttackSpeed;
}

void UCombatStatsComponent::SetArmor(int32 Armor)
{
	if (bIsInCombat)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("Unauthorized attempt to edit Armor while in combat"));
		return;
	}
	if (!CombatStatsValidation::IsArmorValid(Armor))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Unauthorized Armor value"));
		return;
	}
	RuntimeCombatStats.Armor = Armor;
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

	OnHealthChanged.Broadcast(PreviousHealth, CurrentHealth);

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
		OnHealthChanged.Broadcast(PreviousHealth, CurrentHealth);
}

void UCombatStatsComponent::SetIsInCombat(bool bNewIsInCombat)
{
	bIsInCombat = bNewIsInCombat;
}

