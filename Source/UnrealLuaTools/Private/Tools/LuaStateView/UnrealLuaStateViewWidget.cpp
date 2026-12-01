// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaStateView/UnrealLuaStateViewWidget.h"

#include "SlateOptMacros.h"
#include "SPinValueInspector.h"
#include "Containers/SortedSet.h"
#include "LuaContext/ScopedLuaContext.h"
#include "Session/LuaToolsSession.h"
#include "Tools/LuaStateView/UnrealLuaStateViewKeyValueEntry.h"
#include "Tools/LuaStateView/WatchedUnrealLuaStateViewValue.h"
#include "Tools/ObjectInspector/SLuaScriptValueEditor.h"
#include "Tools/ObjectInspector/SUnrealLuaObjectInspector.h"
#include "UIWidgets/SMultiLineEditableTextBoxEx.h"
#include "utility/is_integer.hpp"
#include "Utility/WidgetStyles.h"
#include "Widgets/Layout/SSpacer.h"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SUnrealLuaStateViewWidget::Construct(const FArguments& InArgs)
{
	SGamescreenDockableWindowWidget::Construct(
		SLATE_CONSTRUCT_GameScreenDockableWindowWidget()
		.ExternalWindowSizingRule(ESizingRule::UserSized)
	);
	/*
	ChildSlot
	[
		// Populate the widget
	];
	*/
	this->WindowBodyVBox->AddSlot()
	[
		SAssignNew(VerticalBodySplitter, SSplitter)
		+ SSplitter::Slot()
		.Value(0.8f)
		.MinSize(0.1f)
		[
			SNew(SBorder)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SAssignNew(this->LuaStateViewTree, STreeView<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>)
					.TreeItemsSource(&this->LuaStateViewRoot)
					.OnGenerateRow_Raw(this, &SUnrealLuaStateViewWidget::NotifyGenerateRow)
					.OnGetChildren(this, &SUnrealLuaStateViewWidget::NotifyGetChildren)
					.SelectionMode(ESelectionMode::Single)
					.ClearSelectionOnClick(true)
					.OnItemToString_Debug_Lambda([](TSharedPtr<FUnrealLuaStateViewKeyValueEntry> item) -> FString
					{
						if (item.IsValid())
						{
							return item->GetKeyDisplyName() + " : " + item->GetKeyTypeName() + " = " + item->GetValueDisplayName() + " : " + item->GetValueTypeName();				
						}
							
						return TEXT("nullptr");
					})
					//.OnSelectionChanged(this, &SUnrealLuaStateViewWidget::NotifySelectionChanged)
					//.OnContextMenuOpening(this, &SUnrealLuaStateViewWidget::RequestContextMenu)
					//.OnItemsRebuilt(this, &SUnrealLuaStateViewWidget::NotifyFileTreeRebuilt)
					//.OnMouseButtonClick(this, &SUnrealLuaStateViewWidget::NotifyTreeItemClicked)
					.OnMouseButtonDoubleClick(this, &SUnrealLuaStateViewWidget::NotifyTreeItemDoubleClicked)
					.Visibility(EVisibility::SelfHitTestInvisible)
					.OnExpansionChanged(this, &SUnrealLuaStateViewWidget::NotifyItemExpansionChanged)
				]		
			]
		]
		+ SSplitter::Slot()
		.Value(0.2f)
		.MinSize(0.1f)
		[
			SAssignNew(WatchedItemsList, SVerticalBox)	
		]
	];
	
	this->RefreshLuaStateView();
}

void SUnrealLuaStateViewWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SGamescreenDockableWindowWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	
	if (!this->Session.IsValid())
	{
		return;
	}
	
	auto ctx = this->Session->GetScopedLuaContext();
	if (!ctx.IsValid())
	{
		return;
	}
	
	bool treeNeedsUpdating = false;
	
	int numChildren = this->LuaStateViewTree->GetNumGeneratedChildren(); 
	
	TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> itemsToTick;
	for (int32 index = 0; index < numChildren; index++)
	{
		TSharedPtr<SWidget> widget = this->LuaStateViewTree->GetGeneratedChildAt(index);
		if (!widget)
		{
			LUA_LOG_WARNING("no child found for index %d", index)
			break;
		}
		TSharedPtr<STableRow<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>> casted = StaticCastSharedPtr<STableRow<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>>(widget);
		verify(casted.IsValid())
		const TObjectPtrWrapTypeOf<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>* itemPtr = this->LuaStateViewTree->ItemFromWidget(casted.Get());
		if (!itemPtr->IsValid())
		{
			LUA_LOG_WARNING("item ptr for index %d invalid", index)
			treeNeedsUpdating = true;
			break;
		}
		TSharedPtr<FUnrealLuaStateViewKeyValueEntry> item = *itemPtr;
		if(!item.IsValid())
		{
			LUA_LOG_WARNING("item %d invalid", index)
			treeNeedsUpdating = true;
			break;
		}
		itemsToTick.Add(item);
	}
	
	sol::state_view lua = ctx->GetLuaState();
	
	if (!treeNeedsUpdating)
	{
		for (auto item : itemsToTick)
		{
			if (!item->TickUpdate(lua))
			{
				treeNeedsUpdating = true;
			}
		}			
	}
	if (treeNeedsUpdating)
	{
		this->LuaStateViewTree->RequestListRefresh();
	}
	
	FChildren* children = this->WatchedItemsList->GetChildren(); 
	for (int32 index = 0; index < children->Num(); index++)
	{
		TSharedPtr<SWatchedUnrealLuaStateViewValue> child = StaticCastSharedRef<SWatchedUnrealLuaStateViewValue>(children->GetChildAt(index));
		child->TickUpdate(lua);
	}
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION


TSharedRef<ITableRow> SUnrealLuaStateViewWidget::NotifyGenerateRow(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry, const TSharedRef<STableViewBase>& tableViewBase)
{
	if (!this->Session.IsValid() || !entry.IsValid())
	{
		return SNew( STableRow< TSharedPtr<FUnrealLuaStateViewKeyValueEntry> >, tableViewBase )
		[
			SNew(STextBlock)
			.Text( FText::AsCultureInvariant("Invalid") )
		];
	}
	
	TSharedPtr<SHorizontalBox> horizontalBox = nullptr;
	TSharedRef<SOverlay> overlayWidget = SNew(SOverlay)
			+SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			+ SOverlay::Slot()
			[
				SAssignNew(horizontalBox, SHorizontalBox)
				.Visibility(EVisibility::HitTestInvisible)
				+ SHorizontalBox::Slot()
				[
					SNew(STextBlock)
					.Text(FText::AsCultureInvariant(entry->GetKeyDisplyName()))
					.ShadowOffset(FIntPoint(-2, 2))
					.Visibility(EVisibility::HitTestInvisible)
				]
				.AutoWidth()
				.HAlign(HAlign_Left)
				.VAlign(VAlign_Center)
			];
	
	if (entry->IsPrimitivevalue())
	{
		horizontalBox->AddSlot()
		.Padding(0,0,0,0)
		[
			SNew(STextBlock)
			.Text(FText::AsCultureInvariant( " = "))
			.ShadowOffset(FIntPoint(-2, 2))
			.Visibility(EVisibility::HitTestInvisible)
			.Justification(ETextJustify::Left)
		]
		.AutoWidth()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center);
		
		horizontalBox->AddSlot()
		.Padding(0,0,0,0)
		[
			SNew(STextBlock)
			.Text(FText::AsCultureInvariant( entry->GetValueDisplayName()))
			.ShadowOffset(FIntPoint(-2, 2))
			.Visibility(EVisibility::HitTestInvisible)
			.Justification(ETextJustify::Left)
		]
		.AutoWidth()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center);
		
		horizontalBox->AddSlot()
		.Padding(10,0,0,0)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(entry->GetValueTypeName()))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.ShadowOffset(FIntPoint(-2, 2))
				.Visibility(EVisibility::HitTestInvisible)
				.Justification(ETextJustify::Left)				
		];
	}
	else if (entry->IsTableValue())
	{
		horizontalBox->AddSlot()
		.Padding(10,0,0,0)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
				.Text(FText::AsCultureInvariant(entry->GetValueTypeName()))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.ShadowOffset(FIntPoint(-2, 2))
				.Visibility(EVisibility::HitTestInvisible)
				.Justification(ETextJustify::Left)				
		];
	}
	
	horizontalBox->AddSlot()
		.FillWidth(1)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Center)
		[
			SNew(SSpacer)
			.Visibility(EVisibility::HitTestInvisible)
		];
	
	return SNew( STableRow< TSharedPtr<FUnrealLuaStateViewKeyValueEntry> >, tableViewBase )
	[
		overlayWidget
	];
}

void SUnrealLuaStateViewWidget::NotifyGetChildren(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent, TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>>& outChildren)
{
	parent->GetChildren(outChildren);
}

void SUnrealLuaStateViewWidget::RefreshLuaStateView()
{
	this->LuaStateTables.Empty();
	this->LuaStateViewRoot.Empty();
	
	if (!this->Session.IsValid())
	{
		this->LuaStateViewTree->RequestListRefresh();
		return;
	}
	
	TSharedPtr<FScopedLuaContext> ctx = this->Session->GetScopedLuaContext();
	if (!ctx.IsValid())
	{
		this->LuaStateViewTree->RequestListRefresh();
		return;
	}
	sol::table globals = ctx->GetLuaState().globals();
	
	sol::object _Gstr = sol::make_object<std::string>(globals.lua_state(), "_G");
	TSharedRef<FUnrealLuaStateViewKeyValueEntry> globalsEntry = MakeShared<FUnrealLuaStateViewKeyValueEntry>(nullptr, _Gstr, globals);
	globalsEntry->MarkAsGlobal();
	this->LuaStateViewRoot.Emplace(globalsEntry);
	
	//always have the global table in the tables to update
	this->LuaStateTables.Add(globalsEntry);

	this->LuaStateViewTree->RequestListRefresh();
}

void SUnrealLuaStateViewWidget::GenerateItemsForTable(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent, const sol::table& table)
{
	TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> children{};
	table.for_each_stack([this, &parent, &children](const sol::stack_object& key, const sol::stack_object& value)
	{
		//prevent sol. usertype tables from showing up in the state view
		if (key.get_type() == sol::type::string && key.as<sol::string_view>().starts_with("sol."))
		{
			return;
		}
		
		auto newEntry = MakeShared<FUnrealLuaStateViewKeyValueEntry>(parent, key, value);
		
		//this->LuaStateTables.Emplace(newEntry);
		children.Add(newEntry);
	});
	parent->SetChildren(children);
}

void SUnrealLuaStateViewWidget::NotifyTreeItemDoubleClicked(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry)
{
	if (!entry)
	{
		return;
	}
	if (entry->CanBeExpanded())
	{
		bool isExpanded = this->LuaStateViewTree->IsItemExpanded(entry);
		this->LuaStateViewTree->SetItemExpansion(entry, !isExpanded);
		return;
	}
	else if (entry->IsPrimitivevalue())
	{
		this->WatchValue(entry);
	}
}

void SUnrealLuaStateViewWidget::NotifyItemExpansionChanged(TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry, bool aboutToExpand)
{
	if (!entry->CanBeExpanded())
	{
		entry->SetChildren({});
	}
}

void SUnrealLuaStateViewWidget::WatchValue(const TSharedPtr<FUnrealLuaStateViewKeyValueEntry>& entry)
{
	FChildren* children = this->WatchedItemsList->GetChildren(); 
	for (int32 index = 0; index < children->Num(); index++)
	{
		TSharedPtr<SWatchedUnrealLuaStateViewValue> child = StaticCastSharedRef<SWatchedUnrealLuaStateViewValue>(children->GetChildAt(index));
		if (child->GetWatchedValueEntry() == entry)
		{
			return;
		}
	}
	this->WatchedItemsList->AddSlot()
	[
		SNew(SWatchedUnrealLuaStateViewValue)
		.WatchedValueEntry(entry)
		//.LuaScriptValue(&value)
		//.OnRequestEditValue(this, &SUnrealLuaObjectInspector::NotifyRequestEditLuaScriptValue)
		//.OnSelectUObject(this, &SUnrealLuaObjectInspector::NotifySelectUObjectFromLuaScriptValueKey)
		//.OnLuaValueDead(this, &SUnrealLuaObjectInspector::NotifyLuaScriptValueDead)
		//.InitiallyOpen(startOpen)
	]
	.AutoHeight()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Top);
}
