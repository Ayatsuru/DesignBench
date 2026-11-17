
#include "Combat/DuelManager.h"
#include "Combat/CombatStatsComponent.h"
#include "Combat/CombatLog.h"
#include "Entities/EntityDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Entities/EntitySandboxSpawner.h"


ADuelManager::ADuelManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

bool ADuelManager::Initialize()
{
	UWorld* World = GetWorld();

	if (!World)
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("DuelManager has no valid World."));
		return false;
	}

	TArray<AActor*> Spawners;
	UGameplayStatics::GetAllActorsOfClass(World, AEntitySandboxSpawner::StaticClass(), Spawners);

	if (Spawners.Num() != 2)
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("DuelManager cannot initalize - There must be exactly two spawners"));
		return false;
	}

	AEntitySandboxSpawner* Spawner1 = Cast<AEntitySandboxSpawner>(Spawners[0]);
	AEntitySandboxSpawner* Spawner2 = Cast<AEntitySandboxSpawner>(Spawners[1]);

	if (Spawner1->DuelSide == Spawner2->DuelSide || Spawner1->DuelSide == EDuelSide::None || Spawner2->DuelSide == EDuelSide::None)
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("DuelManager cannot initalize - Spawners must have different DuelSide"));
		return false;
	}

	SpawnerA = ((Spawner1->DuelSide == EDuelSide::A) ? Spawner1 : Spawner2);
	SpawnerB = ((Spawner1->DuelSide == EDuelSide::B) ? Spawner1 : Spawner2);

	bIsInitialized = true;

	return true;
}

void ADuelManager::BeginPlay()
{
	Super::BeginPlay();
	if (!Initialize())
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("DuelManager initialization failed."));
	}
	UE_LOG(LogDesignBenchCombat, Display, TEXT("DuelManager Initialized"));
}

void ADuelManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (DuelState == EDuelState::Running)
	{
		float delta = DeltaTime * SimulationSpeed;
		TimerA += delta;
		TimerB += delta;
		DuelTimer += delta;

		while (TimerA >= AttackIntervalA || TimerB >= AttackIntervalB)
		{
			if (!CombatStatsA->IsCombatantAlive() || !CombatStatsB->IsCombatantAlive())
			{
				break;
			}
			// Protects from a pause/stop/finished during the while
			if (DuelState != EDuelState::Running)
			{
				break;
			}

			if ((AttackIntervalA - TimerA)  <= (AttackIntervalB - TimerB))
			{
				CombatStatsB->TakeDamage(CombatStatsA->GetAttackDamage());
				// Calls Animate attack with the future BlueprintInterface
				TimerA -= AttackIntervalA;
				UE_LOG(LogDesignBenchCombat, Verbose, TEXT("%s : %d/%d HP"), *CombatantB->GetName(), CombatStatsB->GetCurrentHealth(), CombatStatsB->GetMaxHealth());
			}
			else
			{
				CombatStatsA->TakeDamage(CombatStatsB->GetAttackDamage());
				// Calls Animate attack with the future BlueprintInterface
				TimerB -= AttackIntervalB;
				UE_LOG(LogDesignBenchCombat, Verbose, TEXT("%s : %d/%d HP"), *CombatantA->GetName(), CombatStatsA->GetCurrentHealth(), CombatStatsA->GetMaxHealth());
			}
		}
	}
}

EDuelState ADuelManager::GetDuelState() const
{
	return DuelState;
}
bool ADuelManager::InitializeCombatant(UEntityDefinition* Entity, EDuelSide DuelSide)
{
	if (!bIsInitialized)
	{
		UE_LOG(LogDesignBenchCombat, Display, TEXT("DuelManager not initialized"));
		return false;
	}
	if (DuelState == EDuelState::Running || DuelState == EDuelState::Paused)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Combatant Initalization impossible during combat"));
		return false;
	}
	if (!IsValid(Entity))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Combatant Initalization impossible - Invalid EntityDefinition"));
		return false;
	}
	if (!Entity->CombatStats.IsValid())
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Combatant Initalization impossible - Invalid combat statistics"));
		return false;
	}
	if (DuelSide == EDuelSide::None)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Combatant Initalization impossible - invalid duel side"));
		return false;
	}

	AEntitySandboxSpawner* spawner = (DuelSide == EDuelSide::A ? SpawnerA : SpawnerB);

	AActor* CombatantActor = spawner->SpawnEntity(Entity, true);

	if (!IsValid(CombatantActor))
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("Combatant spawn failure"));
		return false;
	}

	UCombatStatsComponent* CombatStats = CombatantActor->FindComponentByClass<UCombatStatsComponent>();

	if (!IsValid(CombatStats))
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("Invalid CombatStats for spawned combatant"));
		spawner->FinalizeSpawn(false);
		return false;
	}
	if (!CombatStats->Init(Entity->CombatStats))
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("Spawned combatant init failure"));
		spawner->FinalizeSpawn(false);
		return false;
	}


	AActor* PreviousCombatant = (DuelSide == EDuelSide::A ? CombatantA : CombatantB);
	if (IsValid(PreviousCombatant))
	{
		UCombatStatsComponent* PreviousCombatStats = PreviousCombatant->FindComponentByClass<UCombatStatsComponent>();

		if (IsValid(PreviousCombatStats))
		{
			PreviousCombatStats->OnCombatantDied.RemoveDynamic(this, &ADuelManager::OnAnyCombatantDied);
		}
	}

	// We validate the spawn here
	if (!spawner->FinalizeSpawn(true))
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("FinalizeSpawn failure"));
		return false;
	}
	
	CombatStats->OnCombatantDied.AddDynamic(this, &ADuelManager::OnAnyCombatantDied);
	
	(DuelSide == EDuelSide::A ? CombatStatsA : CombatStatsB) = CombatStats;
	(DuelSide == EDuelSide::A ? CombatantA : CombatantB) = CombatantActor;

	if (DuelState != EDuelState::Ready && AreBothCombatantValid())
	{
		SetDuelState(EDuelState::Ready);
	}

	return true;
}

bool ADuelManager::AreBothCombatantValid() const
{
	if (!IsValid(CombatantA) || !IsValid(CombatantB))
	{
		return false;
	}
	if (!IsValid(CombatStatsA) || !IsValid(CombatStatsB))
	{
		return false;
	}
	if (CombatStatsA->GetOwner() != CombatantA || CombatStatsB->GetOwner() != CombatantB)
	{
		return false;
	}

	return CombatStatsA->IsCombatantValid() && CombatStatsB->IsCombatantValid();
}

EDuelState ADuelManager::SetDuelState(EDuelState NewState)
{
	if (DuelState == NewState)
	{
		UE_LOG(LogDesignBenchCombat, Verbose, TEXT("Attempt to set duel state to its current state"));
		return DuelState;
	}
	EDuelState PreviousState = DuelState;
	DuelState = NewState;
	if ((PreviousState == EDuelState::Finished || PreviousState == EDuelState::Ready) && NewState == EDuelState::Running)
	{
		if (IsValid(CombatantA) && IsValid(CombatStatsA))
		{
			CombatStatsA->SetIsInCombat(true);
		}

		if (IsValid(CombatantB) && IsValid(CombatStatsB))
		{
			CombatStatsB->SetIsInCombat(true);
		}
	}

	if ((PreviousState == EDuelState::Running || PreviousState == EDuelState::Paused) && (NewState != EDuelState::Running && NewState != EDuelState::Paused))
	{
		if (IsValid(CombatantA) && IsValid(CombatStatsA))
		{
			CombatStatsA->SetIsInCombat(false);
		}

		if (IsValid(CombatantB) && IsValid(CombatStatsB))
		{
			CombatStatsB->SetIsInCombat(false);
		}

	}

	OnDuelStateChanged.Broadcast(PreviousState, NewState);
	UE_LOG(LogDesignBenchCombat, Verbose, TEXT("New Duel State: %s"), *UEnum::GetValueAsString(NewState));
	return NewState;
}

void ADuelManager::OnAnyCombatantDied(AActor* DeadCombatant)
{
	if (DuelState != EDuelState::Running)
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("A Combatant died out of combat"));
		return;
	}
	UE_LOG(LogDesignBenchCombat, Verbose, TEXT("% s died!"), *DeadCombatant->GetName());
	SetDuelState(EDuelState::Finished); // This shall interrupt attacks
	// When we have a visual interface, we probably send it the duelstats right now

	return;
}

bool ADuelManager::StartDuel()
{
	if (!bIsInitialized)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("DuelManager must be initialized in order to start a duel"));
		return false;
	}
	if (DuelState != EDuelState::Ready && DuelState != EDuelState::Finished)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("DuelState must be Ready or Finished in order to start a duel"));
		return false;
	}
	if (!IsValid(CombatantA) || !IsValid(CombatantB))
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("Invalid combatants! Cannot start duel!"));
		return false;
	}

	if (!IsValid(CombatStatsA) || !IsValid(CombatStatsB))
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("Invalid CombatStatsComponents! Cannot start duel!"));
		return false;
	}
	if (!CombatStatsA->IsCombatantValid() || !CombatStatsB->IsCombatantValid())
	{
		UE_LOG(LogDesignBenchCombat, Error, TEXT("Invalid CombatStatsComponents! Cannot start duel!"));
		return false;
	}
	CombatStatsA->PostCombatReset();
	CombatStatsB->PostCombatReset();
	ResetTimers();
	SetDuelState(EDuelState::Running);
	return true;
}

void ADuelManager::ResetTimers()
{
	DuelTimer = 0.0f;
	TimerA = 0.0f;
	TimerB = 0.0f;

	AttackIntervalA = 1.0f / CombatStatsA->GetAttackSpeed();
	AttackIntervalB = 1.0f / CombatStatsB->GetAttackSpeed();
}

bool ADuelManager::SetSimulationSpeed(float NewSimulationSpeed)
{
	if (!FMath::IsNearlyEqual(NewSimulationSpeed, 0.5f) && !FMath::IsNearlyEqual(NewSimulationSpeed, 1.0f) && !FMath::IsNearlyEqual(NewSimulationSpeed, 2.0f) && !FMath::IsNearlyEqual(NewSimulationSpeed, 4.0f))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Invalid float passed to SetSimulationSpeed"));
		return false;
	}
	SimulationSpeed = NewSimulationSpeed;
	return true;
}

void ADuelManager::PauseDuel()
{
	if (DuelState != EDuelState::Running)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Cannot pause out of combat"));
		return;
	}
	SetDuelState(EDuelState::Paused);
}

void ADuelManager::UnpauseDuel()
{
	if (DuelState != EDuelState::Paused)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Cannot Unpause out of Pause"));
		return;
	}
	SetDuelState(EDuelState::Running);
}

void ADuelManager::StopDuel()
{
	if (DuelState != EDuelState::Paused && DuelState != EDuelState::Running)
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Attempt to Stop Duel while out of combat state"));
		return;
	}
	SetDuelState(EDuelState::Ready);

	// Paused and Running States guarantee both Combatants and their CombatStats are operational
	CombatStatsA->PostCombatReset();
	CombatStatsB->PostCombatReset();
	// No need for ResetTimers() as StartDuel handles it.

}