// Copyright (c) 2026, Blueprint AI Assistant.

#include "AIChatClient.h"
#include "BlueprintAIAssistantSettings.h"

#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

FAIChatClient& FAIChatClient::Get()
{
	static FAIChatClient Instance;
	return Instance;
}

bool FAIChatClient::SendChat(const TArray<FAIChatMessage>& Messages, FOnAIChatResponse OnResponse)
{
	const UBlueprintAIAssistantSettings* Settings = UBlueprintAIAssistantSettings::Get();
	if (!Settings || Settings->ApiUrl.IsEmpty())
	{
		FAIChatResult Result;
		Result.bSuccess = false;
		Result.ErrorMessage = TEXT("API URL is empty. Configure it in Project Settings -> Plugins -> Blueprint AI Assistant.");
		OnResponse.ExecuteIfBound(Result);
		return false;
	}

	TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("model"), Settings->Model);
	Body->SetNumberField(TEXT("temperature"), Settings->Temperature);
	if (Settings->MaxTokens > 0)
	{
		Body->SetNumberField(TEXT("max_tokens"), Settings->MaxTokens);
	}

	TArray<TSharedPtr<FJsonValue>> JsonMessages;
	JsonMessages.Reserve(Messages.Num());
	for (const FAIChatMessage& M : Messages)
	{
		TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("role"), M.Role);
		O->SetStringField(TEXT("content"), M.Content);
		JsonMessages.Add(MakeShared<FJsonValueObject>(O));
	}
	Body->SetArrayField(TEXT("messages"), JsonMessages);

	FString Payload;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Payload);
	FJsonSerializer::Serialize(Body, Writer);

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Settings->ApiUrl);
	Request->SetVerb(TEXT("POST"));
	Request->SetTimeout(Settings->TimeoutSeconds);
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetHeader(TEXT("Accept"),       TEXT("application/json"));
	if (!Settings->ApiToken.IsEmpty())
	{
		Request->SetHeader(TEXT("Authorization"),
			FString::Printf(TEXT("Bearer %s"), *Settings->ApiToken));
	}
	Request->SetContentAsString(Payload);

	Request->OnProcessRequestComplete().BindLambda(
		[this, OnResponse](FHttpRequestPtr Req, FHttpResponsePtr Resp, bool bOk)
		{
			HandleResponse(Req, Resp, bOk, OnResponse);
		});

	if (!Request->ProcessRequest())
	{
		FAIChatResult Result;
		Result.bSuccess = false;
		Result.ErrorMessage = TEXT("Failed to start HTTP request.");
		OnResponse.ExecuteIfBound(Result);
		return false;
	}

	InFlightRequest = Request;
	return true;
}

void FAIChatClient::CancelLatest()
{
	if (TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> Pinned = InFlightRequest.Pin())
	{
		Pinned->CancelRequest();
	}
}

void FAIChatClient::HandleResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSucceeded, FOnAIChatResponse OnResponse)
{
	FAIChatResult Result;
	Result.StatusCode = Response.IsValid() ? Response->GetResponseCode() : 0;

	if (!bSucceeded || !Response.IsValid())
	{
		Result.bSuccess = false;
		Result.ErrorMessage = TEXT("HTTP request failed (network error or cancelled).");
		OnResponse.ExecuteIfBound(Result);
		return;
	}

	const FString Body = Response->GetContentAsString();
	if (Result.StatusCode < 200 || Result.StatusCode >= 300)
	{
		Result.bSuccess = false;
		Result.ErrorMessage = FString::Printf(TEXT("HTTP %d: %s"),
			Result.StatusCode, *Body);
		OnResponse.ExecuteIfBound(Result);
		return;
	}

	TSharedPtr<FJsonObject> Json;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Body);
	if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
	{
		Result.bSuccess = false;
		Result.ErrorMessage = FString::Printf(TEXT("Failed to parse JSON response: %s"), *Body);
		OnResponse.ExecuteIfBound(Result);
		return;
	}

	const TArray<TSharedPtr<FJsonValue>>* Choices = nullptr;
	if (Json->TryGetArrayField(TEXT("choices"), Choices) && Choices && Choices->Num() > 0)
	{
		const TSharedPtr<FJsonObject> Choice = (*Choices)[0]->AsObject();
		if (Choice.IsValid())
		{
			const TSharedPtr<FJsonObject>* MsgObj = nullptr;
			if (Choice->TryGetObjectField(TEXT("message"), MsgObj) && MsgObj && MsgObj->IsValid())
			{
				FString Content;
				if ((*MsgObj)->TryGetStringField(TEXT("content"), Content))
				{
					Result.bSuccess = true;
					Result.Content  = Content;
					OnResponse.ExecuteIfBound(Result);
					return;
				}
			}

			// Some providers return "text" instead of "message.content"
			FString TextField;
			if (Choice->TryGetStringField(TEXT("text"), TextField))
			{
				Result.bSuccess = true;
				Result.Content  = TextField;
				OnResponse.ExecuteIfBound(Result);
				return;
			}
		}
	}

	Result.bSuccess = false;
	Result.ErrorMessage = FString::Printf(TEXT("Unexpected response shape: %s"), *Body);
	OnResponse.ExecuteIfBound(Result);
}
