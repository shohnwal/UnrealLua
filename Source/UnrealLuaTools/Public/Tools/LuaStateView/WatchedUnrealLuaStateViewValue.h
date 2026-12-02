// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Utility/UnrealLuaSimpleDelegateSignatures.h"
#include "Widgets/SCompoundWidget.h"

namespace sol
{
	class state_view;
}

class SButton;
class SBorder;
class STextBlock;
struct FUnrealLuaStateViewKeyValueEntry;
/**
 * 
 */
class UNREALLUATOOLS_API SWatchedUnrealLuaStateViewValue : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWatchedUnrealLuaStateViewValue)
		{
		}
	SLATE_ARGUMENT(TSharedPtr<FUnrealLuaStateViewKeyValueEntry>, keyValueEntry)
	SLATE_EVENT(FSimpleWidgetDelegate, OnLuaValueDead)
	SLATE_EVENT(FSimpleUObjectNativeDelegate, OnUObjectSelected)
		
	SLATE_ARGUMENT(TSharedPtr<FUnrealLuaStateViewKeyValueEntry>, WatchedValueEntry)
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> GetWatchedValueEntry() const;
	void TickUpdate(sol::state_view& lua);
	
	FReply ToggleContentVisbility();
	FReply NotifyValueContentButtonPressed();
	FReply NotifySelectUObjectButtonClicked();
	FReply NotifyCloseButtonClicked();
	
	TSharedPtr<STextBlock> KeyLabelText = {};
	TSharedPtr<STextBlock> ValueText = {};
	TSharedPtr<SBorder> ValueContentBorder = {};
	TSharedPtr<STextBlock> TypeText = {};
	TSharedPtr<SButton> SelectUObjectButton = {};
	
	FSimpleWidgetDelegate OnLuaValueDead = {};
	FSimpleUObjectNativeDelegate OnUObjectSelected = {};
	TWeakPtr<FUnrealLuaStateViewKeyValueEntry> WatchedValueEntry = {};
	FString KeyString = "";
};
