// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LuaValue/LuaValue.h"
#include "UIWidgets/GamescreenDockableWindowWidget.h"
#include "Widgets/Views/STreeView.h"

namespace UnrealLuaTools
{
	enum class EWatchedUnrealLuaStateViewValueAction : uint8;
}

class SWatchedUnrealLuaStateViewValue;
struct FUnrealLuaStateViewKeyValueEntry;
class SMultiLineEditableTextBoxEx;
class SLuaScriptValueEditor;

/**
 * 
 */
class UNREALLUATOOLS_API SUnrealLuaStateViewWidget : public SGamescreenDockableWindowWidget
{
public:
	SLATE_BEGIN_ARGS(SUnrealLuaStateViewWidget)
		{
		}
	SLATE_ARGS_GameScreenDockableWindowWidgetArgs()
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	
	TSharedRef<ITableRow> NotifyGenerateRow(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry, const TSharedRef<STableViewBase>& tableViewBase);
	void NotifyGetChildren(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent, TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>& outChildren);
	void RefreshLuaStateView();

	void GenerateItemsForTable(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent, const sol::table& table);

	void NotifyTreeItemDoubleClicked(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry);
	void NotifyItemExpansionChanged(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry, bool aboutToExpand);

	void WatchValue(const TSharedPtr<FUnrealLuaStateViewKeyValueEntry>& entry);
	void NotifyWatchedUObjectValueSelected(UObject* selected);
	void NotifyWatchedLuaValueDead(TSharedRef<SWidget> deadValueWidget);
	void NotifyWatchedValueAction(TWeakPtr<FUnrealLuaStateViewKeyValueEntry> entry, UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction action);
	TSharedPtr<SWidget> RequestContextMenuForTreeItem();
	void NotfiyDeleteStateViewItem(const TWeakPtr<FUnrealLuaStateViewKeyValueEntry>& toDelete);
	void RequestCopyStateViewItem(const TWeakPtr<FUnrealLuaStateViewKeyValueEntry>& toCopy);
	void RequestPasteStateViewItem(const TWeakPtr<FUnrealLuaStateViewKeyValueEntry>& parentToInsertAt);

	TSharedPtr<SSplitter> VerticalBodySplitter = {};
	TSharedPtr<STreeView<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>> LuaStateViewTree = {};
	TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> LuaStateViewRoot = {};
	TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> LuaStateTables = {};
	TSharedPtr<SVerticalBox> WatchedItemsList = {};
};
