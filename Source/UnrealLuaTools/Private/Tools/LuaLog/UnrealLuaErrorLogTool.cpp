// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaLog/UnrealLuaErrorLogTool.h"
#include "Session/UnrealLuaToolsSession.h"
#include "Tools/LuaLog/SUnrealLuaToolsLogWidget.h"
#include "UIWidgets/GamescreenDockableWindowWidget.h"
#include "Widgets/Layout/Anchors.h"

EVerticalAlignment UUnrealLuaLogTool::GetMainMenuButtonAlignment() const
{
	return EVerticalAlignment::VAlign_Bottom; 
}

int32 UUnrealLuaLogTool::GetToolMainMenuSortOrder() const
{
	return INT32_MAX;
}

FString UUnrealLuaLogTool::GetToolMainMenuButtonLabel() const
{
	return "Error Log";
}
void UUnrealLuaLogTool::NotifyMainMenuButtonClicked_Implementation()
{
	this->LuaLogWidget->ToggleVisibility();
}
void UUnrealLuaLogTool::InitializeTool()
{
	Super::InitializeTool();
	
	if (this->LuaLogWidget.IsValid())
	{
		return;
	}
	TSharedRef<SUnrealLuaToolsLogWidget> scriptEditorWindow = SNew(SUnrealLuaToolsLogWidget)
	.GameScreenAnchors(FAnchors{0.2,0.1,0.8,0.9})
	.GameScreenAlignment(FVector2D{0.5f})
	.ExternalWindowSize(FVector2D{0.5f,0.5f})
	.ExternalWindowPosition(FVector2D{0.5f,0.5f})
	.Session(this->SessionInfo.Get())
	.Title("Lua Log")
	.InitiallyHidden(true)
	.StartAsWindow(false)
	.AllowViewModeSwitch(true)
	.DockingMode(EDockableWindowDockingMode::DockBottom);
	
	this->LuaLogWidget = scriptEditorWindow;
}
