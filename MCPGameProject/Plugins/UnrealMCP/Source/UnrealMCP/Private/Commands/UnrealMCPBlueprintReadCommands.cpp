#include "Commands/UnrealMCPBlueprintReadCommands.h"
#include "Commands/UnrealMCPCommonUtils.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Event.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_ComponentBoundEvent.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"
#include "Components/PanelWidget.h"
#include "Components/CanvasPanelSlot.h"

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params)
{
    if (CommandType == TEXT("list_blueprint_graphs"))
    {
        return HandleListBlueprintGraphs(Params);
    }
    else if (CommandType == TEXT("get_blueprint_graph"))
    {
        return HandleGetBlueprintGraph(Params);
    }
    else if (CommandType == TEXT("get_blueprint_variables"))
    {
        return HandleGetBlueprintVariables(Params);
    }
    else if (CommandType == TEXT("get_blueprint_details"))
    {
        return HandleGetBlueprintDetails(Params);
    }
    else if (CommandType == TEXT("get_widget_tree"))
    {
        return HandleGetWidgetTree(Params);
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown blueprint read command: %s"), *CommandType));
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

FString FUnrealMCPBlueprintReadCommands::PinTypeToString(const FEdGraphPinType& PinType)
{
    FString Result = PinType.PinCategory.ToString();
    if (!PinType.PinSubCategory.IsNone())
    {
        Result += FString::Printf(TEXT("<%s>"), *PinType.PinSubCategory.ToString());
    }
    else if (PinType.PinSubCategoryObject.IsValid())
    {
        Result += FString::Printf(TEXT("<%s>"), *PinType.PinSubCategoryObject->GetName());
    }

    switch (PinType.ContainerType)
    {
    case EPinContainerType::Array:
        Result += TEXT("[]");
        break;
    case EPinContainerType::Set:
        Result += TEXT("{Set}");
        break;
    case EPinContainerType::Map:
        Result += TEXT("{Map}");
        break;
    default:
        break;
    }
    if (PinType.bIsReference)
    {
        Result += TEXT("&");
    }
    return Result;
}

UEdGraph* FUnrealMCPBlueprintReadCommands::FindGraphByName(UBlueprint* Blueprint, const FString& GraphName, FString& OutGraphType)
{
    auto MatchName = [&GraphName](UEdGraph* Graph) -> bool
    {
        return Graph && Graph->GetName().Equals(GraphName, ESearchCase::IgnoreCase);
    };

    for (UEdGraph* Graph : Blueprint->UbergraphPages)
    {
        if (GraphName.IsEmpty() || MatchName(Graph))
        {
            OutGraphType = TEXT("event");
            return Graph;
        }
    }
    for (UEdGraph* Graph : Blueprint->FunctionGraphs)
    {
        if (MatchName(Graph))
        {
            OutGraphType = TEXT("function");
            return Graph;
        }
    }
    for (UEdGraph* Graph : Blueprint->MacroGraphs)
    {
        if (MatchName(Graph))
        {
            OutGraphType = TEXT("macro");
            return Graph;
        }
    }
    return nullptr;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::PinToJson(UEdGraphPin* Pin, const TMap<FGuid, FString>& NodeIdMap)
{
    TSharedPtr<FJsonObject> PinJson = MakeShared<FJsonObject>();
    PinJson->SetStringField(TEXT("name"), Pin->PinName.ToString());
    PinJson->SetStringField(TEXT("direction"), Pin->Direction == EGPD_Input ? TEXT("in") : TEXT("out"));
    PinJson->SetStringField(TEXT("type"), PinTypeToString(Pin->PinType));

    if (!Pin->DefaultValue.IsEmpty())
    {
        PinJson->SetStringField(TEXT("default"), Pin->DefaultValue);
    }
    else if (!Pin->DefaultTextValue.IsEmpty())
    {
        PinJson->SetStringField(TEXT("default"), Pin->DefaultTextValue.ToString());
    }
    else if (Pin->DefaultObject)
    {
        PinJson->SetStringField(TEXT("default"), Pin->DefaultObject->GetPathName());
    }

    if (Pin->LinkedTo.Num() > 0)
    {
        TArray<TSharedPtr<FJsonValue>> Links;
        for (UEdGraphPin* LinkedPin : Pin->LinkedTo)
        {
            if (!LinkedPin || !LinkedPin->GetOwningNode())
            {
                continue;
            }
            TSharedPtr<FJsonObject> Link = MakeShared<FJsonObject>();
            const FString* ShortId = NodeIdMap.Find(LinkedPin->GetOwningNode()->NodeGuid);
            Link->SetStringField(TEXT("node"), ShortId ? *ShortId : LinkedPin->GetOwningNode()->NodeGuid.ToString());
            Link->SetStringField(TEXT("pin"), LinkedPin->PinName.ToString());
            Links.Add(MakeShared<FJsonValueObject>(Link));
        }
        PinJson->SetArrayField(TEXT("links"), Links);
    }
    return PinJson;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::NodeToJson(UEdGraphNode* Node, const FString& ShortId, bool bIncludePins, const TMap<FGuid, FString>& NodeIdMap)
{
    TSharedPtr<FJsonObject> NodeJson = MakeShared<FJsonObject>();
    NodeJson->SetStringField(TEXT("id"), ShortId);
    NodeJson->SetStringField(TEXT("guid"), Node->NodeGuid.ToString());
    NodeJson->SetStringField(TEXT("class"), Node->GetClass()->GetName());
    NodeJson->SetStringField(TEXT("title"), Node->GetNodeTitle(ENodeTitleType::ListView).ToString());

    TArray<TSharedPtr<FJsonValue>> Pos;
    Pos.Add(MakeShared<FJsonValueNumber>(Node->NodePosX));
    Pos.Add(MakeShared<FJsonValueNumber>(Node->NodePosY));
    NodeJson->SetArrayField(TEXT("pos"), Pos);

    // Node-specific target info for the common K2 node types
    if (UK2Node_CallFunction* FuncNode = Cast<UK2Node_CallFunction>(Node))
    {
        NodeJson->SetStringField(TEXT("function"), FuncNode->FunctionReference.GetMemberName().ToString());
        if (UClass* ParentClass = FuncNode->FunctionReference.GetMemberParentClass())
        {
            NodeJson->SetStringField(TEXT("function_class"), ParentClass->GetName());
        }
    }
    else if (UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node))
    {
        NodeJson->SetStringField(TEXT("event"), EventNode->EventReference.GetMemberName().ToString());
    }
    else if (UK2Node_CustomEvent* CustomEventNode = Cast<UK2Node_CustomEvent>(Node))
    {
        NodeJson->SetStringField(TEXT("custom_event"), CustomEventNode->CustomFunctionName.ToString());
    }
    else if (UK2Node_VariableGet* VarGetNode = Cast<UK2Node_VariableGet>(Node))
    {
        NodeJson->SetStringField(TEXT("variable"), VarGetNode->GetVarName().ToString());
    }
    else if (UK2Node_VariableSet* VarSetNode = Cast<UK2Node_VariableSet>(Node))
    {
        NodeJson->SetStringField(TEXT("variable"), VarSetNode->GetVarName().ToString());
    }
    else if (UK2Node_DynamicCast* CastNode = Cast<UK2Node_DynamicCast>(Node))
    {
        if (CastNode->TargetType)
        {
            NodeJson->SetStringField(TEXT("cast_to"), CastNode->TargetType->GetName());
        }
    }
    else if (UK2Node_ComponentBoundEvent* BoundEventNode = Cast<UK2Node_ComponentBoundEvent>(Node))
    {
        NodeJson->SetStringField(TEXT("component"), BoundEventNode->ComponentPropertyName.ToString());
        NodeJson->SetStringField(TEXT("delegate"), BoundEventNode->DelegatePropertyName.ToString());
    }

    if (!Node->NodeComment.IsEmpty())
    {
        NodeJson->SetStringField(TEXT("comment"), Node->NodeComment);
    }

    if (bIncludePins)
    {
        TArray<TSharedPtr<FJsonValue>> Pins;
        for (UEdGraphPin* Pin : Node->Pins)
        {
            if (Pin)
            {
                Pins.Add(MakeShared<FJsonValueObject>(PinToJson(Pin, NodeIdMap)));
            }
        }
        NodeJson->SetArrayField(TEXT("pins"), Pins);
    }
    return NodeJson;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::GraphToJson(UEdGraph* Graph, const FString& GraphType, const FString& Detail)
{
    TSharedPtr<FJsonObject> Result = MakeShared<FJsonObject>();
    Result->SetStringField(TEXT("graph"), Graph->GetName());
    Result->SetStringField(TEXT("type"), GraphType);
    Result->SetNumberField(TEXT("node_count"), Graph->Nodes.Num());

    // Assign compact short ids
    TMap<FGuid, FString> NodeIdMap;
    int32 Index = 1;
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        if (Node)
        {
            NodeIdMap.Add(Node->NodeGuid, FString::Printf(TEXT("n%d"), Index++));
        }
    }

    const bool bSummary = Detail.Equals(TEXT("summary"), ESearchCase::IgnoreCase);
    const bool bFull = Detail.Equals(TEXT("full"), ESearchCase::IgnoreCase);

    if (bSummary)
    {
        // Histogram of node classes + entry points only
        TMap<FString, int32> ClassCounts;
        for (UEdGraphNode* Node : Graph->Nodes)
        {
            if (Node)
            {
                ClassCounts.FindOrAdd(Node->GetClass()->GetName())++;
            }
        }
        TSharedPtr<FJsonObject> HistJson = MakeShared<FJsonObject>();
        for (const auto& Pair : ClassCounts)
        {
            HistJson->SetNumberField(Pair.Key, Pair.Value);
        }
        Result->SetObjectField(TEXT("node_classes"), HistJson);
        return Result;
    }

    TArray<TSharedPtr<FJsonValue>> NodesJson;
    TArray<TSharedPtr<FJsonValue>> EdgesJson;
    for (UEdGraphNode* Node : Graph->Nodes)
    {
        if (!Node)
        {
            continue;
        }
        const FString ShortId = NodeIdMap[Node->NodeGuid];
        NodesJson.Add(MakeShared<FJsonValueObject>(NodeToJson(Node, ShortId, bFull, NodeIdMap)));

        // Emit each connection once (from the output side)
        for (UEdGraphPin* Pin : Node->Pins)
        {
            if (!Pin || Pin->Direction != EGPD_Output)
            {
                continue;
            }
            for (UEdGraphPin* LinkedPin : Pin->LinkedTo)
            {
                if (!LinkedPin || !LinkedPin->GetOwningNode())
                {
                    continue;
                }
                TSharedPtr<FJsonObject> Edge = MakeShared<FJsonObject>();
                Edge->SetStringField(TEXT("from_node"), ShortId);
                Edge->SetStringField(TEXT("from_pin"), Pin->PinName.ToString());
                const FString* ToShortId = NodeIdMap.Find(LinkedPin->GetOwningNode()->NodeGuid);
                Edge->SetStringField(TEXT("to_node"), ToShortId ? *ToShortId : LinkedPin->GetOwningNode()->NodeGuid.ToString());
                Edge->SetStringField(TEXT("to_pin"), LinkedPin->PinName.ToString());
                EdgesJson.Add(MakeShared<FJsonValueObject>(Edge));
            }
        }
    }
    Result->SetArrayField(TEXT("nodes"), NodesJson);
    Result->SetArrayField(TEXT("edges"), EdgesJson);
    return Result;
}

// ---------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::HandleListBlueprintGraphs(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    auto AddGraphs = [](TArray<UEdGraph*> const& Graphs, const FString& Type, TArray<TSharedPtr<FJsonValue>>& OutArray)
    {
        for (UEdGraph* Graph : Graphs)
        {
            if (!Graph)
            {
                continue;
            }
            TSharedPtr<FJsonObject> GraphJson = MakeShared<FJsonObject>();
            GraphJson->SetStringField(TEXT("name"), Graph->GetName());
            GraphJson->SetStringField(TEXT("type"), Type);
            GraphJson->SetNumberField(TEXT("node_count"), Graph->Nodes.Num());
            OutArray.Add(MakeShared<FJsonValueObject>(GraphJson));
        }
    };

    TArray<TSharedPtr<FJsonValue>> GraphsJson;
    AddGraphs(Blueprint->UbergraphPages, TEXT("event"), GraphsJson);
    AddGraphs(Blueprint->FunctionGraphs, TEXT("function"), GraphsJson);
    AddGraphs(Blueprint->MacroGraphs, TEXT("macro"), GraphsJson);

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("blueprint"), Blueprint->GetPathName());
    Data->SetArrayField(TEXT("graphs"), GraphsJson);
    return FUnrealMCPCommonUtils::CreateSuccessResponse(Data);
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::HandleGetBlueprintGraph(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString GraphName;
    Params->TryGetStringField(TEXT("graph_name"), GraphName);

    FString Detail = TEXT("standard");
    Params->TryGetStringField(TEXT("detail"), Detail);

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    FString GraphType;
    UEdGraph* Graph = FindGraphByName(Blueprint, GraphName, GraphType);
    if (!Graph)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Graph not found: %s (leave graph_name empty for the first event graph)"), *GraphName));
    }

    TSharedPtr<FJsonObject> Data = GraphToJson(Graph, GraphType, Detail);
    return FUnrealMCPCommonUtils::CreateSuccessResponse(Data);
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::HandleGetBlueprintVariables(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    TArray<TSharedPtr<FJsonValue>> VariablesJson;
    for (const FBPVariableDescription& Variable : Blueprint->NewVariables)
    {
        TSharedPtr<FJsonObject> VarJson = MakeShared<FJsonObject>();
        VarJson->SetStringField(TEXT("name"), Variable.VarName.ToString());
        VarJson->SetStringField(TEXT("type"), PinTypeToString(Variable.VarType));
        VarJson->SetStringField(TEXT("category"), Variable.Category.ToString());
        if (!Variable.DefaultValue.IsEmpty())
        {
            VarJson->SetStringField(TEXT("default"), Variable.DefaultValue);
        }
        VarJson->SetBoolField(TEXT("editable"), (Variable.PropertyFlags & CPF_Edit) != 0);
        VarJson->SetBoolField(TEXT("blueprint_readonly"), (Variable.PropertyFlags & CPF_BlueprintReadOnly) != 0);
        VarJson->SetBoolField(TEXT("expose_on_spawn"), (Variable.PropertyFlags & CPF_ExposeOnSpawn) != 0);
        VariablesJson.Add(MakeShared<FJsonValueObject>(VarJson));
    }

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("blueprint"), Blueprint->GetPathName());
    Data->SetArrayField(TEXT("variables"), VariablesJson);
    return FUnrealMCPCommonUtils::CreateSuccessResponse(Data);
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::HandleGetBlueprintDetails(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("name"), Blueprint->GetName());
    Data->SetStringField(TEXT("path"), Blueprint->GetPathName());
    Data->SetStringField(TEXT("blueprint_class"), Blueprint->GetClass()->GetName());
    Data->SetStringField(TEXT("parent_class"), Blueprint->ParentClass ? Blueprint->ParentClass->GetPathName() : TEXT("None"));
    Data->SetStringField(TEXT("status"), StaticEnum<EBlueprintStatus>()->GetNameStringByValue((int64)Blueprint->Status));
    Data->SetNumberField(TEXT("num_event_graphs"), Blueprint->UbergraphPages.Num());
    Data->SetNumberField(TEXT("num_function_graphs"), Blueprint->FunctionGraphs.Num());
    Data->SetNumberField(TEXT("num_macro_graphs"), Blueprint->MacroGraphs.Num());
    Data->SetNumberField(TEXT("num_variables"), Blueprint->NewVariables.Num());

    TArray<TSharedPtr<FJsonValue>> InterfacesJson;
    for (const FBPInterfaceDescription& Interface : Blueprint->ImplementedInterfaces)
    {
        if (Interface.Interface)
        {
            InterfacesJson.Add(MakeShared<FJsonValueString>(Interface.Interface->GetPathName()));
        }
    }
    Data->SetArrayField(TEXT("interfaces"), InterfacesJson);

    if (Blueprint->GeneratedClass)
    {
        Data->SetStringField(TEXT("generated_class"), Blueprint->GeneratedClass->GetPathName());
    }
    return FUnrealMCPCommonUtils::CreateSuccessResponse(Data);
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::WidgetToJson(UWidget* Widget)
{
    TSharedPtr<FJsonObject> WidgetJson = MakeShared<FJsonObject>();
    WidgetJson->SetStringField(TEXT("name"), Widget->GetName());
    WidgetJson->SetStringField(TEXT("class"), Widget->GetClass()->GetName());
    WidgetJson->SetBoolField(TEXT("is_variable"), Widget->bIsVariable);

    if (Widget->Slot)
    {
        WidgetJson->SetStringField(TEXT("slot_class"), Widget->Slot->GetClass()->GetName());
        if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Widget->Slot))
        {
            const FMargin Offsets = CanvasSlot->GetOffsets();
            TSharedPtr<FJsonObject> OffsetsJson = MakeShared<FJsonObject>();
            OffsetsJson->SetNumberField(TEXT("left"), Offsets.Left);
            OffsetsJson->SetNumberField(TEXT("top"), Offsets.Top);
            OffsetsJson->SetNumberField(TEXT("right"), Offsets.Right);
            OffsetsJson->SetNumberField(TEXT("bottom"), Offsets.Bottom);
            WidgetJson->SetObjectField(TEXT("offsets"), OffsetsJson);

            const FAnchors Anchors = CanvasSlot->GetAnchors();
            TSharedPtr<FJsonObject> AnchorsJson = MakeShared<FJsonObject>();
            TArray<TSharedPtr<FJsonValue>> Min = { MakeShared<FJsonValueNumber>(Anchors.Minimum.X), MakeShared<FJsonValueNumber>(Anchors.Minimum.Y) };
            TArray<TSharedPtr<FJsonValue>> Max = { MakeShared<FJsonValueNumber>(Anchors.Maximum.X), MakeShared<FJsonValueNumber>(Anchors.Maximum.Y) };
            AnchorsJson->SetArrayField(TEXT("min"), Min);
            AnchorsJson->SetArrayField(TEXT("max"), Max);
            WidgetJson->SetObjectField(TEXT("anchors"), AnchorsJson);
            WidgetJson->SetNumberField(TEXT("zorder"), CanvasSlot->GetZOrder());
        }
    }

    if (UPanelWidget* Panel = Cast<UPanelWidget>(Widget))
    {
        TArray<TSharedPtr<FJsonValue>> ChildrenJson;
        for (int32 i = 0; i < Panel->GetChildrenCount(); ++i)
        {
            if (UWidget* Child = Panel->GetChildAt(i))
            {
                ChildrenJson.Add(MakeShared<FJsonValueObject>(WidgetToJson(Child)));
            }
        }
        WidgetJson->SetArrayField(TEXT("children"), ChildrenJson);
    }
    return WidgetJson;
}

TSharedPtr<FJsonObject> FUnrealMCPBlueprintReadCommands::HandleGetWidgetTree(const TSharedPtr<FJsonObject>& Params)
{
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    UBlueprint* Blueprint = FUnrealMCPCommonUtils::FindBlueprint(BlueprintName);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    UWidgetBlueprint* WidgetBlueprint = Cast<UWidgetBlueprint>(Blueprint);
    if (!WidgetBlueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Not a Widget Blueprint: %s"), *BlueprintName));
    }

    TSharedPtr<FJsonObject> Data = MakeShared<FJsonObject>();
    Data->SetStringField(TEXT("blueprint"), WidgetBlueprint->GetPathName());
    if (WidgetBlueprint->WidgetTree && WidgetBlueprint->WidgetTree->RootWidget)
    {
        Data->SetObjectField(TEXT("root"), WidgetToJson(WidgetBlueprint->WidgetTree->RootWidget));
    }
    else
    {
        Data->SetStringField(TEXT("root"), TEXT("None"));
    }
    return FUnrealMCPCommonUtils::CreateSuccessResponse(Data);
}
