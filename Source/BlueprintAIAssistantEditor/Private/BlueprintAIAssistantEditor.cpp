// Copyright (c) 2026, Blueprint AI Assistant.

#include "BlueprintAIAssistantEditor.h"
#include "BlueprintAIAssistantCommands.h"
#include "BlueprintAIAssistantStyle.h"
#include "BlueprintAIAssistantSettings.h"
#include "SAIChatWindow.h"

#include "Engine/Blueprint.h"
#include "AssetRegistry/AssetData.h"
#include "ContentBrowserModule.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/MultiBox/MultiBoxExtender.h"
#include "Framework/Docking/TabManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "FBlueprintAIAssistantModule"

DEFINE_LOG_CATEGORY(LogBlueprintAIAssistant);

static const FName BlueprintAIChatTabName(TEXT("BlueprintAIAssistantChat"));

void FBlueprintAIAssistantEditorModule::StartupModule()
{
	FBlueprintAIAssistantStyle::Initialize();
	FBlueprintAIAssistantStyle::ReloadTextures();
	FBlueprintAIAssistantCommands::Register();

	CommandList = MakeShared<FUICommandList>();
	CommandList->MapAction(
		FBlueprintAIAssistantCommands::Get().OpenChatWindow,
		FExecuteAction::CreateRaw(this, &FBlueprintAIAssistantEditorModule::OnOpenChatWindowCommand),
		FCanExecuteAction());

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FBlueprintAIAssistantEditorModule::RegisterMenus));

	// Register a global tab spawner so users can also dock the chat window.
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		BlueprintAIChatTabName,
		FOnSpawnTab::CreateRaw(this, &FBlueprintAIAssistantEditorModule::SpawnChatTab))
		.SetDisplayName(LOCTEXT("ChatTabTitle", "Blueprint AI Assistant"))
		.SetTooltipText(LOCTEXT("ChatTabTooltip", "Open the Blueprint AI Assistant chat window."))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory())
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Blueprint"));

	// Add "Send to AI" on Blueprint asset right-click in Content Browser.
	if (FContentBrowserModule* CB = FModuleManager::GetModulePtr<FContentBrowserModule>("ContentBrowser"))
	{
		TArray<FContentBrowserMenuExtender_SelectedAssets>& Extenders =
			CB->GetAllAssetViewContextMenuExtenders();

		Extenders.Add(FContentBrowserMenuExtender_SelectedAssets::CreateRaw(
			this, &FBlueprintAIAssistantEditorModule::ExtendContentBrowserAssetMenu));
		ContentBrowserMenuExtenderHandle = Extenders.Last().GetHandle();
	}
}

void FBlueprintAIAssistantEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (FGlobalTabmanager::Get()->HasTabSpawner(BlueprintAIChatTabName))
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BlueprintAIChatTabName);
	}

	if (FContentBrowserModule* CB = FModuleManager::GetModulePtr<FContentBrowserModule>("ContentBrowser"))
	{
		TArray<FContentBrowserMenuExtender_SelectedAssets>& Extenders =
			CB->GetAllAssetViewContextMenuExtenders();
		Extenders.RemoveAll([this](const FContentBrowserMenuExtender_SelectedAssets& E)
		{
			return E.GetHandle() == ContentBrowserMenuExtenderHandle;
		});
	}

	FBlueprintAIAssistantCommands::Unregister();
	FBlueprintAIAssistantStyle::Shutdown();
}

void FBlueprintAIAssistantEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	// Add a menu entry to the main "Tools" menu.
	if (UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools"))
	{
		FToolMenuSection& Section = ToolsMenu->FindOrAddSection("BlueprintAIAssistant");
		Section.Label = LOCTEXT("BlueprintAIAssistantSection", "Blueprint AI Assistant");
		Section.AddMenuEntryWithCommandList(
			FBlueprintAIAssistantCommands::Get().OpenChatWindow,
			CommandList);
	}

	// Add a toolbar button as well.
	if (UToolMenu* ToolBar = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar"))
	{
		FToolMenuSection& Section = ToolBar->FindOrAddSection("BlueprintAIAssistant");
		FToolMenuEntry Entry = FToolMenuEntry::InitToolBarButton(
			FBlueprintAIAssistantCommands::Get().OpenChatWindow);
		Entry.SetCommandList(CommandList);
		Section.AddEntry(Entry);
	}
}

void FBlueprintAIAssistantEditorModule::OnOpenChatWindowCommand()
{
	FGlobalTabmanager::Get()->TryInvokeTab(BlueprintAIChatTabName);
}

TSharedRef<SDockTab> FBlueprintAIAssistantEditorModule::SpawnChatTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		.Label(LOCTEXT("ChatTabLabel", "Blueprint AI Assistant"))
		[
			SNew(SAIChatWindow)
		];
}

TSharedRef<FExtender> FBlueprintAIAssistantEditorModule::ExtendContentBrowserAssetMenu(const TArray<FAssetData>& Assets)
{
	TSharedRef<FExtender> Extender = MakeShared<FExtender>();

	bool bHasBlueprint = false;
	for (const FAssetData& Asset : Assets)
	{
		if (Asset.GetClass() && Asset.GetClass()->IsChildOf(UBlueprint::StaticClass()))
		{
			bHasBlueprint = true;
			break;
		}
	}
	if (!bHasBlueprint) return Extender;

	Extender->AddMenuExtension(
		"GetAssetActions",
		EExtensionHook::After,
		nullptr,
		FMenuExtensionDelegate::CreateLambda([this, Assets](FMenuBuilder& MenuBuilder)
		{
			MenuBuilder.AddMenuEntry(
				LOCTEXT("SendToAI", "Send to Blueprint AI Assistant"),
				LOCTEXT("SendToAITip", "Serialize this Blueprint and open the AI chat window with it."),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Blueprint"),
				FUIAction(FExecuteAction::CreateRaw(
					this,
					&FBlueprintAIAssistantEditorModule::OnSendBlueprintToAI,
					Assets)));
		}));

	return Extender;
}

void FBlueprintAIAssistantEditorModule::OnSendBlueprintToAI(TArray<FAssetData> Assets)
{
	TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->TryInvokeTab(BlueprintAIChatTabName);
	if (!Tab.IsValid()) return;

	TSharedRef<SWidget> Content = Tab->GetContent();
	TSharedRef<SAIChatWindow> ChatWindow = StaticCastSharedRef<SAIChatWindow>(Content);

	for (const FAssetData& Asset : Assets)
	{
		if (UBlueprint* BP = Cast<UBlueprint>(Asset.GetAsset()))
		{
			ChatWindow->ImportBlueprint(BP);
		}
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FBlueprintAIAssistantEditorModule, BlueprintAIAssistantEditor)
