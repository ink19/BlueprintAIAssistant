// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/Commands.h"
#include "BlueprintAIAssistantStyle.h"

class FBlueprintAIAssistantCommands : public TCommands<FBlueprintAIAssistantCommands>
{
public:
	FBlueprintAIAssistantCommands()
		: TCommands<FBlueprintAIAssistantCommands>(
			TEXT("BlueprintAIAssistant"),
			NSLOCTEXT("Contexts", "BlueprintAIAssistant", "Blueprint AI Assistant"),
			NAME_None,
			FBlueprintAIAssistantStyle::GetStyleSetName())
	{}

	virtual void RegisterCommands() override;

	TSharedPtr<FUICommandInfo> OpenChatWindow;
};
