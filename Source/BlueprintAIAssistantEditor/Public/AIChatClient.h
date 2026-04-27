// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"

/** A single message in an OpenAI-style chat conversation. */
struct FAIChatMessage
{
	/** "system" | "user" | "assistant" */
	FString Role;
	FString Content;

	FAIChatMessage() = default;
	FAIChatMessage(FString InRole, FString InContent)
		: Role(MoveTemp(InRole)), Content(MoveTemp(InContent)) {}
};

/** Result delivered to the UI when a request completes. */
struct FAIChatResult
{
	bool    bSuccess = false;
	FString Content;        // Assistant reply on success
	FString ErrorMessage;   // Human-readable error on failure
	int32   StatusCode = 0;
};

DECLARE_DELEGATE_OneParam(FOnAIChatResponse, const FAIChatResult&);

/**
 * Thin HTTP client for OpenAI-compatible /chat/completions endpoints.
 *
 * Usage:
 *   FAIChatClient::Get().SendChat(Messages, FOnAIChatResponse::CreateLambda([](auto& R){ ... }));
 */
class BLUEPRINTAIASSISTANTEDITOR_API FAIChatClient
{
public:
	static FAIChatClient& Get();

	/**
	 * Send a chat completion request. Settings (URL/Token/Model) are
	 * read from UBlueprintAIAssistantSettings.
	 *
	 * @return false if a request could not be started (e.g. URL is empty).
	 */
	bool SendChat(const TArray<FAIChatMessage>& Messages, FOnAIChatResponse OnResponse);

	/** Cancel the most recent in-flight request, if any. */
	void CancelLatest();

private:
	FAIChatClient() = default;

	void HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded, FOnAIChatResponse OnResponse);

	TWeakPtr<IHttpRequest, ESPMode::ThreadSafe> InFlightRequest;
};
