// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/UnrealLuaTool.h"

#include "UnrealLuaStateViewTool.generated.h"

class SUnrealLuaStateViewWidget;
/**
 * 
 */
UCLASS()
class UNREALLUATOOLS_API UUnrealLuaStateViewTool : public UUnrealLuaTool
{
	GENERATED_BODY()
public:
	virtual int32 GetToolMainMenuSortOrder() const override;
	virtual FString GetToolMainMenuButtonLabel() const override;
	virtual void NotifyMainMenuButtonClicked_Implementation() override;

	virtual void InitializeTool() override;
	virtual void Shutdown() override;
	
	TSharedPtr<SUnrealLuaStateViewWidget> LuaStateViewWidget = {}; 
};
