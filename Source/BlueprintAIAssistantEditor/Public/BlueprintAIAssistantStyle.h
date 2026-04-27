// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateStyle.h"

/** Minimal Slate style set for the plugin (just provides an icon name). */
class FBlueprintAIAssistantStyle
{
public:
	static void Initialize();
	static void Shutdown();
	static void ReloadTextures();

	static const ISlateStyle& Get();
	static FName GetStyleSetName();

private:
	static TSharedRef<FSlateStyleSet> Create();
	static TSharedPtr<FSlateStyleSet> StyleInstance;
};
