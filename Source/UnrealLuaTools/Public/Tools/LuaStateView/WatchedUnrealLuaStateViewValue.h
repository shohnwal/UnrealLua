// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Utility/UnrealLuaSimpleDelegateSignatures.h"
#include "Widgets/SCompoundWidget.h"

class SHorizontalBox;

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
namespace UnrealLuaTools
{
	enum class EWatchedUnrealLuaStateViewValueAction : uint8
	{
		EditValue,
		CopyValue,
	};
}
class UNREALLUATOOLS_API SWatchedUnrealLuaStateViewValue : public SCompoundWidget
{
public:
	DECLARE_DELEGATE_TwoParams(FWatchedUnrealLuaStateViewValueActionDelegate, TWeakPtr<FUnrealLuaStateViewKeyValueEntry> entry, UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction action)
	SLATE_BEGIN_ARGS(SWatchedUnrealLuaStateViewValue)
		{
		}
	SLATE_ARGUMENT(TSharedPtr<FUnrealLuaStateViewKeyValueEntry>, keyValueEntry)
	SLATE_EVENT(FSimpleWidgetDelegate, OnLuaValueDead)
	SLATE_EVENT(FSimpleUObjectNativeDelegate, OnUObjectSelected)
	SLATE_EVENT(FWatchedUnrealLuaStateViewValueActionDelegate, OnWatchedValueAction)
		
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
	FReply NotifyEditValueButtonClicked();
	FReply NotifyCopyValueButtonClicked();
	FReply NotifyDeleteValueButtonClicked();
	
	TSharedPtr<STextBlock> KeyLabelText = {};
	TSharedPtr<STextBlock> ValueText = {};
	TSharedPtr<SBorder> ValueContentBorder = {};
	TSharedPtr<STextBlock> TypeText = {};
	TSharedPtr<SButton> SelectUObjectButton = {};
	
	FWatchedUnrealLuaStateViewValueActionDelegate OnValueAction = {};
	FSimpleWidgetDelegate OnLuaValueDead = {};
	FSimpleUObjectNativeDelegate OnUObjectSelected = {};
	
	TWeakPtr<FUnrealLuaStateViewKeyValueEntry> WatchedValueEntry = {};
	FString KeyString = "";
};
