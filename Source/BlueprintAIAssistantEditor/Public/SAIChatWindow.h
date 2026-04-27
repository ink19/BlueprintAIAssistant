// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "AIChatClient.h"

class SMultiLineEditableTextBox;
class SScrollBox;
class STextBlock;
class UBlueprint;

/** A single rendered turn in the chat history. */
struct FChatHistoryEntry
{
	/** "system" | "user" | "assistant" */
	FString Role;
	FString Content;
};

/**
 * Slate widget for the Blueprint AI Assistant chat window.
 *
 * - Top:    toolbar (Import current Blueprint, Clear, Open Settings).
 * - Center: scrollable chat history.
 * - Bottom: multi-line input + Send/Cancel buttons.
 */
class SAIChatWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SAIChatWindow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Programmatically import a blueprint asset into the input box. */
	void ImportBlueprint(UBlueprint* Blueprint);

private:
	FReply OnSendClicked();
	FReply OnCancelClicked();
	FReply OnClearClicked();
	FReply OnImportCurrentBlueprintClicked();
	FReply OnOpenSettingsClicked();

	void SendCurrentInput();
	void AppendHistory(const FString& Role, const FString& Content);
	void RebuildHistoryView();
	TSharedRef<SWidget> BuildHistoryEntryWidget(const FChatHistoryEntry& Entry);

	UBlueprint* GetActiveBlueprint() const;

	TArray<FChatHistoryEntry> History;

	TSharedPtr<SMultiLineEditableTextBox> InputBox;
	TSharedPtr<SScrollBox>                HistoryScroll;
	TSharedPtr<STextBlock>                StatusText;

	bool bRequestInFlight = false;
};
