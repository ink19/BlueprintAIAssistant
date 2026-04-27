// Copyright (c) 2026, Blueprint AI Assistant.

#include "BlueprintAIAssistantStyle.h"

#include "Styling/SlateStyleRegistry.h"
#include "Styling/SlateStyle.h"
#include "Interfaces/IPluginManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"

TSharedPtr<FSlateStyleSet> FBlueprintAIAssistantStyle::StyleInstance = nullptr;

void FBlueprintAIAssistantStyle::Initialize()
{
	if (!StyleInstance.IsValid())
	{
		StyleInstance = Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
	}
}

void FBlueprintAIAssistantStyle::Shutdown()
{
	if (StyleInstance.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
		StyleInstance.Reset();
	}
}

void FBlueprintAIAssistantStyle::ReloadTextures()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().GetRenderer()->ReloadTextureResources();
	}
}

const ISlateStyle& FBlueprintAIAssistantStyle::Get()
{
	return *StyleInstance;
}

FName FBlueprintAIAssistantStyle::GetStyleSetName()
{
	static FName Name(TEXT("BlueprintAIAssistantStyle"));
	return Name;
}

TSharedRef<FSlateStyleSet> FBlueprintAIAssistantStyle::Create()
{
	TSharedRef<FSlateStyleSet> StyleSet = MakeShared<FSlateStyleSet>(GetStyleSetName());

	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("BlueprintAIAssistant"));
	if (Plugin.IsValid())
	{
		StyleSet->SetContentRoot(Plugin->GetBaseDir() / TEXT("Resources"));
	}

	// Style is intentionally minimal. UI code references engine icons via
	// FAppStyle directly to avoid shipping our own PNG in this lightweight plugin.
	return StyleSet;
}
