#pragma once

#include "CoreMinimal.h"
#include "Math/UnrealMathUtility.h"
#include "CombatStats.generated.h"

namespace CombatStatsValidation
{
    constexpr int32 MinMaxHealth = 1;
    constexpr int32 MinAttackDamage = 0;
    constexpr float MinAttackSpeed = 0.01f;
    constexpr int32 MinArmor = 0;

    inline bool IsMaxHealthValid(int32 Value)
    {
        return Value >= MinMaxHealth;
    }
    inline bool IsAttackDamageValid(int32 Value)
    {
        return Value >= MinAttackDamage;
    }
    inline bool IsAttackSpeedValid(float Value)
    {
        return (FMath::IsFinite(Value) && Value >= MinAttackSpeed);
    }
    inline bool IsArmorValid(int32 Value)
    {
        return Value >= MinArmor;
    }
}

USTRUCT(BlueprintType)
struct FCombatStats
{
    GENERATED_BODY()

public:

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category ="Combat", meta = (ClampMin = "1", UIMin = "1"))
    int32 MaxHealth = 100;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0", UIMin = "0"))
    int32 AttackDamage = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0.05", UIMin = "0.05"))
    float AttackSpeed = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat", meta = (ClampMin = "0", UIMin = "0"))
    int32 Armor = 0;

    bool IsValid() const
    {
        return (CombatStatsValidation::IsMaxHealthValid(MaxHealth) && CombatStatsValidation::IsAttackDamageValid(AttackDamage) && CombatStatsValidation::IsAttackSpeedValid(AttackSpeed) && CombatStatsValidation::IsArmorValid(Armor));
    }
};