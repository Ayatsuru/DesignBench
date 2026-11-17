#include "Misc/AutomationTest.h"
#include "Combat/CombatStatsComponent.h"
#include "Combat/CombatStats.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FCombatStatsValidationTest,
    "DesignBench.Combat.Stats.Validation",
    EAutomationTestFlags::EditorContext |
    EAutomationTestFlags::ProductFilter
)

bool FCombatStatsValidationTest::RunTest(
    const FString& Parameters)
{
    FCombatStats Stats;

    Stats.MaxHealth = 200;
    Stats.AttackDamage = 10;
    Stats.AttackSpeed = 1.0f;
    Stats.Armor = 10;
    TestTrue(TEXT("Stats should be valid"), Stats.IsValid());

    Stats.AttackSpeed = 0.0f;
    TestFalse(TEXT("AttackSpeed should be invalid"), Stats.IsValid());
    Stats.AttackSpeed = 0.01f;
    TestTrue(TEXT("AttackSpeed should be valid"), Stats.IsValid());
    Stats.AttackSpeed = 1.0f;
    
    Stats.MaxHealth = 0;
    TestFalse(TEXT("MaxHealth should be invalid"), Stats.IsValid());
    Stats.MaxHealth = 1;
    TestTrue(TEXT("MaxHealth should be valid"), Stats.IsValid());
    Stats.MaxHealth = 200;

    Stats.AttackDamage = -1;
    TestFalse(TEXT("AttackDamage should be invalid"), Stats.IsValid());
    Stats.AttackDamage = 0;
    TestTrue(TEXT("AttackDamage should be valid"), Stats.IsValid());
    Stats.AttackDamage = 10;

    Stats.Armor = -1;
    TestFalse(TEXT("Armor should be invalid"), Stats.IsValid());
    Stats.Armor = 0;
    TestTrue(TEXT("Armor should be valid"), Stats.IsValid());

    UCombatStatsComponent* CombatStats = NewObject<UCombatStatsComponent>();
    Stats.MaxHealth = 100;
    Stats.AttackDamage = 10;
    Stats.AttackSpeed = 1.0f;
    Stats.Armor = 3;
    CombatStats->Init(Stats);
    CombatStats->SetIsInCombat(true);
    CombatStats->TakeDamage(10);
    TestEqual(TEXT("Health after damage"), CombatStats->GetCurrentHealth(), 93);
    CombatStats->TakeDamage(2);
    TestEqual(TEXT("Attack < Armor -> 1 damage"), CombatStats->GetCurrentHealth(), 92);
    CombatStats->SetIsInCombat(false);
    TestEqual(TEXT("Out of combat damage error"), CombatStats->TakeDamage(1), -1);
    CombatStats->SetIsInCombat(true);
    CombatStats->TakeDamage(200);
    TestEqual(TEXT("Damage > Armor + Health -> 0 health"), CombatStats->GetCurrentHealth(), 0);
    TestEqual(TEXT("Death check"), CombatStats->IsCombatantAlive(), false);
    TestEqual(TEXT("Dead combattant damage error"), CombatStats->TakeDamage(1), -1);

    return true;
}

#endif