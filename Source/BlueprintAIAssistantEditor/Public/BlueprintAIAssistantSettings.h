// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "BlueprintAIAssistantSettings.generated.h"

/**
 * Project Settings for the Blueprint AI Assistant plugin.
 *
 * Located under: Project Settings -> Plugins -> Blueprint AI Assistant.
 * All values are stored in DefaultEditor.ini (per-project) by default.
 */
UCLASS(Config = Editor, DefaultConfig, meta = (DisplayName = "Blueprint AI Assistant"))
class BLUEPRINTAIASSISTANTEDITOR_API UBlueprintAIAssistantSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UBlueprintAIAssistantSettings();

	/** OpenAI-compatible Chat Completions endpoint. */
	UPROPERTY(EditAnywhere, Config, Category = "API",
		meta = (DisplayName = "API Endpoint URL",
			ToolTip = "Full URL for an OpenAI-compatible Chat Completions endpoint, e.g. https://api.openai.com/v1/chat/completions"))
	FString ApiUrl;

	/** Bearer token used for authorization. Stored in DefaultEditor.ini. */
	UPROPERTY(EditAnywhere, Config, Category = "API",
		meta = (DisplayName = "API Token",
			ToolTip = "Bearer token sent in the Authorization header. Leave empty if your endpoint does not require auth.",
			PasswordField = true))
	FString ApiToken;

	/** Model name passed in the request body. */
	UPROPERTY(EditAnywhere, Config, Category = "API",
		meta = (DisplayName = "Model"))
	FString Model;

	/** Sampling temperature. */
	UPROPERTY(EditAnywhere, Config, Category = "API",
		meta = (DisplayName = "Temperature", ClampMin = "0.0", ClampMax = "2.0"))
	float Temperature;

	/** Max tokens in the response. 0 = let the server decide. */
	UPROPERTY(EditAnywhere, Config, Category = "API",
		meta = (DisplayName = "Max Tokens", ClampMin = "0", ClampMax = "131072"))
	int32 MaxTokens;

	/** HTTP timeout in seconds. */
	UPROPERTY(EditAnywhere, Config, Category = "API",
		meta = (DisplayName = "Request Timeout (seconds)", ClampMin = "1", ClampMax = "600"))
	int32 TimeoutSeconds;

	/** System prompt used to prime the assistant. */
	UPROPERTY(EditAnywhere, Config, Category = "Prompt",
		meta = (DisplayName = "System Prompt", MultiLine = true))
	FString SystemPrompt;

	/** If true, include node positions when serializing graphs. */
	UPROPERTY(EditAnywhere, Config, Category = "Serialization",
		meta = (DisplayName = "Include Node Positions"))
	bool bIncludeNodePositions;

	/** If true, include pin default values in the output. */
	UPROPERTY(EditAnywhere, Config, Category = "Serialization",
		meta = (DisplayName = "Include Pin Default Values"))
	bool bIncludePinDefaults;

	// UDeveloperSettings interface
	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }

	static const UBlueprintAIAssistantSettings* Get();
};
