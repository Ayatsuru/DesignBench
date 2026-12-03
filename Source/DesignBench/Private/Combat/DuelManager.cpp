
#include "Combat/DuelManager.h"
#include "Combat/CombatStatsComponent.h"
#include "Combat/CombatLog.h"
#include "Entities/EntityDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Combat/CombatantPresentationInterface.h"
#include "DesignBenchEditorBridge.h"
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

	if (DuelState != EDuelState::Running)
	{
		return;
	}

	const double ScaledDelta = static_cast<double>(DeltaTime) * static_cast<double>(SimulationSpeed);

	const double FrameEndTime = DuelTimer + ScaledDelta;

	constexpr double SimultaneousTolerance = 0.000001;

	while (DuelState == EDuelState::Running)
	{
		if (!CombatStatsA->IsCombatantAlive() || !CombatStatsB->IsCombatantAlive())
		{
			break;
		}

		const bool bSimultaneous = FMath::IsNearlyEqual(NextAttackTimeA, NextAttackTimeB, SimultaneousTolerance);

		const double EventTime = bSimultaneous ? FMath::Max(NextAttackTimeA, NextAttackTimeB) : FMath::Min(NextAttackTimeA, NextAttackTimeB);

		// No more attacks scheduled within this frame
		if (EventTime > FrameEndTime)
		{
			break;
		}

		DuelTimer = EventTime;

		if (bSimultaneous)
		{
			// Both A and B attack simultaneously
			const int DamageA = CombatStatsA->GetAttackDamage();
			const int DamageB = CombatStatsB->GetAttackDamage();

			++AttackCountA;
			++AttackCountB;

			NextAttackTimeA = (static_cast<double>(AttackCountA) + 1.0) * AttackIntervalA;
			NextAttackTimeB = (static_cast<double>(AttackCountB) + 1.0) * AttackIntervalB;

			// Prevent death delegates from ending the duel between the two simultaneous attacks
			bResolvingSimultaneousAttacks = true;
			ICombatantPresentationInterface::Execute_AnimateAttack(CombatantA,CombatantB);
			ICombatantPresentationInterface::Execute_AnimateAttack(CombatantB, CombatantA);
			CombatStatsB->TakeDamage(DamageA);
			CombatStatsA->TakeDamage(DamageB);

			bResolvingSimultaneousAttacks = false;

			if (!CombatStatsA->IsCombatantAlive() || !CombatStatsB->IsCombatantAlive())
			{
				SetDuelState(EDuelState::Finished);
			}
		}
		else if (NextAttackTimeA < NextAttackTimeB)
		{
			// A Attacks
			++AttackCountA;

			NextAttackTimeA = (static_cast<double>(AttackCountA) + 1.0) * AttackIntervalA;

			ICombatantPresentationInterface::Execute_AnimateAttack(CombatantA, CombatantB);
			CombatStatsB->TakeDamage(CombatStatsA->GetAttackDamage());
		}
		else
		{
			// B Attacks
			++AttackCountB;

			NextAttackTimeB = (static_cast<double>(AttackCountB) + 1.0) * AttackIntervalB;

			ICombatantPresentationInterface::Execute_AnimateAttack(CombatantB, CombatantA);
			CombatStatsA->TakeDamage(CombatStatsB->GetAttackDamage());
		}
	}

	// If the duel keeps going, sets Dueltimer to the end of the frame
	if (DuelState == EDuelState::Running)
	{
		DuelTimer = FrameEndTime;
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
	(DuelSide == EDuelSide::A ? SourceEntityA : SourceEntityB) = Entity;
	

	if (CombatantActor->GetClass()->ImplementsInterface(UCombatantPresentationInterface::StaticClass()))
	{
		ICombatantPresentationInterface::Execute_SetDuelSide(CombatantActor, DuelSide);
	}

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

	if(NewState == EDuelState::Finished)
	{
		Winner = DetermineWinner();
		if (Winner == EDuelSide::A)
		{
			UE_LOG(LogDesignBenchCombat, Display, TEXT("%s wins!"), *CombatantA->GetName());
		}
		else if (Winner == EDuelSide::B)
		{
			UE_LOG(LogDesignBenchCombat, Display, TEXT("%s wins!"), *CombatantB->GetName());
		}
		else
		{
			UE_LOG(LogDesignBenchCombat, Display, TEXT("Draw!"));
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
	UE_LOG(LogDesignBenchCombat, Verbose, TEXT("%s died!"), *DeadCombatant->GetName());
	// I voluntarily prevent the DuelState change before the second attack
	if (bResolvingSimultaneousAttacks)
	{
		return;
	}
	SetDuelState(EDuelState::Finished); // This shall interrupt attacks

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
	ICombatantPresentationInterface::Execute_ResetAnimations(CombatantA);
	ICombatantPresentationInterface::Execute_ResetAnimations(CombatantB);
	ResetTimers();
	SetDuelState(EDuelState::Running);
	return true;
}

void ADuelManager::ResetTimers()
{
	DuelTimer = 0.0;

	AttackCountA = 0;
	AttackCountB = 0;

	AttackIntervalA = 1.0 / static_cast<double>(CombatStatsA->GetAttackSpeed());
	AttackIntervalB = 1.0 / static_cast<double>(CombatStatsB->GetAttackSpeed());

	NextAttackTimeA = AttackIntervalA;
	NextAttackTimeB = AttackIntervalB;

	if (IsValid(CombatantA) && CombatantA->GetClass()->ImplementsInterface(UCombatantPresentationInterface::StaticClass()))
	{
		ICombatantPresentationInterface::Execute_SetAnimationSpeed(CombatantA, SimulationSpeed);
	}
	if (IsValid(CombatantB) && CombatantB->GetClass()->ImplementsInterface(UCombatantPresentationInterface::StaticClass()))
	{
		ICombatantPresentationInterface::Execute_SetAnimationSpeed(CombatantB, SimulationSpeed);
	}

	bResolvingSimultaneousAttacks = false;
}

bool ADuelManager::SetSimulationSpeed(float NewSimulationSpeed)
{
	if (!FMath::IsNearlyEqual(NewSimulationSpeed, 0.5f) && !FMath::IsNearlyEqual(NewSimulationSpeed, 1.0f) && !FMath::IsNearlyEqual(NewSimulationSpeed, 2.0f) && !FMath::IsNearlyEqual(NewSimulationSpeed, 4.0f))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Invalid float passed to SetSimulationSpeed"));
		return false;
	}
	SimulationSpeed = NewSimulationSpeed;
	if (IsValid(CombatantA) && CombatantA->GetClass()->ImplementsInterface(UCombatantPresentationInterface::StaticClass()))
	{
		ICombatantPresentationInterface::Execute_SetAnimationSpeed(CombatantA, SimulationSpeed);
	}
	if (IsValid(CombatantB) && CombatantB->GetClass()->ImplementsInterface(UCombatantPresentationInterface::StaticClass()))
	{
		ICombatantPresentationInterface::Execute_SetAnimationSpeed(CombatantB, SimulationSpeed);
	}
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
	ICombatantPresentationInterface::Execute_ResetAnimations(CombatantA);
	ICombatantPresentationInterface::Execute_ResetAnimations(CombatantB);
	// No need for ResetTimers() as StartDuel handles it.

}

AActor* ADuelManager::GetCombatant(EDuelSide DuelSide)
{
	return ((DuelSide == EDuelSide::A) ? CombatantA : CombatantB);
}

EDuelSide ADuelManager::DetermineWinner() const
{
	if (!IsValid(CombatStatsA) || !IsValid(CombatStatsB))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("Cannot determine winner - Invalid CombatStatsComponents"));
		return EDuelSide::None;
	}
	if (CombatStatsA->IsCombatantAlive() && !CombatStatsB->IsCombatantAlive())
	{
		return EDuelSide::A;
	}
	else if (!CombatStatsA->IsCombatantAlive() && CombatStatsB->IsCombatantAlive())
	{
		return EDuelSide::B;
	}
	else if (!CombatStatsA->IsCombatantAlive() && !CombatStatsB->IsCombatantAlive())
	{
		return EDuelSide::None; // Draw
	}
	else
	{
		return EDuelSide::None; // Duel is still running
	}
}

EDuelSide ADuelManager::GetWinner() const
{
	return Winner;
}

UEntityDefinition* ADuelManager::GetCombatantEntity(EDuelSide DuelSide)
{
	if(DuelSide == EDuelSide::None)
	{
		return nullptr;
	}
	if(DuelSide == EDuelSide::A && !IsValid(SourceEntityA))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("GetCombatantEntity called for DuelSide A but SourceEntityA is invalid"));
		return nullptr;
	}
	if (DuelSide == EDuelSide::B && !IsValid(SourceEntityB))
	{
		UE_LOG(LogDesignBenchCombat, Warning, TEXT("GetCombatantEntity called for DuelSide B but SourceEntityB is invalid"));
		return nullptr;
	}

	return ((DuelSide == EDuelSide::A) ? SourceEntityA : SourceEntityB);
}

bool ADuelManager::ApplyRuntimeStatsToSource(EDuelSide Side, FString& OutMessage)
{

	if (DuelState != EDuelState::Ready && DuelState != EDuelState::Finished)
	{
		OutMessage = TEXT("Cannot apply stats during a duel");
		return false;
	}

	// I must ensure current play mode is PIE
	if (!GetWorld() || GetWorld()->WorldType != EWorldType::PIE)
	{
		OutMessage = TEXT("Apply to Source requires PIE");
		return false;
	}

	UCombatStatsComponent* Stats = nullptr;
	UEntityDefinition* Source = nullptr;

	if (Side == EDuelSide::A)
	{
		Stats = CombatStatsA;
		Source = SourceEntityA;
	}
	else if (Side == EDuelSide::B)
	{
		Stats = CombatStatsB;
		Source = SourceEntityB;
	}

	if (!IsValid(Stats) || !Stats->IsCombatantValid())
	{
		OutMessage = TEXT("Invalid Stats");
		return false;
	}

	if(!IsValid(Source))
	{
		OutMessage = TEXT("Invalid Source");
		return false;
	}

	const FCombatStats NewStats = Stats->GetRuntimeCombatStats();

	if (!NewStats.IsValid())
	{
		OutMessage = TEXT("Invalid runtime stats");
		return false;
	}

	if (!FDesignBenchEditorBridge::OnApplyToSource.IsBound())
	{
		OutMessage = TEXT("Editor saving is unavailable, the delegate is not bound");
		return false;
	}

	const FSoftObjectPath AssetPath(Source->GetPathName());

	const bool bSaved = FDesignBenchEditorBridge::OnApplyToSource.Execute(AssetPath, NewStats, OutMessage);

	if (bSaved)
	{
		Stats->AcceptRuntimeStatsAsDefaults();
	}

	return bSaved;
}