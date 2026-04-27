// Copyright (c) 2026, Blueprint AI Assistant.

#pragma once

#include "CoreMinimal.h"

class UBlueprint;
class UEdGraph;
class UEdGraphNode;
class UEdGraphPin;

/**
 * Converts a UBlueprint (or a single graph) into a compact, LLM-friendly
 * Markdown string. The output is deterministic and human-readable so it
 * can be pasted directly into a chat with an AI model.
 */
class BLUEPRINTAIASSISTANTEDITOR_API FBlueprintToTextConverter
{
public:
	struct FOptions
	{
		bool bIncludeNodePositions = false;
		bool bIncludePinDefaults = true;
		bool bIncludeVariables = true;
		bool bIncludeFunctions = true;
		bool bIncludeEventGraph = true;
		bool bIncludeMacros = true;
		int32 MaxNodesPerGraph = 1000;
	};

	/** Serialize an entire Blueprint asset. */
	static FString ConvertBlueprint(const UBlueprint* Blueprint, const FOptions& Options);

	/** Serialize a single graph (event graph, function, macro). */
	static FString ConvertGraph(const UEdGraph* Graph, const FOptions& Options);

private:
	static FString ConvertNode(const UEdGraphNode* Node, const FOptions& Options, int32 NodeIndex);
	static FString ConvertPin(const UEdGraphPin* Pin, const FOptions& Options);
	static FString ConvertConnections(const UEdGraph* Graph);
	static FString GetSafeNodeTitle(const UEdGraphNode* Node);
	static FString MakeNodeId(const UEdGraphNode* Node);
};
