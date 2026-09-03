#pragma once

#include "CoreMinimal.h"
#include "Json.h"

class UBlueprint;
class UEdGraph;
class UEdGraphNode;
class UEdGraphPin;
class UWidget;

/**
 * Read-only Blueprint inspection commands (graphs, variables, widget trees).
 * These commands never create or modify anything.
 */
class UNREALMCP_API FUnrealMCPBlueprintReadCommands
{
public:
    TSharedPtr<FJsonObject> HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params);

private:
    TSharedPtr<FJsonObject> HandleListBlueprintGraphs(const TSharedPtr<FJsonObject>& Params);
    TSharedPtr<FJsonObject> HandleGetBlueprintGraph(const TSharedPtr<FJsonObject>& Params);
    TSharedPtr<FJsonObject> HandleGetBlueprintVariables(const TSharedPtr<FJsonObject>& Params);
    TSharedPtr<FJsonObject> HandleGetBlueprintDetails(const TSharedPtr<FJsonObject>& Params);
    TSharedPtr<FJsonObject> HandleGetWidgetTree(const TSharedPtr<FJsonObject>& Params);

    // Helpers
    static UEdGraph* FindGraphByName(UBlueprint* Blueprint, const FString& GraphName, FString& OutGraphType);
    static TSharedPtr<FJsonObject> GraphToJson(UEdGraph* Graph, const FString& GraphType, const FString& Detail);
    static TSharedPtr<FJsonObject> NodeToJson(UEdGraphNode* Node, const FString& ShortId, bool bIncludePins, const TMap<FGuid, FString>& NodeIdMap);
    static TSharedPtr<FJsonObject> PinToJson(UEdGraphPin* Pin, const TMap<FGuid, FString>& NodeIdMap);
    static FString PinTypeToString(const struct FEdGraphPinType& PinType);
    static TSharedPtr<FJsonObject> WidgetToJson(UWidget* Widget);
};
