#include "Commands/UnrealMCPEditorCommands.h"
#include "Commands/UnrealMCPCommonUtils.h"
#include "Editor.h"
#include "EditorViewportClient.h"
#include "LevelEditorViewport.h"
#include "ImageUtils.h"
#include "HighResScreenshot.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "GameFramework/Actor.h"
#include "Engine/Selection.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "EditorSubsystem.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "FileHelpers.h"
#include "Engine/TextureRenderTarget2D.h"
#include "UnrealClient.h"
#include "PlayInEditorDataTypes.h"
#include "Editor/EditorEngine.h"
#include "UObject/StructOnScope.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraTypes.h"
#include "UnrealMCPLogCapture.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "IAssetTools.h"
#include "AssetToolsModule.h"
#include "ObjectTools.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/CompilerResultsLog.h"

FUnrealMCPEditorCommands::FUnrealMCPEditorCommands()
{
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleCommand(const FString& CommandType, const TSharedPtr<FJsonObject>& Params)
{
    // Actor manipulation commands
    if (CommandType == TEXT("get_actors_in_level"))
    {
        return HandleGetActorsInLevel(Params);
    }
    else if (CommandType == TEXT("find_actors_by_name"))
    {
        return HandleFindActorsByName(Params);
    }
    else if (CommandType == TEXT("spawn_actor") || CommandType == TEXT("create_actor"))
    {
        if (CommandType == TEXT("create_actor"))
        {
            UE_LOG(LogTemp, Warning, TEXT("'create_actor' command is deprecated and will be removed in a future version. Please use 'spawn_actor' instead."));
        }
        return HandleSpawnActor(Params);
    }
    else if (CommandType == TEXT("delete_actor"))
    {
        return HandleDeleteActor(Params);
    }
    else if (CommandType == TEXT("set_actor_transform"))
    {
        return HandleSetActorTransform(Params);
    }
    else if (CommandType == TEXT("get_actor_properties"))
    {
        return HandleGetActorProperties(Params);
    }
    else if (CommandType == TEXT("set_actor_property"))
    {
        return HandleSetActorProperty(Params);
    }
    // Blueprint actor spawning
    else if (CommandType == TEXT("spawn_blueprint_actor"))
    {
        return HandleSpawnBlueprintActor(Params);
    }
    // Editor viewport commands
    else if (CommandType == TEXT("focus_viewport"))
    {
        return HandleFocusViewport(Params);
    }
    else if (CommandType == TEXT("take_screenshot"))
    {
        return HandleTakeScreenshot(Params);
    }
    // Asset management commands
    else if (CommandType == TEXT("save_all_dirty"))
    {
        return HandleSaveAllDirty(Params);
    }
    else if (CommandType == TEXT("set_render_target_size"))
    {
        return HandleSetRenderTargetSize(Params);
    }
    // Validation / automation commands
    else if (CommandType == TEXT("get_editor_status"))
    {
        return HandleGetEditorStatus(Params);
    }
    else if (CommandType == TEXT("execute_console_command"))
    {
        return HandleExecuteConsoleCommand(Params);
    }
    else if (CommandType == TEXT("start_pie"))
    {
        return HandleStartPIE(Params);
    }
    else if (CommandType == TEXT("stop_pie"))
    {
        return HandleStopPIE(Params);
    }
    else if (CommandType == TEXT("simulate_input"))
    {
        return HandleSimulateInput(Params);
    }
    else if (CommandType == TEXT("call_function_on_actor"))
    {
        return HandleCallFunctionOnActor(Params);
    }
    // Diagnostics / repair commands
    else if (CommandType == TEXT("get_actor_components"))
    {
        return HandleGetActorComponents(Params);
    }
    else if (CommandType == TEXT("set_actor_component_transform"))
    {
        return HandleSetActorComponentTransform(Params);
    }
    // Undo / redo
    else if (CommandType == TEXT("editor_undo"))
    {
        return HandleEditorUndo(Params);
    }
    else if (CommandType == TEXT("editor_redo"))
    {
        return HandleEditorRedo(Params);
    }
    else if (CommandType == TEXT("get_output_log"))
    {
        return HandleGetOutputLog(Params);
    }
    else if (CommandType == TEXT("list_assets"))
    {
        return HandleListAssets(Params);
    }
    else if (CommandType == TEXT("delete_asset"))
    {
        return HandleDeleteAsset(Params);
    }
    else if (CommandType == TEXT("duplicate_asset"))
    {
        return HandleDuplicateAsset(Params);
    }
    else if (CommandType == TEXT("rename_asset"))
    {
        return HandleRenameAsset(Params);
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown editor command: %s"), *CommandType));
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleGetActorsInLevel(const TSharedPtr<FJsonObject>& Params)
{
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    TArray<TSharedPtr<FJsonValue>> ActorArray;
    for (AActor* Actor : AllActors)
    {
        if (Actor)
        {
            ActorArray.Add(FUnrealMCPCommonUtils::ActorToJson(Actor));
        }
    }
    
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("actors"), ActorArray);
    
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleFindActorsByName(const TSharedPtr<FJsonObject>& Params)
{
    FString Pattern;
    if (!Params->TryGetStringField(TEXT("pattern"), Pattern))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'pattern' parameter"));
    }
    
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    TArray<TSharedPtr<FJsonValue>> MatchingActors;
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName().Contains(Pattern))
        {
            MatchingActors.Add(FUnrealMCPCommonUtils::ActorToJson(Actor));
        }
    }
    
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("actors"), MatchingActors);
    
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSpawnActor(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString ActorType;
    if (!Params->TryGetStringField(TEXT("type"), ActorType))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'type' parameter"));
    }

    // Get actor name (required parameter)
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Get optional transform parameters
    FVector Location(0.0f, 0.0f, 0.0f);
    FRotator Rotation(0.0f, 0.0f, 0.0f);
    FVector Scale(1.0f, 1.0f, 1.0f);

    if (Params->HasField(TEXT("location")))
    {
        Location = FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location"));
    }
    if (Params->HasField(TEXT("rotation")))
    {
        Rotation = FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"));
    }
    if (Params->HasField(TEXT("scale")))
    {
        Scale = FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("scale"));
    }

    // Create the actor based on type
    AActor* NewActor = nullptr;
    UWorld* World = GEditor->GetEditorWorldContext().World();

    if (!World)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get editor world"));
    }

    // Check if an actor with this name already exists
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(World, AActor::StaticClass(), AllActors);
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor with name '%s' already exists"), *ActorName));
        }
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.Name = *ActorName;

    if (ActorType == TEXT("StaticMeshActor"))
    {
        NewActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("PointLight"))
    {
        NewActor = World->SpawnActor<APointLight>(APointLight::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("SpotLight"))
    {
        NewActor = World->SpawnActor<ASpotLight>(ASpotLight::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("DirectionalLight"))
    {
        NewActor = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), Location, Rotation, SpawnParams);
    }
    else if (ActorType == TEXT("CameraActor"))
    {
        NewActor = World->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Location, Rotation, SpawnParams);
    }
    else
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown actor type: %s"), *ActorType));
    }

    if (NewActor)
    {
        // Set scale (since SpawnActor only takes location and rotation)
        FTransform Transform = NewActor->GetTransform();
        Transform.SetScale3D(Scale);
        NewActor->SetActorTransform(Transform);

        // Return the created actor's details
        return FUnrealMCPCommonUtils::ActorToJsonObject(NewActor, true);
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to create actor"));
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleDeleteActor(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            // Store actor info before deletion for the response
            TSharedPtr<FJsonObject> ActorInfo = FUnrealMCPCommonUtils::ActorToJsonObject(Actor);
            
            // Delete the actor
            Actor->Destroy();
            
            TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
            ResultObj->SetObjectField(TEXT("deleted_actor"), ActorInfo);
            return ResultObj;
        }
    }
    
    return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSetActorTransform(const TSharedPtr<FJsonObject>& Params)
{
    // Get actor name
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Find the actor
    AActor* TargetActor = nullptr;
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            TargetActor = Actor;
            break;
        }
    }

    if (!TargetActor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    // Get transform parameters
    FTransform NewTransform = TargetActor->GetTransform();

    if (Params->HasField(TEXT("location")))
    {
        NewTransform.SetLocation(FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location")));
    }
    if (Params->HasField(TEXT("rotation")))
    {
        NewTransform.SetRotation(FQuat(FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"))));
    }
    if (Params->HasField(TEXT("scale")))
    {
        NewTransform.SetScale3D(FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("scale")));
    }

    // Set the new transform
    TargetActor->SetActorTransform(NewTransform);

    // Return updated actor info
    return FUnrealMCPCommonUtils::ActorToJsonObject(TargetActor, true);
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleGetActorProperties(const TSharedPtr<FJsonObject>& Params)
{
    // Get actor name
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Find the actor
    AActor* TargetActor = nullptr;
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            TargetActor = Actor;
            break;
        }
    }

    if (!TargetActor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    // Always return detailed properties for this command
    return FUnrealMCPCommonUtils::ActorToJsonObject(TargetActor, true);
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSetActorProperty(const TSharedPtr<FJsonObject>& Params)
{
    // Get actor name
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    // Find the actor
    AActor* TargetActor = nullptr;
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            TargetActor = Actor;
            break;
        }
    }

    if (!TargetActor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    // Get property name
    FString PropertyName;
    if (!Params->TryGetStringField(TEXT("property_name"), PropertyName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_name' parameter"));
    }

    // Get property value
    if (!Params->HasField(TEXT("property_value")))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'property_value' parameter"));
    }
    
    TSharedPtr<FJsonValue> PropertyValue = Params->Values.FindRef(TEXT("property_value"));
    
    // Set the property using our utility function
    FString ErrorMessage;
    if (FUnrealMCPCommonUtils::SetObjectProperty(TargetActor, PropertyName, PropertyValue, ErrorMessage))
    {
        // Property set successfully
        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetStringField(TEXT("actor"), ActorName);
        ResultObj->SetStringField(TEXT("property"), PropertyName);
        ResultObj->SetBoolField(TEXT("success"), true);
        
        // Also include the full actor details
        ResultObj->SetObjectField(TEXT("actor_details"), FUnrealMCPCommonUtils::ActorToJsonObject(TargetActor, true));
        return ResultObj;
    }
    else
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(ErrorMessage);
    }
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSpawnBlueprintActor(const TSharedPtr<FJsonObject>& Params)
{
    // Get required parameters
    FString BlueprintName;
    if (!Params->TryGetStringField(TEXT("blueprint_name"), BlueprintName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'blueprint_name' parameter"));
    }

    FString ActorName;
    if (!Params->TryGetStringField(TEXT("actor_name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'actor_name' parameter"));
    }

    // Find the blueprint
    if (BlueprintName.IsEmpty())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Blueprint name is empty"));
    }

    FString Root      = TEXT("/Game/Blueprints/");
    FString AssetPath = Root + BlueprintName;

    if (!FPackageName::DoesPackageExist(AssetPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint '%s' not found – it must reside under /Game/Blueprints"), *BlueprintName));
    }

    UBlueprint* Blueprint = LoadObject<UBlueprint>(nullptr, *AssetPath);
    if (!Blueprint)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Blueprint not found: %s"), *BlueprintName));
    }

    // Get transform parameters
    FVector Location(0.0f, 0.0f, 0.0f);
    FRotator Rotation(0.0f, 0.0f, 0.0f);
    FVector Scale(1.0f, 1.0f, 1.0f);

    if (Params->HasField(TEXT("location")))
    {
        Location = FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location"));
    }
    if (Params->HasField(TEXT("rotation")))
    {
        Rotation = FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("rotation"));
    }
    if (Params->HasField(TEXT("scale")))
    {
        Scale = FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("scale"));
    }

    // Spawn the actor
    UWorld* World = GEditor->GetEditorWorldContext().World();
    if (!World)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get editor world"));
    }

    FTransform SpawnTransform;
    SpawnTransform.SetLocation(Location);
    SpawnTransform.SetRotation(FQuat(Rotation));
    SpawnTransform.SetScale3D(Scale);

    FActorSpawnParameters SpawnParams;
    SpawnParams.Name = *ActorName;

    AActor* NewActor = World->SpawnActor<AActor>(Blueprint->GeneratedClass, SpawnTransform, SpawnParams);
    if (NewActor)
    {
        return FUnrealMCPCommonUtils::ActorToJsonObject(NewActor, true);
    }

    return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to spawn blueprint actor"));
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleFocusViewport(const TSharedPtr<FJsonObject>& Params)
{
    // Get target actor name if provided
    FString TargetActorName;
    bool HasTargetActor = Params->TryGetStringField(TEXT("target"), TargetActorName);

    // Get location if provided
    FVector Location(0.0f, 0.0f, 0.0f);
    bool HasLocation = false;
    if (Params->HasField(TEXT("location")))
    {
        Location = FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("location"));
        HasLocation = true;
    }

    // Get distance
    float Distance = 1000.0f;
    if (Params->HasField(TEXT("distance")))
    {
        Distance = Params->GetNumberField(TEXT("distance"));
    }

    // Get orientation if provided
    FRotator Orientation(0.0f, 0.0f, 0.0f);
    bool HasOrientation = false;
    if (Params->HasField(TEXT("orientation")))
    {
        Orientation = FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("orientation"));
        HasOrientation = true;
    }

    // Get the active viewport
    FLevelEditorViewportClient* ViewportClient = (FLevelEditorViewportClient*)GEditor->GetActiveViewport()->GetClient();
    if (!ViewportClient)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to get active viewport"));
    }

    // If we have a target actor, focus on it
    if (HasTargetActor)
    {
        // Find the actor
        AActor* TargetActor = nullptr;
        TArray<AActor*> AllActors;
        UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
        
        for (AActor* Actor : AllActors)
        {
            if (Actor && Actor->GetName() == TargetActorName)
            {
                TargetActor = Actor;
                break;
            }
        }

        if (!TargetActor)
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *TargetActorName));
        }

        // Focus on the actor
        ViewportClient->SetViewLocation(TargetActor->GetActorLocation() - FVector(Distance, 0.0f, 0.0f));
    }
    // Otherwise use the provided location
    else if (HasLocation)
    {
        ViewportClient->SetViewLocation(Location - FVector(Distance, 0.0f, 0.0f));
    }
    else
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Either 'target' or 'location' must be provided"));
    }

    // Set orientation if provided
    if (HasOrientation)
    {
        ViewportClient->SetViewRotation(Orientation);
    }

    // Force viewport to redraw
    ViewportClient->Invalidate();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("success"), true);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleTakeScreenshot(const TSharedPtr<FJsonObject>& Params)
{
    FString FilePath;
    if (!Params->TryGetStringField(TEXT("filepath"), FilePath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'filepath' parameter"));
    }
    if (!FilePath.EndsWith(TEXT(".png")))
    {
        FilePath += TEXT(".png");
    }

    bool bShowUI = false;
    Params->TryGetBoolField(TEXT("show_ui"), bShowUI);

    const bool bPIEActive = GEditor && GEditor->PlayWorld != nullptr;

    bool bViewApplied = false;
    FString ViewNote;

    if (!bPIEActive)
    {
        // Editor-mode capture: the active level editor viewport is captured.
        // Optionally re-aim it at a camera actor or an explicit view before requesting.
        FVector ViewLocation(0.0f, 0.0f, 0.0f);
        FRotator ViewRotation(0.0f, 0.0f, 0.0f);
        bool bHasView = false;

        FString CameraActorName;
        if (Params->TryGetStringField(TEXT("camera_actor"), CameraActorName) && !CameraActorName.IsEmpty())
        {
            AActor* CameraActor = FindActorByNameLocal(CameraActorName);
            if (!CameraActor)
            {
                return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("camera_actor not found: %s"), *CameraActorName));
            }
            ViewLocation = CameraActor->GetActorLocation();
            ViewRotation = CameraActor->GetActorRotation();
            bHasView = true;
        }
        else if (Params->HasField(TEXT("view_location")))
        {
            ViewLocation = FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("view_location"));
            if (Params->HasField(TEXT("view_orientation")))
            {
                ViewRotation = FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("view_orientation"));
            }
            bHasView = true;
        }

        if (bHasView)
        {
            if (GEditor && GEditor->GetActiveViewport() && GEditor->GetActiveViewport()->GetClient())
            {
                FLevelEditorViewportClient* ViewportClient = (FLevelEditorViewportClient*)GEditor->GetActiveViewport()->GetClient();
                ViewportClient->SetViewLocation(ViewLocation);
                ViewportClient->SetViewRotation(ViewRotation);
                ViewportClient->Invalidate();
                bViewApplied = true;
                ViewNote = TEXT("editor viewport re-aimed; view stays moved until you focus it again");
            }
        }
    }
    else
    {
        ViewNote = TEXT("PIE active: the game viewport is captured as-is; camera_actor/view_location are ignored");
    }

    // Create the target directory (the screenshot system will not)
    const FString Dir = FPaths::GetPath(FilePath);
    if (!Dir.IsEmpty())
    {
        IFileManager::Get().MakeDirectory(*Dir, true);
    }

    // Async capture on the next viewport draw; bAddFilenameSuffix=false keeps the exact path.
    // While PIE is running, the game viewport is captured instead of the editor viewport.
    FScreenshotRequest::RequestScreenshot(FilePath, bShowUI, /*bAddFilenameSuffix=*/false);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("requested"), true);
    ResultObj->SetStringField(TEXT("filepath"), FilePath);
    ResultObj->SetBoolField(TEXT("view_applied"), bViewApplied);
    ResultObj->SetBoolField(TEXT("pie_active"), bPIEActive);
    if (!ViewNote.IsEmpty())
    {
        ResultObj->SetStringField(TEXT("note"), ViewNote);
    }
    ResultObj->SetBoolField(TEXT("pending"), FScreenshotRequest::IsScreenshotRequested());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSaveAllDirty(const TSharedPtr<FJsonObject>& Params)
{
    // Save every dirty package (levels and content) without prompting
    const bool bSaved = UEditorLoadingAndSavingUtils::SaveDirtyPackages(
        /*bSaveMapPackages=*/true,
        /*bSaveContentPackages=*/true);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("saved"), bSaved);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSetRenderTargetSize(const TSharedPtr<FJsonObject>& Params)
{
    FString AssetPath;
    if (!Params->TryGetStringField(TEXT("asset_path"), AssetPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'asset_path' parameter"));
    }

    int32 SizeX = 0, SizeY = 0;
    if (!Params->TryGetNumberField(TEXT("size_x"), SizeX) || !Params->TryGetNumberField(TEXT("size_y"), SizeY))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'size_x'/'size_y' parameter"));
    }
    if (SizeX <= 0 || SizeY <= 0 || SizeX > 8192 || SizeY > 8192)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("size_x/size_y must be in 1..8192"));
    }

    // Accept "/Game/Foo/Bar" or "/Game/Foo/Bar.Bar"
    FString ObjectPath = AssetPath;
    if (!ObjectPath.Contains(TEXT(".")))
    {
        ObjectPath += TEXT(".") + FPackageName::GetShortName(AssetPath);
    }

    UTextureRenderTarget2D* RT = LoadObject<UTextureRenderTarget2D>(nullptr, *ObjectPath);
    if (!RT)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Render target not found: %s"), *ObjectPath));
    }

    const int32 OldX = RT->SizeX;
    const int32 OldY = RT->SizeY;

    RT->Modify();
    RT->SizeX = SizeX;
    RT->SizeY = SizeY;
    RT->UpdateResource();
    RT->MarkPackageDirty();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("asset_path"), ObjectPath);
    ResultObj->SetNumberField(TEXT("old_size_x"), OldX);
    ResultObj->SetNumberField(TEXT("old_size_y"), OldY);
    ResultObj->SetNumberField(TEXT("size_x"), SizeX);
    ResultObj->SetNumberField(TEXT("size_y"), SizeY);
    return ResultObj;
}

// ---------------------------------------------------------------------------
// Validation / automation commands
// ---------------------------------------------------------------------------

AActor* FUnrealMCPEditorCommands::FindActorByNameLocal(const FString& ActorName)
{
    if (ActorName.IsEmpty())
    {
        return nullptr;
    }
    TArray<AActor*> AllActors;
    UGameplayStatics::GetAllActorsOfClass(GWorld, AActor::StaticClass(), AllActors);
    for (AActor* Actor : AllActors)
    {
        if (Actor && Actor->GetName() == ActorName)
        {
            return Actor;
        }
    }
    return nullptr;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleGetEditorStatus(const TSharedPtr<FJsonObject>& Params)
{
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetNumberField(TEXT("pid"), static_cast<double>(FPlatformProcess::GetCurrentProcessId()));
    ResultObj->SetStringField(TEXT("project"), FApp::GetProjectName());

    const bool bPIEActive = GEditor && GEditor->PlayWorld != nullptr;
    ResultObj->SetBoolField(TEXT("pie_active"), bPIEActive);

    if (GEditor)
    {
        if (UWorld* EditorWorld = GEditor->GetEditorWorldContext().World())
        {
            ResultObj->SetStringField(TEXT("current_level"), EditorWorld->GetMapName());
        }
        if (bPIEActive)
        {
            if (const FWorldContext* PIEContext = GEditor->GetPIEWorldContext())
            {
                if (UWorld* PIEWorld = PIEContext->World())
                {
                    ResultObj->SetStringField(TEXT("pie_world"), PIEWorld->GetMapName());
                }
            }
        }
    }

    ResultObj->SetBoolField(TEXT("screenshot_pending"), FScreenshotRequest::IsScreenshotRequested());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleExecuteConsoleCommand(const TSharedPtr<FJsonObject>& Params)
{
    FString Command;
    if (!Params->TryGetStringField(TEXT("command"), Command) || Command.IsEmpty())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'command' parameter"));
    }

    const bool bPIEActive = GEditor && GEditor->PlayWorld != nullptr;

    // Route to the PIE world while playing, otherwise the editor world
    UWorld* TargetWorld = GWorld;
    if (bPIEActive && GEditor)
    {
        if (const FWorldContext* PIEContext = GEditor->GetPIEWorldContext())
        {
            if (UWorld* PIEWorld = PIEContext->World())
            {
                TargetWorld = PIEWorld;
            }
        }
    }

    bool bRecognized = false;
    if (GEditor)
    {
        bRecognized = GEditor->Exec(TargetWorld, *Command, *GLog);
    }
    if (!bRecognized && GEngine)
    {
        bRecognized = GEngine->Exec(TargetWorld, *Command, *GLog);
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("command"), Command);
    ResultObj->SetBoolField(TEXT("executed"), true);
    ResultObj->SetBoolField(TEXT("recognized"), bRecognized);
    ResultObj->SetBoolField(TEXT("pie_active"), bPIEActive);
    if (!bRecognized)
    {
        ResultObj->SetStringField(TEXT("note"), TEXT("Command was passed to Exec but was not recognized by any handler. Check the editor log for output."));
    }
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleStartPIE(const TSharedPtr<FJsonObject>& Params)
{
    if (!GEditor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Editor is not available"));
    }
    if (GEditor->PlayWorld)
    {
        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetBoolField(TEXT("already_running"), true);
        return ResultObj;
    }

    FRequestPlaySessionParams PlayParams;
    GEditor->RequestPlaySession(PlayParams);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("requested"), true);
    ResultObj->SetStringField(TEXT("note"), TEXT("PIE start is async: poll get_editor_status until pie_active is true"));
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleStopPIE(const TSharedPtr<FJsonObject>& Params)
{
    if (!GEditor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Editor is not available"));
    }
    if (!GEditor->PlayWorld)
    {
        TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
        ResultObj->SetBoolField(TEXT("already_stopped"), true);
        return ResultObj;
    }

    GEditor->RequestEndPlayMap();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("requested"), true);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSimulateInput(const TSharedPtr<FJsonObject>& Params)
{
    FString KeyName;
    if (!Params->TryGetStringField(TEXT("key"), KeyName) || KeyName.IsEmpty())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'key' parameter (e.g. 'SpaceBar', 'W', 'LeftMouseButton')"));
    }

    FString Action = TEXT("pressed");
    Params->TryGetStringField(TEXT("action"), Action);
    const EInputEvent Event = Action.Equals(TEXT("released"), ESearchCase::IgnoreCase) ? IE_Released : IE_Pressed;

    if (!(GEditor && GEditor->PlayWorld))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("PIE is not active: simulate_input requires a running play session (start_pie first)"));
    }

    // Resolve the play-session game viewport, not the editor one
    UGameViewportClient* GameViewportClient = nullptr;
    if (const FWorldContext* PIEContext = GEditor->GetPIEWorldContext())
    {
        GameViewportClient = PIEContext->GameViewport;
    }
    if (!GameViewportClient && GEngine)
    {
        GameViewportClient = GEngine->GameViewport;
    }
    if (!GameViewportClient || !GameViewportClient->Viewport)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Failed to resolve the PIE game viewport"));
    }

    const FKey Key(*KeyName);
    if (!Key.IsValid())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown key: '%s' (use EKeys names like SpaceBar, W, LeftMouseButton)"), *KeyName));
    }

    FInputDeviceId DeviceId = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
    FInputKeyEventArgs Args(GameViewportClient->Viewport, DeviceId, Key, Event, FPlatformTime::Cycles());
    const bool bHandled = GameViewportClient->InputKey(Args);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("key"), KeyName);
    ResultObj->SetStringField(TEXT("action"), Action);
    ResultObj->SetBoolField(TEXT("handled"), bHandled);
    return ResultObj;
}

// Fill a single function parameter from a JSON value. Returns false with OutError on type mismatch.
static bool SetFunctionParmFromJson(const FProperty* Prop, uint8* DataPtr, const TSharedPtr<FJsonValue>& Value, FString& OutError)
{
    if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(Prop))
    {
        BoolProp->SetPropertyValue(DataPtr, Value->AsBool());
        return true;
    }
    if (const FNumericProperty* NumProp = CastField<FNumericProperty>(Prop))
    {
        if (NumProp->IsInteger())
        {
            NumProp->SetIntPropertyValue(DataPtr, static_cast<int64>(Value->AsNumber()));
        }
        else
        {
            NumProp->SetFloatingPointPropertyValue(DataPtr, Value->AsNumber());
        }
        return true;
    }
    if (const FStrProperty* StrProp = CastField<FStrProperty>(Prop))
    {
        StrProp->SetPropertyValue(DataPtr, Value->AsString());
        return true;
    }
    if (const FNameProperty* NameProp = CastField<FNameProperty>(Prop))
    {
        NameProp->SetPropertyValue(DataPtr, FName(*Value->AsString()));
        return true;
    }
    if (const FTextProperty* TextProp = CastField<FTextProperty>(Prop))
    {
        TextProp->SetPropertyValue(DataPtr, FText::FromString(Value->AsString()));
        return true;
    }
    if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop))
    {
        if (const UEnum* EnumDef = ByteProp->GetIntPropertyEnum())
        {
            uint8 EnumValue = 0;
            if (Value->Type == EJson::Number)
            {
                EnumValue = static_cast<uint8>(Value->AsNumber());
            }
            else
            {
                FString EnumName = Value->AsString();
                if (EnumName.Contains(TEXT("::")))
                {
                    EnumName.Split(TEXT("::"), nullptr, &EnumName);
                }
                const int64 Parsed = EnumDef->GetValueByNameString(EnumName);
                if (Parsed == INDEX_NONE)
                {
                    OutError = FString::Printf(TEXT("Unknown enum value '%s' for parameter '%s'"), *Value->AsString(), *Prop->GetName());
                    return false;
                }
                EnumValue = static_cast<uint8>(Parsed);
            }
            ByteProp->SetPropertyValue(DataPtr, EnumValue);
            return true;
        }
        ByteProp->SetPropertyValue(DataPtr, static_cast<uint8>(Value->AsNumber()));
        return true;
    }
    if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop))
    {
        const FNumericProperty* Underlying = EnumProp->GetUnderlyingProperty();
        int64 EnumValue = INDEX_NONE;
        if (Value->Type == EJson::Number)
        {
            EnumValue = static_cast<int64>(Value->AsNumber());
        }
        else
        {
            FString EnumName = Value->AsString();
            if (EnumName.Contains(TEXT("::")))
            {
                EnumName.Split(TEXT("::"), nullptr, &EnumName);
            }
            EnumValue = EnumProp->GetEnum()->GetValueByNameString(EnumName);
            if (EnumValue == INDEX_NONE)
            {
                OutError = FString::Printf(TEXT("Unknown enum value '%s' for parameter '%s'"), *Value->AsString(), *Prop->GetName());
                return false;
            }
        }
        Underlying->SetIntPropertyValue(DataPtr, EnumValue);
        return true;
    }
    if (const FObjectProperty* ObjProp = CastField<FObjectProperty>(Prop))
    {
        const FString ObjectRef = Value->AsString();
        UObject* Object = nullptr;
        if (ObjectRef.StartsWith(TEXT("/")))
        {
            Object = StaticLoadObject(UObject::StaticClass(), nullptr, *ObjectRef);
        }
        else if (!ObjectRef.IsEmpty())
        {
            Object = FUnrealMCPEditorCommands::FindActorByNameLocal(ObjectRef);
        }
        if (!Object)
        {
            OutError = FString::Printf(TEXT("Could not resolve object '%s' for parameter '%s' (use an actor name or an asset path)"), *ObjectRef, *Prop->GetName());
            return false;
        }
        if (!Object->IsA(ObjProp->PropertyClass))
        {
            OutError = FString::Printf(TEXT("Object '%s' is not of class '%s'"), *ObjectRef, *ObjProp->PropertyClass->GetName());
            return false;
        }
        ObjProp->SetObjectPropertyValue(DataPtr, Object);
        return true;
    }
    if (const FStructProperty* StructProp = CastField<FStructProperty>(Prop))
    {
        const UScriptStruct* Struct = StructProp->Struct;
        if (Struct == TBaseStructure<FVector>::Get())
        {
            if (Value->Type == EJson::Array)
            {
                const TArray<TSharedPtr<FJsonValue>>* ArrayValue;
                if (Value->TryGetArray(ArrayValue) && ArrayValue->Num() == 3)
                {
                    FVector Vec;
                    Vec.X = (float)(*ArrayValue)[0]->AsNumber();
                    Vec.Y = (float)(*ArrayValue)[1]->AsNumber();
                    Vec.Z = (float)(*ArrayValue)[2]->AsNumber();
                    Struct->CopyScriptStruct(DataPtr, &Vec);
                    return true;
                }
            }
            else
            {
                FVector Vec;
                if (Vec.InitFromString(*Value->AsString()))
                {
                    Struct->CopyScriptStruct(DataPtr, &Vec);
                    return true;
                }
            }
            OutError = FString::Printf(TEXT("Could not parse FVector for parameter '%s'"), *Prop->GetName());
            return false;
        }
        if (Struct == TBaseStructure<FRotator>::Get())
        {
            FRotator Rot;
            if (Value->Type == EJson::Array)
            {
                const TArray<TSharedPtr<FJsonValue>>* ArrayValue;
                if (Value->TryGetArray(ArrayValue) && ArrayValue->Num() == 3)
                {
                    Rot.Pitch = (float)(*ArrayValue)[0]->AsNumber();
                    Rot.Yaw = (float)(*ArrayValue)[1]->AsNumber();
                    Rot.Roll = (float)(*ArrayValue)[2]->AsNumber();
                    Struct->CopyScriptStruct(DataPtr, &Rot);
                    return true;
                }
            }
            else if (Rot.InitFromString(*Value->AsString()))
            {
                Struct->CopyScriptStruct(DataPtr, &Rot);
                return true;
            }
            OutError = FString::Printf(TEXT("Could not parse FRotator for parameter '%s'"), *Prop->GetName());
            return false;
        }
        // Generic struct: try ImportText from a string
        if (Value->Type == EJson::String && StructProp->ImportText_Direct(*Value->AsString(), DataPtr, nullptr, PPF_None, GWarn) != nullptr)
        {
            return true;
        }
        OutError = FString::Printf(TEXT("Unsupported struct type '%s' for parameter '%s'"), *Struct->GetName(), *Prop->GetName());
        return false;
    }

    OutError = FString::Printf(TEXT("Unsupported parameter type '%s' for parameter '%s'"), *Prop->GetClass()->GetName(), *Prop->GetName());
    return false;
}

static TSharedPtr<FJsonValue> ParmValueToJson(const FProperty* Prop, const uint8* DataPtr)
{
    if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(Prop))
    {
        return MakeShared<FJsonValueBoolean>(BoolProp->GetPropertyValue(DataPtr));
    }
    if (const FNumericProperty* NumProp = CastField<FNumericProperty>(Prop))
    {
        if (NumProp->IsInteger())
        {
            return MakeShared<FJsonValueNumber>(static_cast<double>(NumProp->GetSignedIntPropertyValue(DataPtr)));
        }
        return MakeShared<FJsonValueNumber>(NumProp->GetFloatingPointPropertyValue(DataPtr));
    }
    if (const FStrProperty* StrProp = CastField<FStrProperty>(Prop))
    {
        return MakeShared<FJsonValueString>(StrProp->GetPropertyValue(DataPtr));
    }
    if (const FNameProperty* NameProp = CastField<FNameProperty>(Prop))
    {
        return MakeShared<FJsonValueString>(NameProp->GetPropertyValue(DataPtr).ToString());
    }
    if (const FByteProperty* ByteProp = CastField<FByteProperty>(Prop))
    {
        if (const UEnum* EnumDef = ByteProp->GetIntPropertyEnum())
        {
            return MakeShared<FJsonValueString>(EnumDef->GetNameStringByValue(ByteProp->GetPropertyValue(DataPtr)));
        }
        return MakeShared<FJsonValueNumber>(static_cast<double>(ByteProp->GetPropertyValue(DataPtr)));
    }
    if (const FEnumProperty* EnumProp = CastField<FEnumProperty>(Prop))
    {
        return MakeShared<FJsonValueString>(EnumProp->GetEnum()->GetNameStringByValue(static_cast<int64>(EnumProp->GetUnderlyingProperty()->GetSignedIntPropertyValue(DataPtr))));
    }
    if (const FObjectProperty* ObjProp = CastField<FObjectProperty>(Prop))
    {
        UObject* Object = ObjProp->GetObjectPropertyValue(DataPtr);
        return MakeShared<FJsonValueString>(Object ? Object->GetName() : TEXT(""));
    }
    if (const FStructProperty* StructProp = CastField<FStructProperty>(Prop))
    {
        FString Out;
        StructProp->ExportText_Direct(Out, DataPtr, nullptr, nullptr, PPF_None);
        return MakeShared<FJsonValueString>(Out);
    }
    return MakeShared<FJsonValueString>(TEXT("<unsupported>"));
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleCallFunctionOnActor(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("actor_name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'actor_name' parameter"));
    }
    FString FunctionName;
    if (!Params->TryGetStringField(TEXT("function_name"), FunctionName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'function_name' parameter"));
    }

    AActor* TargetActor = FindActorByNameLocal(ActorName);
    if (!TargetActor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    UFunction* Function = TargetActor->FindFunction(FName(*FunctionName));
    if (!Function)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Function '%s' not found on actor '%s' (class '%s')"), *FunctionName, *ActorName, *TargetActor->GetClass()->GetName()));
    }
    if (Function->HasMetaData(TEXT("Latent")) || Function->HasMetaData(TEXT("LatentInfo")))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Function '%s' is latent and cannot be invoked synchronously"), *FunctionName));
    }

    // Collect caller-supplied parameter values
    TMap<FString, TSharedPtr<FJsonValue>> ParamValues;
    const TSharedPtr<FJsonObject>* ParamsObj;
    if (Params->TryGetObjectField(TEXT("params"), ParamsObj))
    {
        for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*ParamsObj)->Values)
        {
            ParamValues.Add(Pair.Key, Pair.Value);
        }
    }

    // Zero-initialized buffer: omitted parameters become zero/empty values, not Blueprint defaults
    FStructOnScope FuncParamScope(Function);
    uint8* Parms = FuncParamScope.GetStructMemory();

    for (TFieldIterator<FProperty> It(Function); It; ++It)
    {
        FProperty* Prop = *It;
        if (Prop->HasAnyPropertyFlags(CPF_ReturnParm))
        {
            continue;
        }
        const FString PropName = Prop->GetName();

        // Fill WorldContext meta parameters with the actor's world to avoid null derefs
        if (PropName == TEXT("WorldContext"))
        {
            if (const FObjectProperty* ObjProp = CastField<FObjectProperty>(Prop))
            {
                if (ObjProp->PropertyClass == UObject::StaticClass() ||
                    ObjProp->PropertyClass->IsChildOf(UWorld::StaticClass()))
                {
                    uint8* Dest = Parms + Prop->GetOffset_ForUFunction();
                    ObjProp->SetObjectPropertyValue(Dest, TargetActor->GetWorld());
                    continue;
                }
            }
        }

        const TSharedPtr<FJsonValue>* ValuePtr = ParamValues.Find(PropName);
        if (!ValuePtr || !ValuePtr->IsValid())
        {
            continue;
        }
        uint8* Dest = Parms + Prop->GetOffset_ForUFunction();
        FString Error;
        if (!SetFunctionParmFromJson(Prop, Dest, *ValuePtr, Error))
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(Error);
        }
    }

    TargetActor->ProcessEvent(Function, Parms);

    // Read back return value and out parameters
    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("actor"), ActorName);
    ResultObj->SetStringField(TEXT("function"), FunctionName);

    for (TFieldIterator<FProperty> It(Function); It; ++It)
    {
        FProperty* Prop = *It;
        if (!Prop->HasAnyPropertyFlags(CPF_ReturnParm | CPF_OutParm))
        {
            continue;
        }
        const uint8* Src = Parms + Prop->GetOffset_ForUFunction();
        const TSharedPtr<FJsonValue> OutValue = ParmValueToJson(Prop, Src);
        const FString OutName = Prop->HasAllPropertyFlags(CPF_ReturnParm) ? FString(TEXT("return_value")) : Prop->GetName();
        ResultObj->SetField(OutName, OutValue);
    }
    return ResultObj;
}

// ---------------------------------------------------------------------------
// Diagnostics / repair commands
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleGetActorComponents(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }

    AActor* TargetActor = FindActorByNameLocal(ActorName);
    if (!TargetActor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    FString ComponentFilter;
    Params->TryGetStringField(TEXT("component"), ComponentFilter);

    TArray<UActorComponent*> Components;
    TargetActor->GetComponents(Components);

    TArray<TSharedPtr<FJsonValue>> ComponentArray;
    for (UActorComponent* Component : Components)
    {
        if (!Component)
        {
            continue;
        }
        if (!ComponentFilter.IsEmpty() && !Component->GetName().Contains(ComponentFilter))
        {
            continue;
        }

        TSharedPtr<FJsonObject> CompObj = MakeShared<FJsonObject>();
        CompObj->SetStringField(TEXT("name"), Component->GetName());
        CompObj->SetStringField(TEXT("class"), Component->GetClass()->GetName());
        CompObj->SetBoolField(TEXT("registered"), Component->IsRegistered());

        if (const USceneComponent* SceneComp = Cast<USceneComponent>(Component))
        {
            const FVector RelLoc = SceneComp->GetRelativeLocation();
            const FRotator RelRot = SceneComp->GetRelativeRotation();
            const FVector RelScale = SceneComp->GetRelativeScale3D();
            TArray<TSharedPtr<FJsonValue>> LocArr;
            LocArr.Add(MakeShared<FJsonValueNumber>(RelLoc.X));
            LocArr.Add(MakeShared<FJsonValueNumber>(RelLoc.Y));
            LocArr.Add(MakeShared<FJsonValueNumber>(RelLoc.Z));
            CompObj->SetArrayField(TEXT("relative_location"), LocArr);
            TArray<TSharedPtr<FJsonValue>> RotArr;
            RotArr.Add(MakeShared<FJsonValueNumber>(RelRot.Pitch));
            RotArr.Add(MakeShared<FJsonValueNumber>(RelRot.Yaw));
            RotArr.Add(MakeShared<FJsonValueNumber>(RelRot.Roll));
            CompObj->SetArrayField(TEXT("relative_rotation"), RotArr);
            TArray<TSharedPtr<FJsonValue>> ScaleArr;
            ScaleArr.Add(MakeShared<FJsonValueNumber>(RelScale.X));
            ScaleArr.Add(MakeShared<FJsonValueNumber>(RelScale.Y));
            ScaleArr.Add(MakeShared<FJsonValueNumber>(RelScale.Z));
            CompObj->SetArrayField(TEXT("relative_scale"), ScaleArr);

            CompObj->SetBoolField(TEXT("visible"), SceneComp->IsVisible());
            CompObj->SetBoolField(TEXT("hidden_in_game"), SceneComp->bHiddenInGame);

            // Bounds are only meaningful for registered components
            const FBoxSphereBounds Bounds = SceneComp->Bounds;
            TArray<TSharedPtr<FJsonValue>> OriginArr;
            OriginArr.Add(MakeShared<FJsonValueNumber>(Bounds.Origin.X));
            OriginArr.Add(MakeShared<FJsonValueNumber>(Bounds.Origin.Y));
            OriginArr.Add(MakeShared<FJsonValueNumber>(Bounds.Origin.Z));
            CompObj->SetArrayField(TEXT("bounds_origin"), OriginArr);
            TArray<TSharedPtr<FJsonValue>> ExtentArr;
            ExtentArr.Add(MakeShared<FJsonValueNumber>(Bounds.BoxExtent.X));
            ExtentArr.Add(MakeShared<FJsonValueNumber>(Bounds.BoxExtent.Y));
            ExtentArr.Add(MakeShared<FJsonValueNumber>(Bounds.BoxExtent.Z));
            CompObj->SetArrayField(TEXT("bounds_extent"), ExtentArr);
        }

        if (const UStaticMeshComponent* MeshComp = Cast<UStaticMeshComponent>(Component))
        {
            const UStaticMesh* Mesh = MeshComp->GetStaticMesh();
            CompObj->SetStringField(TEXT("static_mesh"), Mesh ? Mesh->GetPathName() : TEXT(""));
        }

        ComponentArray.Add(MakeShared<FJsonValueObject>(CompObj));
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("components"), ComponentArray);
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleSetActorComponentTransform(const TSharedPtr<FJsonObject>& Params)
{
    FString ActorName;
    if (!Params->TryGetStringField(TEXT("name"), ActorName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'name' parameter"));
    }
    FString ComponentName;
    if (!Params->TryGetStringField(TEXT("component_name"), ComponentName))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'component_name' parameter"));
    }

    AActor* TargetActor = FindActorByNameLocal(ActorName);
    if (!TargetActor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Actor not found: %s"), *ActorName));
    }

    USceneComponent* TargetComponent = nullptr;
    TArray<USceneComponent*> SceneComponents;
    TargetActor->GetComponents(SceneComponents);
    for (USceneComponent* SceneComp : SceneComponents)
    {
        if (SceneComp && SceneComp->GetName() == ComponentName)
        {
            TargetComponent = SceneComp;
            break;
        }
    }
    if (!TargetComponent)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Scene component '%s' not found on actor '%s'"), *ComponentName, *ActorName));
    }

    FTransform NewTransform = TargetComponent->GetRelativeTransform();
    if (Params->HasField(TEXT("relative_location")))
    {
        NewTransform.SetLocation(FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("relative_location")));
    }
    if (Params->HasField(TEXT("relative_rotation")))
    {
        NewTransform.SetRotation(FQuat(FUnrealMCPCommonUtils::GetRotatorFromJson(Params, TEXT("relative_rotation"))));
    }
    if (Params->HasField(TEXT("relative_scale")))
    {
        NewTransform.SetScale3D(FUnrealMCPCommonUtils::GetVectorFromJson(Params, TEXT("relative_scale")));
    }

    TargetComponent->SetRelativeTransform(NewTransform);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetStringField(TEXT("actor"), ActorName);
    ResultObj->SetStringField(TEXT("component"), ComponentName);

    const FVector Loc = TargetComponent->GetRelativeLocation();
    const FRotator Rot = TargetComponent->GetRelativeRotation();
    TArray<TSharedPtr<FJsonValue>> LocArr;
    LocArr.Add(MakeShared<FJsonValueNumber>(Loc.X));
    LocArr.Add(MakeShared<FJsonValueNumber>(Loc.Y));
    LocArr.Add(MakeShared<FJsonValueNumber>(Loc.Z));
    ResultObj->SetArrayField(TEXT("relative_location"), LocArr);
    TArray<TSharedPtr<FJsonValue>> RotArr;
    RotArr.Add(MakeShared<FJsonValueNumber>(Rot.Pitch));
    RotArr.Add(MakeShared<FJsonValueNumber>(Rot.Yaw));
    RotArr.Add(MakeShared<FJsonValueNumber>(Rot.Roll));
    ResultObj->SetArrayField(TEXT("relative_rotation"), RotArr);
    return ResultObj;
}

// ---------------------------------------------------------------------------
// Undo / redo
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleEditorUndo(const TSharedPtr<FJsonObject>& Params)
{
    if (!GEditor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Editor is not available"));
    }
    const bool bUndone = GEditor->UndoTransaction(true);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("undone"), bUndone);
    if (!bUndone)
    {
        ResultObj->SetStringField(TEXT("note"), TEXT("Nothing to undo (transaction stack empty)"));
    }
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleEditorRedo(const TSharedPtr<FJsonObject>& Params)
{
    if (!GEditor)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Editor is not available"));
    }
    const bool bRedone = GEditor->RedoTransaction();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("redone"), bRedone);
    if (!bRedone)
    {
        ResultObj->SetStringField(TEXT("note"), TEXT("Nothing to redo (transaction stack empty)"));
    }
    return ResultObj;
}

// ---------------------------------------------------------------------------
// Output log readback
// ---------------------------------------------------------------------------


static FString NormalizeAssetObjectPath(const FString& Path)
{
    // Accept both "/Game/Foo/BP_Bar" and "/Game/Foo/BP_Bar.BP_Bar"; always return the full object path.
    if (Path.Contains(TEXT(".")))
    {
        return Path;
    }
    return Path + TEXT(".") + FPaths::GetBaseFilename(Path);
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleGetOutputLog(const TSharedPtr<FJsonObject>& Params)
{
    FString CategoryFilter;
    Params->TryGetStringField(TEXT("category"), CategoryFilter);

    FString Level = TEXT("All");
    Params->TryGetStringField(TEXT("level"), Level);

    ELogVerbosity::Type MinSeverity = ELogVerbosity::Verbose;
    if (Level.Equals(TEXT("error"), ESearchCase::IgnoreCase))
    {
        MinSeverity = ELogVerbosity::Error;
    }
    else if (Level.Equals(TEXT("warning"), ESearchCase::IgnoreCase))
    {
        MinSeverity = ELogVerbosity::Warning;
    }
    else if (Level.Equals(TEXT("log"), ESearchCase::IgnoreCase) || Level.Equals(TEXT("display"), ESearchCase::IgnoreCase))
    {
        MinSeverity = ELogVerbosity::Display;
    }

    int32 TailLines = 100;
    Params->TryGetNumberField(TEXT("tail_lines"), TailLines);
    TailLines = FMath::Clamp(TailLines, 1, 2000);

    TArray<FMCPLogCapture::FEntry> Entries = FMCPLogCapture::Get().GetEntries(CategoryFilter, MinSeverity, TailLines);

    TArray<TSharedPtr<FJsonValue>> Lines;
    for (const FMCPLogCapture::FEntry& E : Entries)
    {
        TSharedPtr<FJsonObject> LineObj = MakeShared<FJsonObject>();
        LineObj->SetStringField(TEXT("time"), E.Timestamp.ToString(TEXT("%H:%M:%S")));
        LineObj->SetStringField(TEXT("category"), E.Category);
        LineObj->SetStringField(TEXT("level"), E.Verbosity);
        LineObj->SetStringField(TEXT("text"), E.Text);
        Lines.Add(MakeShared<FJsonValueObject>(LineObj));
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("lines"), Lines);
    ResultObj->SetNumberField(TEXT("count"), Lines.Num());
    ResultObj->SetStringField(TEXT("note"), TEXT("Newest first. Ring buffer holds the last ~4000 lines."));
    return ResultObj;
}

// ---------------------------------------------------------------------------
// Asset operations
// ---------------------------------------------------------------------------

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleListAssets(const TSharedPtr<FJsonObject>& Params)
{
    FString Path = TEXT("/Game");
    Params->TryGetStringField(TEXT("path"), Path);
    FString ClassName;
    Params->TryGetStringField(TEXT("class_name"), ClassName);
    FString NameFilter;
    Params->TryGetStringField(TEXT("name_filter"), NameFilter);
    int32 MaxResults = 100;
    Params->TryGetNumberField(TEXT("max_results"), MaxResults);
    MaxResults = FMath::Clamp(MaxResults, 1, 2000);

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    IAssetRegistry& AssetRegistry = AssetRegistryModule.Get();

    FARFilter Filter;
    Filter.PackagePaths.Add(FName(*Path));
    Filter.bRecursivePaths = true;
    if (!ClassName.IsEmpty())
    {
        // Resolve a plain class name like "Blueprint" into its asset class path
        UClass* ClassObj = FindFirstObject<UClass>(*ClassName, EFindFirstObjectOptions::EnsureIfAmbiguous);
        if (ClassObj)
        {
            Filter.ClassPaths.Add(ClassObj->GetClassPathName());
        }
        else
        {
            return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Unknown asset class: %s"), *ClassName));
        }
    }

    TArray<FAssetData> Assets;
    AssetRegistry.GetAssets(Filter, Assets);

    TArray<TSharedPtr<FJsonValue>> AssetArr;
    for (const FAssetData& Asset : Assets)
    {
        if (AssetArr.Num() >= MaxResults)
        {
            break;
        }
        const FString AssetName = Asset.AssetName.ToString();
        if (!NameFilter.IsEmpty() && !AssetName.Contains(NameFilter, ESearchCase::IgnoreCase))
        {
            continue;
        }
        TSharedPtr<FJsonObject> AssetObj = MakeShared<FJsonObject>();
        AssetObj->SetStringField(TEXT("name"), AssetName);
        AssetObj->SetStringField(TEXT("path"), Asset.GetSoftObjectPath().GetLongPackageName());
        AssetObj->SetStringField(TEXT("object_path"), Asset.GetSoftObjectPath().ToString());
        AssetObj->SetStringField(TEXT("class"), Asset.AssetClassPath.GetAssetName().ToString());
        AssetArr.Add(MakeShared<FJsonValueObject>(AssetObj));
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetArrayField(TEXT("assets"), AssetArr);
    ResultObj->SetNumberField(TEXT("total_matching"), Assets.Num());
    ResultObj->SetNumberField(TEXT("returned"), AssetArr.Num());
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleDeleteAsset(const TSharedPtr<FJsonObject>& Params)
{
    FString AssetPath;
    if (!Params->TryGetStringField(TEXT("asset_path"), AssetPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'asset_path' parameter"));
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    AssetPath = NormalizeAssetObjectPath(AssetPath);
    const FAssetData Asset = AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(AssetPath));
    if (!Asset.IsValid())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Asset not found: %s"), *AssetPath));
    }

    // Load so ObjectTools can find referencers-in-memory
    UObject* LoadedAsset = Asset.GetAsset();
    if (!LoadedAsset)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Asset could not be loaded: %s"), *AssetPath));
    }

    TArray<UObject*> ObjectsToDelete;
    ObjectsToDelete.Add(LoadedAsset);
    const int32 DeletedCount = ObjectTools::ForceDeleteObjects(ObjectsToDelete, /*bShowConfirmation=*/false);

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("deleted"), DeletedCount > 0);
    ResultObj->SetStringField(TEXT("asset_path"), AssetPath);
    if (DeletedCount == 0)
    {
        ResultObj->SetStringField(TEXT("note"), TEXT("Delete failed: asset may be referenced by loaded objects. Load state matters; try closing editors of that asset."));
    }
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleDuplicateAsset(const TSharedPtr<FJsonObject>& Params)
{
    FString SourcePath;
    FString DestinationPath;
    if (!Params->TryGetStringField(TEXT("source_path"), SourcePath) ||
        !Params->TryGetStringField(TEXT("destination_path"), DestinationPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'source_path' or 'destination_path' parameter"));
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    SourcePath = NormalizeAssetObjectPath(SourcePath);
    const FAssetData SourceAsset = AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(SourcePath));
    if (!SourceAsset.IsValid())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Source asset not found: %s"), *SourcePath));
    }

    const FString DestAssetName = FPaths::GetBaseFilename(DestinationPath);

    // Duplicate via StaticDuplicateObject on the loaded asset
    UObject* SourceObj = SourceAsset.GetAsset();
    if (!SourceObj)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Source asset could not be loaded: %s"), *SourcePath));
    }

    UPackage* DestPackage = CreatePackage(*DestinationPath);
    UObject* NewObj = StaticDuplicateObject(SourceObj, DestPackage, FName(*DestAssetName));
    if (!NewObj)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Duplicate failed: %s -> %s"), *SourcePath, *DestinationPath));
    }
    FAssetRegistryModule::AssetCreated(NewObj);
    NewObj->MarkPackageDirty();

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("duplicated"), true);
    ResultObj->SetStringField(TEXT("source_path"), SourcePath);
    ResultObj->SetStringField(TEXT("destination_path"), NewObj->GetPathName());
    ResultObj->SetStringField(TEXT("note"), TEXT("Duplicate is dirty in memory; use save_all_dirty to persist."));
    return ResultObj;
}

TSharedPtr<FJsonObject> FUnrealMCPEditorCommands::HandleRenameAsset(const TSharedPtr<FJsonObject>& Params)
{
    FString SourcePath;
    FString DestinationPath;
    if (!Params->TryGetStringField(TEXT("source_path"), SourcePath) ||
        !Params->TryGetStringField(TEXT("destination_path"), DestinationPath))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(TEXT("Missing 'source_path' or 'destination_path' parameter"));
    }

    FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
    SourcePath = NormalizeAssetObjectPath(SourcePath);
    const FAssetData SourceAsset = AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(SourcePath));
    if (!SourceAsset.IsValid())
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Source asset not found: %s"), *SourcePath));
    }

    UObject* SourceObj = SourceAsset.GetAsset();
    if (!SourceObj)
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Source asset could not be loaded: %s"), *SourcePath));
    }

    const FString NewName = FPaths::GetBaseFilename(DestinationPath);
    const FString NewPackagePath = FPaths::GetPath(DestinationPath);
    TArray<FAssetRenameData> RenameData;
    RenameData.Add(FAssetRenameData(TWeakObjectPtr<UObject>(SourceObj), NewPackagePath, NewName));
    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
    if (!AssetTools.RenameAssets(RenameData))
    {
        return FUnrealMCPCommonUtils::CreateErrorResponse(FString::Printf(TEXT("Rename failed: %s -> %s (redirectors or locks may block it)"), *SourcePath, *DestinationPath));
    }

    TSharedPtr<FJsonObject> ResultObj = MakeShared<FJsonObject>();
    ResultObj->SetBoolField(TEXT("renamed"), true);
    ResultObj->SetStringField(TEXT("new_path"), DestinationPath);
    ResultObj->SetStringField(TEXT("new_name"), NewName);
    return ResultObj;
}
