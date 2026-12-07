// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaStateView/WatchedUnrealLuaStateViewValue.h"

#include "SlateOptMacros.h"
#include "Components/VerticalBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Subsystem/UnrealLuaTools.h"
#include "Tools/LuaStateView/UnrealLuaStateViewKeyValueEntry.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
 
namespace UnrealLuaTools::Chars
{
	static TCHAR RightArrowChar{0x25B6};
	static TCHAR DownArrowChar{0x25BC};
}
BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SWatchedUnrealLuaStateViewValue::Construct(const FArguments& InArgs)
{
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry = InArgs._WatchedValueEntry;
	this->KeyString = entry->GetKeyDisplyName();
	this->OnUObjectSelected = InArgs._OnUObjectSelected;
	this->WatchedValueEntry = InArgs._WatchedValueEntry;
	this->OnLuaValueDead = InArgs._OnLuaValueDead;
	this->OnValueAction = InArgs._OnWatchedValueAction;
	const FLuaValue& val = entry->GetValue();
	FString valStr = val.ToStringForStructBuilderEditor();
	FString typeStr = val.GetTypeString();
	bool bShowSelectObject = val.IsType<TObjectPtr<UObject>>();
	
	FString buttonString = FString::Printf(TEXT("%c %s"),UnrealLuaTools::Chars::RightArrowChar, *this->KeyString);
	
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			[
				SNew(SButton)
				[
					SAssignNew(KeyLabelText, STextBlock)
					.Text(FText::AsCultureInvariant(buttonString))
				]
				.OnClicked(this, &SWatchedUnrealLuaStateViewValue::ToggleContentVisbility)
			]
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Center)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Center)
			[
				SNew(SButton)
				.OnClicked(this, &SWatchedUnrealLuaStateViewValue::NotifyCloseButtonClicked)
				[
					SNew(STextBlock)
					.Text(FText::AsCultureInvariant("X"))
					.Visibility(EVisibility::SelfHitTestInvisible)
				]
			]
		]
		+ SVerticalBox::Slot()
		[
			SAssignNew(ValueContentBorder, SBorder)
			[
				SNew(SVerticalBox)
				+SVerticalBox::Slot()
				.AutoHeight()
				[
					//[Type  :         <Type>]
					//[Value :         <value>]
					SNew(SButton)
					.OnClicked(this, &SWatchedUnrealLuaStateViewValue::NotifyValueContentButtonPressed)
					.ToolTip(FSlateApplication::Get().MakeToolTip(FText::AsCultureInvariant("Click to edit value")))
					.ButtonColorAndOpacity(FLinearColor{0.2,0.2,0.2,1})
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						[
							SAssignNew(TypeText, STextBlock)
							.Text(FText::AsCultureInvariant(typeStr))
						]
						.AutoHeight()
						.VAlign(VAlign_Center)
						.HAlign(HAlign_Left)
						+SVerticalBox::Slot()
						[
							SAssignNew(ValueText, STextBlock)
							.Text(FText::AsCultureInvariant(valStr))						
						]
						.AutoHeight()
						.VAlign(VAlign_Center)
						.HAlign(HAlign_Left)
						+SVerticalBox::Slot()
						[
							SAssignNew(SelectUObjectButton, SButton)
							.Text(FText::AsCultureInvariant("Select Object"))
							.OnClicked(this, &SWatchedUnrealLuaStateViewValue::NotifySelectUObjectButtonClicked)
							.Visibility(bShowSelectObject ? EVisibility::Visible : EVisibility::Collapsed)
						]
						.AutoHeight()
						.VAlign(VAlign_Center)
						.HAlign(HAlign_Fill)
					]
				]
				+SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.HAlign(HAlign_Center)
					[
						SNew(SButton)
						.Text(FText::AsCultureInvariant("Edit"))
						.OnClicked(this, &SWatchedUnrealLuaStateViewValue::NotifyEditValueButtonClicked)
					]
					+SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.HAlign(HAlign_Center)
					[
						SNew(SButton)
						.Text(FText::AsCultureInvariant("Copy"))
						.OnClicked(this, &SWatchedUnrealLuaStateViewValue::NotifyCopyValueButtonClicked)
					]
					+SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.HAlign(HAlign_Center)
					[
						SNew(SButton)
						.Text(FText::AsCultureInvariant("Delete"))
						.OnClicked(this, &SWatchedUnrealLuaStateViewValue::NotifyDeleteValueButtonClicked)
					]	
				]
			]
			.Visibility(EVisibility::Collapsed)
		]
		.AutoHeight()
	];

}
END_SLATE_FUNCTION_BUILD_OPTIMIZATION

TSharedPtr<FUnrealLuaStateViewKeyValueEntry> SWatchedUnrealLuaStateViewValue::GetWatchedValueEntry() const
{
	return this->WatchedValueEntry.Pin();
}

void SWatchedUnrealLuaStateViewValue::TickUpdate(sol::state_view& lua)
{
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry = this->GetWatchedValueEntry();
	if (!entry.IsValid() || !entry->IsValid())
	{
		this->OnLuaValueDead.ExecuteIfBound(this->AsShared());
		return;
	}
	if (entry->TickUpdate(lua))
	{
		//update UI
		const FLuaValue& luaValue = entry->GetValue();
		FString valStr = luaValue.ToValueString(ELuaValueToStringFlags::StringWithParentheses);
		FString typeStr = luaValue.GetTypeString();

		this->TypeText->SetText(FText::AsCultureInvariant(typeStr));
		this->ValueText->SetText(FText::AsCultureInvariant(valStr));
		if (luaValue.IsType<TObjectPtr<UObject>>())
		{
			if (this->SelectUObjectButton->GetVisibility() != EVisibility::Visible)
			{
				this->SelectUObjectButton->SetVisibility(EVisibility::Visible);
			}
		}
		else if (this->SelectUObjectButton->GetVisibility() != EVisibility::Collapsed)
		{
			this->SelectUObjectButton->SetVisibility(EVisibility::Collapsed);
		}		
	}
}

FReply SWatchedUnrealLuaStateViewValue::ToggleContentVisbility()
{
	if (this->ValueContentBorder->GetVisibility() == EVisibility::Collapsed)
	{
		this->ValueContentBorder->SetVisibility(EVisibility::Visible);
		FString buttonString = FString::Printf(TEXT("%c %s"),UnrealLuaTools::Chars::DownArrowChar, *this->KeyString);
		this->KeyLabelText->SetText(FText::AsCultureInvariant(buttonString));
	}
	else
	{
		this->ValueContentBorder->SetVisibility(EVisibility::Collapsed);
		FString buttonString = FString::Printf(TEXT("%c %s"),UnrealLuaTools::Chars::RightArrowChar, *this->KeyString);
		this->KeyLabelText->SetText(FText::AsCultureInvariant(buttonString));
	}
	return FReply::Handled();
}

FReply SWatchedUnrealLuaStateViewValue::NotifyValueContentButtonPressed()
{
	//create edit value window
	return FReply::Handled();
}

FReply SWatchedUnrealLuaStateViewValue::NotifySelectUObjectButtonClicked()
{
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry = this->GetWatchedValueEntry();
	if (!entry.IsValid())
	{
		this->OnLuaValueDead.ExecuteIfBound(this->AsShared());
		return FReply::Handled();
	}
	if (entry->IsValid())
	{
		//update UI
		
		const FLuaValue& luaValue = entry->GetValue();
		if (luaValue.IsType<TObjectPtr<UObject>>())
		{
			this->OnUObjectSelected.ExecuteIfBound(luaValue.Get<TObjectPtr<UObject>>());
		}
	}
	return FReply::Handled();
}

FReply SWatchedUnrealLuaStateViewValue::NotifyCloseButtonClicked()
{
	this->OnLuaValueDead.ExecuteIfBound(this->AsShared());
	return FReply::Handled();
}

FReply SWatchedUnrealLuaStateViewValue::NotifyEditValueButtonClicked()
{
	this->OnValueAction.ExecuteIfBound(this->WatchedValueEntry, UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction::EditValue);
	return FReply::Handled();
}

FReply SWatchedUnrealLuaStateViewValue::NotifyCopyValueButtonClicked()
{
	this->OnValueAction.ExecuteIfBound(this->WatchedValueEntry, UnrealLuaTools::EWatchedUnrealLuaStateViewValueAction::CopyValue);
	return FReply::Handled();
}

FReply SWatchedUnrealLuaStateViewValue::NotifyDeleteValueButtonClicked()
{
	if (this->WatchedValueEntry.IsValid())
	{
		this->WatchedValueEntry.Pin()->Delete();
	}
	return FReply::Handled();
}

