// Copyright (c) 2026, Blueprint AI Assistant.

#include "BlueprintAIAssistantSettings.h"

UBlueprintAIAssistantSettings::UBlueprintAIAssistantSettings()
	: ApiUrl(TEXT("https://api.openai.com/v1/chat/completions"))
	, ApiToken(TEXT(""))
	, Model(TEXT("gpt-4o-mini"))
	, Temperature(0.2f)
	, MaxTokens(0)
	, TimeoutSeconds(60)
	, SystemPrompt(TEXT(
		"You are an expert Unreal Engine 5 Blueprint assistant. "
		"The user will paste a serialized representation of a Blueprint graph. "
		"Explain its behavior, find bugs, and suggest improvements. "
		"When asked to modify the graph, describe the change in clear steps "
		"(node names, pins to connect, variables to add) so the user can apply it manually."))
	, bIncludeNodePositions(false)
	, bIncludePinDefaults(true)
{
}

const UBlueprintAIAssistantSettings* UBlueprintAIAssistantSettings::Get()
{
	return GetDefault<UBlueprintAIAssistantSettings>();
}
