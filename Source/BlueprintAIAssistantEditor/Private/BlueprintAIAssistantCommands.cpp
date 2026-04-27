// Copyright (c) 2026, Blueprint AI Assistant.

#include "BlueprintAIAssistantCommands.h"

#define LOCTEXT_NAMESPACE "FBlueprintAIAssistantModule"

void FBlueprintAIAssistantCommands::RegisterCommands()
{
	UI_COMMAND(OpenChatWindow,
		"Blueprint AI Assistant",
		"Open the Blueprint AI Assistant chat window.",
		EUserInterfaceActionType::Button,
		FInputChord());
}

#undef LOCTEXT_NAMESPACE
