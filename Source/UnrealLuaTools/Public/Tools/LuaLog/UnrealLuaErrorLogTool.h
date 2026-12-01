// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/UnrealLuaTool.h"
#include "UnrealLuaErrorLogTool.generated.h"

class SGamescreenDockableWindowWidget;
/**
 * 
 */
UCLASS()
class UNREALLUATOOLS_API UUnrealLuaLogTool : public UUnrealLuaTool
{
	GENERATED_BODY()
	
public:
	virtual EVerticalAlignment GetMainMenuButtonAlignment() const override;
	virtual int32 GetToolMainMenuSortOrder() const override;
	virtual FString GetToolMainMenuButtonLabel() const override;
	virtual void NotifyMainMenuButtonClicked_Implementation() override;

	virtual void InitializeTool() override;
	
	TSharedPtr<SGamescreenDockableWindowWidget> LuaLogWidget = {}; 
};
