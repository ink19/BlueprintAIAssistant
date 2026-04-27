// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"
#include "Modules/ModuleManager.h"

class FUICommandList;
class FToolBarBuilder;
class FMenuBuilder;
class FExtender;
class FSpawnTabArgs;
class SDockTab;

DECLARE_LOG_CATEGORY_EXTERN(LogBlueprintAIAssistant, Log, All);

class FBlueprintAIAssistantEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();

	void OnOpenChatWindowCommand();
	TSharedRef<SDockTab> SpawnChatTab(const FSpawnTabArgs& Args);

	/** Adds "Send to AI" entry on Blueprint asset right-click menus. */
	TSharedRef<FExtender> ExtendContentBrowserAssetMenu(const TArray<struct FAssetData>& Assets);
	void OnSendBlueprintToAI(TArray<struct FAssetData> Assets);

	TSharedPtr<FUICommandList> CommandList;
	FDelegateHandle ContentBrowserMenuExtenderHandle;
};
