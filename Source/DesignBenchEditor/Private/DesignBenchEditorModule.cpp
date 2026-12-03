#include "DesignBenchEditorModule.h"
#include "DesignBenchEditorBridge.h"
#include "Entities/EntityDefinition.h"
#include "Editor.h"
#include "ScopedTransaction.h"
#include "Subsystems/EditorAssetSubsystem.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_GAME_MODULE(FDesignBenchEditorModule, DesignBenchEditor);

namespace
{
    bool ApplyCombatStatsToSource(const FSoftObjectPath& AssetPath, const FCombatStats& NewStats, FString& OutMessage)
    {
        if (!NewStats.IsValid())
        {
            OutMessage = TEXT("Invalid combat stats");
            return false;
        }

        const FString PathString = AssetPath.ToString();

        // Path validation
        if (AssetPath.IsNull() || !PathString.StartsWith(TEXT("/Game/")) || PathString.Contains(TEXT("UEDPIE_")))
        {
            OutMessage = TEXT("Invalid source asset path");
            return false;
        }

        if (!GEditor)
        {
            OutMessage = TEXT("Unreal Editor is unavailable");
            return false;
        }

        UEditorAssetSubsystem* AssetSubsystem = GEditor->GetEditorSubsystem<UEditorAssetSubsystem>();
        if (!AssetSubsystem)
        {
            OutMessage = TEXT("Editor Asset Subsystem unavailable");
            return false;
        }

        // Asset Loading
        UEntityDefinition* SourceAsset = LoadObject<UEntityDefinition>(nullptr, *PathString);
        if (!IsValid(SourceAsset))
        {
            OutMessage = TEXT("Source EntityDefinition not found");
            return false;
        }

        // I establish the transaction here to ensure that the asset modification is undoable in the editor
        const FScopedTransaction Transaction(NSLOCTEXT("DesignBench", "ApplyCombatStats", "Apply Runtime Combat Stats"));
        SourceAsset->SetFlags(RF_Transactional);
        SourceAsset->Modify();
        SourceAsset->CombatStats = NewStats;
        SourceAsset->PostEditChange();
        SourceAsset->MarkPackageDirty();

        // Actual save
        const bool bSaved = AssetSubsystem->SaveLoadedAsset(SourceAsset, false);

        if (!bSaved)
        {
            OutMessage = TEXT("Asset modified in memory but save failed");
            return false;
        }

        OutMessage = TEXT("Source asset successfully saved");
        return true;
    }
}

void FDesignBenchEditorModule::StartupModule()
{
	FDesignBenchEditorBridge::OnApplyToSource.BindStatic(&ApplyCombatStatsToSource);
}

void FDesignBenchEditorModule::ShutdownModule()
{
	FDesignBenchEditorBridge::OnApplyToSource.Unbind();
}