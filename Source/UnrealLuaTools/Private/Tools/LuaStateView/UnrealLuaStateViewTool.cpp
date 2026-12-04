// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaStateView/UnrealLuaStateViewTool.h"
#include "Tools/LuaStateView/UnrealLuaStateViewWidget.h"
#include "Session/UnrealLuaToolsSession.h"

int32 UUnrealLuaStateViewTool::GetToolMainMenuSortOrder() const
{
	return 5;
}

FString UUnrealLuaStateViewTool::GetToolMainMenuButtonLabel() const
{
	return "Lua State View";
}

void UUnrealLuaStateViewTool::NotifyMainMenuButtonClicked_Implementation()
{
	if (this->LuaStateViewWidget.IsValid())
	{
		this->LuaStateViewWidget->ToggleVisibility();
	}
}

void UUnrealLuaStateViewTool::InitializeTool()
{
	Super::InitializeTool();
	if (this->LuaStateViewWidget.IsValid())
	{
		return;
	}
	TSharedRef<SUnrealLuaStateViewWidget> scriptEditorWindow = SNew(SUnrealLuaStateViewWidget)
	.GameScreenAnchors(FAnchors{0.2,0.1,0.8,0.9})
	.GameScreenAlignment(FVector2D{0.5f})
	.ExternalWindowSize(FVector2D{0.5f,0.5f})
	.ExternalWindowPosition(FVector2D{0.5f,0.5f})
	.Session(this->SessionInfo.Get())
	.Title("Lua State View")
	.InitiallyHidden(true)
	.StartAsWindow(false)
	.AllowViewModeSwitch(true)
	.DockingMode(EDockableWindowDockingMode::DockBottom);
	
	this->LuaStateViewWidget = scriptEditorWindow;
}

void UUnrealLuaStateViewTool::Shutdown()
{
	if (this->LuaStateViewWidget.IsValid())
	{
		this->LuaStateViewWidget->Shutdown();
	}
	this->LuaStateViewWidget = nullptr;
	Super::Shutdown();
	Super::Shutdown();
}
