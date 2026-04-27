// Copyright (c) 2026, Blueprint AI Assistant.

#include "BlueprintToTextConverter.h"

#include "Engine/Blueprint.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"

namespace
{
	FString SanitizeForMarkdown(const FString& In)
	{
		FString Out = In;
		Out.ReplaceInline(TEXT("\r\n"), TEXT(" "));
		Out.ReplaceInline(TEXT("\n"), TEXT(" "));
		Out.ReplaceInline(TEXT("|"), TEXT("/"));
		return Out;
	}

	FString PinDirectionToString(EEdGraphPinDirection Dir)
	{
		return Dir == EGPD_Input ? TEXT("In") : TEXT("Out");
	}

	FString PinTypeToString(const FEdGraphPinType& T)
	{
		FString Category = T.PinCategory.ToString();
		FString SubCategory;
		if (T.PinSubCategoryObject.IsValid())
		{
			SubCategory = T.PinSubCategoryObject->GetName();
		}
		else if (!T.PinSubCategory.IsNone())
		{
			SubCategory = T.PinSubCategory.ToString();
		}

		FString Suffix;
		if (T.IsArray()) Suffix = TEXT("[]");
		else if (T.IsSet()) Suffix = TEXT("<set>");
		else if (T.IsMap()) Suffix = TEXT("<map>");

		if (!SubCategory.IsEmpty())
		{
			return FString::Printf(TEXT("%s(%s)%s"), *Category, *SubCategory, *Suffix);
		}
		return Category + Suffix;
	}
}

FString FBlueprintToTextConverter::ConvertBlueprint(const UBlueprint* Blueprint, const FOptions& Options)
{
	if (!Blueprint)
	{
		return TEXT("(null blueprint)");
	}

	FString Out;
	Out.Reserve(8192);

	Out += FString::Printf(TEXT("# Blueprint: %s\n"), *Blueprint->GetName());

	if (Blueprint->ParentClass)
	{
		Out += FString::Printf(TEXT("- Parent Class: `%s`\n"), *Blueprint->ParentClass->GetName());
	}
	Out += FString::Printf(TEXT("- Path: `%s`\n\n"), *Blueprint->GetPathName());

	// Variables
	if (Options.bIncludeVariables && Blueprint->NewVariables.Num() > 0)
	{
		Out += TEXT("## Variables\n\n");
		Out += TEXT("| Name | Type | Default | Tooltip |\n|---|---|---|---|\n");
		for (const FBPVariableDescription& Var : Blueprint->NewVariables)
		{
			FString Tooltip;
			for (const FBPVariableMetaDataEntry& Meta : Var.MetaDataArray)
			{
				if (Meta.DataKey == FName(TEXT("ToolTip")))
				{
					Tooltip = Meta.DataValue;
					break;
				}
			}

			Out += FString::Printf(TEXT("| %s | %s | %s | %s |\n"),
				*Var.VarName.ToString(),
				*PinTypeToString(Var.VarType),
				*SanitizeForMarkdown(Var.DefaultValue),
				*SanitizeForMarkdown(Tooltip));
		}
		Out += TEXT("\n");
	}

	auto AppendGraphSection = [&](const TArray<UEdGraph*>& Graphs, const TCHAR* SectionTitle)
	{
		if (Graphs.Num() == 0) return;
		Out += FString::Printf(TEXT("## %s\n\n"), SectionTitle);
		for (const UEdGraph* Graph : Graphs)
		{
			if (!Graph) continue;
			Out += ConvertGraph(Graph, Options);
			Out += TEXT("\n");
		}
	};

	if (Options.bIncludeEventGraph)  AppendGraphSection(Blueprint->UbergraphPages,   TEXT("Event Graphs"));
	if (Options.bIncludeFunctions)   AppendGraphSection(Blueprint->FunctionGraphs,   TEXT("Functions"));
	if (Options.bIncludeMacros)      AppendGraphSection(Blueprint->MacroGraphs,      TEXT("Macros"));

	return Out;
}

FString FBlueprintToTextConverter::ConvertGraph(const UEdGraph* Graph, const FOptions& Options)
{
	if (!Graph) return TEXT("");

	FString Out;
	Out.Reserve(2048);

	Out += FString::Printf(TEXT("### Graph: `%s`\n\n"), *Graph->GetName());

	const int32 NumNodes = FMath::Min(Graph->Nodes.Num(), Options.MaxNodesPerGraph);
	if (NumNodes < Graph->Nodes.Num())
	{
		Out += FString::Printf(TEXT("> _Truncated to first %d / %d nodes_\n\n"),
			NumNodes, Graph->Nodes.Num());
	}

	Out += TEXT("#### Nodes\n\n");
	for (int32 i = 0; i < NumNodes; ++i)
	{
		Out += ConvertNode(Graph->Nodes[i], Options, i);
	}

	Out += TEXT("\n#### Connections\n\n");
	Out += ConvertConnections(Graph);

	return Out;
}

FString FBlueprintToTextConverter::ConvertNode(const UEdGraphNode* Node, const FOptions& Options, int32 NodeIndex)
{
	if (!Node) return TEXT("");

	FString Out;

	const FString Title = GetSafeNodeTitle(Node);
	const FString Id    = MakeNodeId(Node);

	Out += FString::Printf(TEXT("- **[%s] %s**"), *Id, *SanitizeForMarkdown(Title));

	const FString ClassName = Node->GetClass()->GetName();
	Out += FString::Printf(TEXT("  _(%s)_"), *ClassName);

	if (Options.bIncludeNodePositions)
	{
		Out += FString::Printf(TEXT("  @(%d,%d)"), Node->NodePosX, Node->NodePosY);
	}
	Out += TEXT("\n");

	if (!Node->NodeComment.IsEmpty())
	{
		Out += FString::Printf(TEXT("    - Comment: %s\n"),
			*SanitizeForMarkdown(Node->NodeComment));
	}

	for (const UEdGraphPin* Pin : Node->Pins)
	{
		if (!Pin || Pin->bHidden) continue;
		Out += TEXT("    - ");
		Out += ConvertPin(Pin, Options);
		Out += TEXT("\n");
	}

	return Out;
}

FString FBlueprintToTextConverter::ConvertPin(const UEdGraphPin* Pin, const FOptions& Options)
{
	const FString Dir  = PinDirectionToString(Pin->Direction);
	const FString Type = PinTypeToString(Pin->PinType);
	const FString Name = Pin->PinName.ToString();

	FString Result = FString::Printf(TEXT("[%s] `%s` : %s"), *Dir, *Name, *Type);

	if (Options.bIncludePinDefaults && Pin->Direction == EGPD_Input)
	{
		FString Value;
		if (!Pin->DefaultValue.IsEmpty())
		{
			Value = Pin->DefaultValue;
		}
		else if (Pin->DefaultObject)
		{
			Value = Pin->DefaultObject->GetName();
		}
		else if (!Pin->DefaultTextValue.IsEmpty())
		{
			Value = Pin->DefaultTextValue.ToString();
		}

		if (!Value.IsEmpty())
		{
			Result += FString::Printf(TEXT(" = `%s`"), *SanitizeForMarkdown(Value));
		}
	}
	return Result;
}

FString FBlueprintToTextConverter::ConvertConnections(const UEdGraph* Graph)
{
	FString Out;
	int32 EdgeCount = 0;

	for (const UEdGraphNode* Node : Graph->Nodes)
	{
		if (!Node) continue;
		const FString FromId = MakeNodeId(Node);

		for (const UEdGraphPin* Pin : Node->Pins)
		{
			if (!Pin || Pin->Direction != EGPD_Output) continue;
			for (const UEdGraphPin* Linked : Pin->LinkedTo)
			{
				if (!Linked || !Linked->GetOwningNode()) continue;
				const FString ToId = MakeNodeId(Linked->GetOwningNode());
				Out += FString::Printf(TEXT("- `%s.%s` -> `%s.%s`\n"),
					*FromId, *Pin->PinName.ToString(),
					*ToId,   *Linked->PinName.ToString());
				++EdgeCount;
			}
		}
	}

	if (EdgeCount == 0)
	{
		Out += TEXT("_(no connections)_\n");
	}
	return Out;
}

FString FBlueprintToTextConverter::GetSafeNodeTitle(const UEdGraphNode* Node)
{
	if (!Node) return TEXT("");
	return Node->GetNodeTitle(ENodeTitleType::ListView).ToString();
}

FString FBlueprintToTextConverter::MakeNodeId(const UEdGraphNode* Node)
{
	if (!Node) return TEXT("N?");
	const FGuid Guid = Node->NodeGuid;
	const FString Hex = Guid.ToString(EGuidFormats::Digits);
	return FString::Printf(TEXT("N_%s"), *Hex.Left(8));
}
