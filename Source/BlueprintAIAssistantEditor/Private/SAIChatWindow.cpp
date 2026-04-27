// Copyright (c) 2026, Blueprint AI Assistant.

#include "SAIChatWindow.h"

#include "AIChatClient.h"
#include "BlueprintAIAssistantSettings.h"
#include "BlueprintToTextConverter.h"

#include "Engine/Blueprint.h"
#include "Editor.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ISettingsModule.h"
#include "Modules/ModuleManager.h"

#include "Styling/AppStyle.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Text/SMultiLineEditableText.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "BlueprintAIAssistant"

namespace
{
	FSlateColor RoleColor(const FString& Role)
	{
		if (Role == TEXT("user"))      return FSlateColor(FLinearColor(0.20f, 0.45f, 0.85f, 1.0f));
		if (Role == TEXT("assistant")) return FSlateColor(FLinearColor(0.18f, 0.55f, 0.30f, 1.0f));
		if (Role == TEXT("system"))    return FSlateColor(FLinearColor(0.45f, 0.45f, 0.45f, 1.0f));
		if (Role == TEXT("error"))     return FSlateColor(FLinearColor(0.75f, 0.20f, 0.20f, 1.0f));
		return FSlateColor(FLinearColor::Gray);
	}

	FText RoleLabel(const FString& Role)
	{
		if (Role == TEXT("user"))      return LOCTEXT("RoleUser",      "You");
		if (Role == TEXT("assistant")) return LOCTEXT("RoleAssistant", "AI");
		if (Role == TEXT("system"))    return LOCTEXT("RoleSystem",    "System");
		if (Role == TEXT("error"))     return LOCTEXT("RoleError",     "Error");
		return FText::FromString(Role);
	}
}

void SAIChatWindow::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(SVerticalBox)

		// Toolbar
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2)
			[
				SNew(SButton)
				.Text(LOCTEXT("ImportBlueprintBtn", "Import Current Blueprint"))
				.ToolTipText(LOCTEXT("ImportBlueprintTip",
					"Serialize the currently focused Blueprint asset and paste it into the input box."))
				.OnClicked(this, &SAIChatWindow::OnImportCurrentBlueprintClicked)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2)
			[
				SNew(SButton)
				.Text(LOCTEXT("ClearBtn", "Clear"))
				.OnClicked(this, &SAIChatWindow::OnClearClicked)
			]

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[ SNew(SSpacer) ]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(2)
			[
				SNew(SButton)
				.Text(LOCTEXT("SettingsBtn", "Settings..."))
				.ToolTipText(LOCTEXT("SettingsTip",
					"Open Project Settings to configure API URL and Token."))
				.OnClicked(this, &SAIChatWindow::OnOpenSettingsClicked)
			]
		]

		+ SVerticalBox::Slot().AutoHeight() [ SNew(SSeparator) ]

		// History
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(4)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			[
				SAssignNew(HistoryScroll, SScrollBox)
				.Orientation(Orient_Vertical)
			]
		]

		+ SVerticalBox::Slot().AutoHeight() [ SNew(SSeparator) ]

		// Status line
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4, 2)
		[
			SAssignNew(StatusText, STextBlock)
			.Text(LOCTEXT("StatusReady", "Ready."))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
		]

		// Input + Send
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNew(SBox)
				.MinDesiredHeight(80.f)
				.MaxDesiredHeight(220.f)
				[
					SAssignNew(InputBox, SMultiLineEditableTextBox)
					.HintText(LOCTEXT("InputHint",
						"Ask about the imported Blueprint, paste your own snippet, or describe what you want to change..."))
					.AutoWrapText(true)
					.AlwaysShowScrollbars(false)
				]
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(4, 0, 0, 0)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0, 0, 0, 4)
				[
					SNew(SButton)
					.Text(LOCTEXT("SendBtn", "Send"))
					.HAlign(HAlign_Center)
					.OnClicked(this, &SAIChatWindow::OnSendClicked)
					.IsEnabled_Lambda([this]{ return !bRequestInFlight; })
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.Text(LOCTEXT("CancelBtn", "Cancel"))
					.HAlign(HAlign_Center)
					.OnClicked(this, &SAIChatWindow::OnCancelClicked)
					.IsEnabled_Lambda([this]{ return bRequestInFlight; })
				]
			]
		]
	];

	AppendHistory(TEXT("system"),
		TEXT("Welcome! Configure API URL/Token in Project Settings -> Plugins -> Blueprint AI Assistant, then ask anything about your Blueprints."));
}

FReply SAIChatWindow::OnSendClicked()
{
	SendCurrentInput();
	return FReply::Handled();
}

FReply SAIChatWindow::OnCancelClicked()
{
	FAIChatClient::Get().CancelLatest();
	bRequestInFlight = false;
	if (StatusText.IsValid())
	{
		StatusText->SetText(LOCTEXT("StatusCancelled", "Cancelled."));
	}
	return FReply::Handled();
}

FReply SAIChatWindow::OnClearClicked()
{
	History.Reset();
	RebuildHistoryView();
	if (InputBox.IsValid())
	{
		InputBox->SetText(FText::GetEmpty());
	}
	return FReply::Handled();
}

FReply SAIChatWindow::OnOpenSettingsClicked()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->ShowViewer("Project", "Plugins", "Blueprint AI Assistant");
	}
	return FReply::Handled();
}

FReply SAIChatWindow::OnImportCurrentBlueprintClicked()
{
	if (UBlueprint* BP = GetActiveBlueprint())
	{
		ImportBlueprint(BP);
	}
	else if (StatusText.IsValid())
	{
		StatusText->SetText(LOCTEXT("StatusNoBP",
			"No Blueprint asset is currently open. Open one in the Blueprint Editor first."));
	}
	return FReply::Handled();
}

UBlueprint* SAIChatWindow::GetActiveBlueprint() const
{
	if (!GEditor) return nullptr;
	UAssetEditorSubsystem* Sub = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	if (!Sub) return nullptr;

	TArray<UObject*> EditedAssets = Sub->GetAllEditedAssets();
	for (UObject* Asset : EditedAssets)
	{
		if (UBlueprint* BP = Cast<UBlueprint>(Asset))
		{
			return BP;
		}
	}
	return nullptr;
}

void SAIChatWindow::ImportBlueprint(UBlueprint* Blueprint)
{
	if (!Blueprint || !InputBox.IsValid()) return;

	const UBlueprintAIAssistantSettings* Settings = UBlueprintAIAssistantSettings::Get();

	FBlueprintToTextConverter::FOptions Options;
	if (Settings)
	{
		Options.bIncludeNodePositions = Settings->bIncludeNodePositions;
		Options.bIncludePinDefaults   = Settings->bIncludePinDefaults;
	}

	const FString Serialized = FBlueprintToTextConverter::ConvertBlueprint(Blueprint, Options);

	const FText Existing = InputBox->GetText();
	FString NewText = Existing.ToString();
	if (!NewText.IsEmpty()) NewText += TEXT("\n\n");
	NewText += TEXT("```\n");
	NewText += Serialized;
	NewText += TEXT("\n```\n");

	InputBox->SetText(FText::FromString(NewText));

	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::Format(
			LOCTEXT("StatusImported", "Imported Blueprint '{0}' ({1} characters)."),
			FText::FromString(Blueprint->GetName()),
			FText::AsNumber(Serialized.Len())));
	}
}

void SAIChatWindow::SendCurrentInput()
{
	if (!InputBox.IsValid() || bRequestInFlight) return;

	const FString UserInput = InputBox->GetText().ToString().TrimStartAndEnd();
	if (UserInput.IsEmpty()) return;

	AppendHistory(TEXT("user"), UserInput);
	InputBox->SetText(FText::GetEmpty());

	const UBlueprintAIAssistantSettings* Settings = UBlueprintAIAssistantSettings::Get();

	TArray<FAIChatMessage> Messages;
	if (Settings && !Settings->SystemPrompt.IsEmpty())
	{
		Messages.Emplace(TEXT("system"), Settings->SystemPrompt);
	}
	for (const FChatHistoryEntry& E : History)
	{
		if (E.Role == TEXT("user") || E.Role == TEXT("assistant"))
		{
			Messages.Emplace(E.Role, E.Content);
		}
	}

	bRequestInFlight = true;
	if (StatusText.IsValid())
	{
		StatusText->SetText(LOCTEXT("StatusWaiting", "Waiting for AI..."));
	}

	TWeakPtr<SAIChatWindow> WeakSelf = StaticCastSharedRef<SAIChatWindow>(AsShared());
	FAIChatClient::Get().SendChat(Messages, FOnAIChatResponse::CreateLambda(
		[WeakSelf](const FAIChatResult& Result)
		{
			TSharedPtr<SAIChatWindow> Self = WeakSelf.Pin();
			if (!Self.IsValid()) return;

			Self->bRequestInFlight = false;
			if (Result.bSuccess)
			{
				Self->AppendHistory(TEXT("assistant"), Result.Content);
				if (Self->StatusText.IsValid())
				{
					Self->StatusText->SetText(LOCTEXT("StatusDone", "Done."));
				}
			}
			else
			{
				Self->AppendHistory(TEXT("error"), Result.ErrorMessage);
				if (Self->StatusText.IsValid())
				{
					Self->StatusText->SetText(FText::Format(
						LOCTEXT("StatusFailed", "Request failed (HTTP {0})."),
						FText::AsNumber(Result.StatusCode)));
				}
			}
		}));
}

void SAIChatWindow::AppendHistory(const FString& Role, const FString& Content)
{
	History.Add({Role, Content});
	RebuildHistoryView();
}

void SAIChatWindow::RebuildHistoryView()
{
	if (!HistoryScroll.IsValid()) return;
	HistoryScroll->ClearChildren();
	for (const FChatHistoryEntry& E : History)
	{
		HistoryScroll->AddSlot()
		.Padding(4)
		[
			BuildHistoryEntryWidget(E)
		];
	}
	HistoryScroll->ScrollToEnd();
}

TSharedRef<SWidget> SAIChatWindow::BuildHistoryEntryWidget(const FChatHistoryEntry& Entry)
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(8, 6))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0, 0, 0, 4)
			[
				SNew(STextBlock)
				.Text(RoleLabel(Entry.Role))
				.ColorAndOpacity(RoleColor(Entry.Role))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SMultiLineEditableText)
				.Text(FText::FromString(Entry.Content))
				.IsReadOnly(true)
				.AutoWrapText(true)
			]
		];
}

#undef LOCTEXT_NAMESPACE
