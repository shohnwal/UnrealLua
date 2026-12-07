// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaStateView/UnrealLuaStateViewWidget.h"

#include "SlateOptMacros.h"
#include "SPinValueInspector.h"
#include "Containers/SortedSet.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "LuaContext/ScopedLuaContext.h"
#include "Session/LuaToolsSession.h"
#include "Session/UnrealLuaToolsSession.h"
#include "Tools/LuaStateView/UnrealLuaStateViewKeyValueEntry.h"
#include "Tools/LuaStateView/WatchedUnrealLuaStateViewValue.h"
#include "Tools/ObjectInspector/SLuaScriptValueEditor.h"
#include "Tools/ObjectInspector/SUnrealLuaObjectInspector.h"
#include "Tools/ObjectInspector/UnrealLuaObjectInspectorTool.h"
#include "UIWidgets/SMultiLineEditableTextBoxEx.h"
#include "utility/is_integer.hpp"
#include "Utility/WidgetStyles.h"
#include "Widgets/Layout/SSpacer.h"

#define LOCTEXT_NAMESPACE "UnrealLuaTools"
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
					.OnContextMenuOpening(this, &SUnrealLuaStateViewWidget::RequestContextMenuForTreeItem)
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
		LUA_LOG("session not valid")
		return;
	}
	
	auto ctx = this->Session->GetScopedLuaContext();
	if (!ctx.IsValid())
	{
		LUA_LOG("ctx not valid")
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
			if (item->TickUpdate(lua))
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
	if (!entry.IsValid())
	{
		return;
	}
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
		.OnUObjectSelected(this, &SUnrealLuaStateViewWidget::NotifyWatchedUObjectValueSelected)
		.OnLuaValueDead(this, &SUnrealLuaStateViewWidget::NotifyWatchedLuaValueDead)
		.OnWatchedValueAction(this, &SUnrealLuaStateViewWidget::NotifyWatchedValueAction)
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

void SUnrealLuaStateViewWidget::NotifyWatchedUObjectValueSelected(UObject* selected)
{
	if (!this->Session.IsValid())
	{
		return;
	}
	ILuaToolsSession* session = this->Session.Get();
	if (session->GetSessionType() != ELuaToolsSessionType::Game)
	{
		return;
	}
	UUnrealLuaToolsSession* gameSession = Cast<UUnrealLuaToolsSession>(session->_getUObject());
	if (!gameSession)
	{
		return;
	}
	gameSession->GetTool<UUnrealLuaObjectInSpectorTool>()->SetWatchedObject(selected);
}

void SUnrealLuaStateViewWidget::NotifyWatchedLuaValueDead(TSharedRef<SWidget> deadValueWidget)
{
	this->WatchedItemsList->RemoveSlot(deadValueWidget);
}

void SUnrealLuaStateViewWidget::NotifyWatchedValueAction(TWeakPtr<FUnrealLuaStateViewKeyValueEntry> entry, UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction action)
{
	switch (action)
	{
	case UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction::EditValue:
		
		break;
	case UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction::CopyValue:
		this->RequestCopyStateViewItem(entry);
		break;
	}
}

TSharedPtr<SWidget> SUnrealLuaStateViewWidget::RequestContextMenuForTreeItem()
{
	TArray<TSharedPtr<FUnrealLuaStateViewKeyValueEntry>> selecteditems = this->LuaStateViewTree->GetSelectedItems();
	if (selecteditems.IsEmpty())
	{
		return nullptr;
	}
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> item = selecteditems[0];
	verify(item.IsValid());
	const FLuaValue& luaVal = item->GetValue();

	TWeakPtr<FUnrealLuaStateViewKeyValueEntry> weakItem = item;
	FMenuBuilder menuBuilder{true, nullptr};
	menuBuilder.BeginSection(NAME_None, {});
	menuBuilder.EndSection();
	
	menuBuilder.AddMenuEntry(LOCTEXT("WatchLabel", "Watch"),LOCTEXT("WatchLuaValueTip", "Watch Value"), FSlateIcon(),FUIAction(FExecuteAction::CreateSPLambda(this, [this, weakItem] (){ this->WatchValue(weakItem.Pin());})));
	
	if (luaVal.IsType<FLuaTableHandle>())
	{

	}
	else
	{
		
	}
	
	if (item->CanBeDeleted())
	{
		menuBuilder.AddMenuEntry(LOCTEXT("Deletelabel", "Delete"),LOCTEXT("DeleteLuaValueTip", "Delete Value"), FSlateIcon(),FUIAction(FExecuteAction::CreateSPLambda(this, [this, weakItem] (){ this->NotfiyDeleteStateViewItem(weakItem);})));
	}
	menuBuilder.AddMenuEntry(LOCTEXT("CopyLabel", "Copy"),LOCTEXT("CopyLuaValueTip", "Copy Value"), FSlateIcon(),FUIAction(FExecuteAction::CreateSPLambda(this, [this, weakItem] (){ this->RequestCopyStateViewItem(weakItem);})));
	
	if (item->IsTableValue() && this->Session.Get()->GetClipboardValue())
	{
		menuBuilder.AddMenuEntry(LOCTEXT("PasteLabel", "Paste"),LOCTEXT("CopyLuaValueTip", "Paste Value"), FSlateIcon(),FUIAction(FExecuteAction::CreateSPLambda(this, [this, weakItem] (){ this->RequestPasteStateViewItem(weakItem);})));
	}

	return menuBuilder.MakeWidget();
}

void SUnrealLuaStateViewWidget::NotfiyDeleteStateViewItem(const TWeakPtr<FUnrealLuaStateViewKeyValueEntry>& toDelete)
{
	if (!toDelete.IsValid())
	{
		return;
	}
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> item = toDelete.Pin();
	if (this->LuaStateViewTree->IsItemVisible(item))
	{
		this->LuaStateViewTree->RequestTreeRefresh();
	}
	toDelete.Pin()->Delete();
}

void SUnrealLuaStateViewWidget::RequestCopyStateViewItem(const TWeakPtr<FUnrealLuaStateViewKeyValueEntry>& toCopy)
{
	if (!toCopy.IsValid())
	{
		return;
	}
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> toCopyItem = toCopy.Pin();
	this->Session.Get()->SetClipboardValue(&toCopyItem->GetValue());
}

void SUnrealLuaStateViewWidget::RequestPasteStateViewItem(const TWeakPtr<FUnrealLuaStateViewKeyValueEntry>& parentToInsertAt)
{
	const FLuaValue* clipBoardValue = this->Session->GetClipboardValue();
	if (!clipBoardValue)
	{
		return;
	}
	if (!parentToInsertAt.IsValid())
	{
		return;
	}
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> parent = parentToInsertAt.Pin();
	if (!parent->IsTableValue())
	{
		return;
	}
	sol::table tbl = parent->GetValue<FLuaTableHandle>().GetTable();
	if (!tbl.valid())
	{
		return;
	}
	tbl[0] = clipBoardValue->GetValue(tbl.lua_state());
}
#undef LOCTEXT_NAMESPACE
