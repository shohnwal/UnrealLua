// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaStateView/WatchedUnrealLuaStateViewValue.h"

#include "SlateOptMacros.h"
#include "Tools/LuaStateView/UnrealLuaStateViewKeyValueEntry.h"
#include "Widgets/Text/STextBlock.h"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SWatchedUnrealLuaStateViewValue::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SNew(STextBlock)
		.Text(FText::AsCultureInvariant(InArgs._WatchedValueEntry->GetKeyDisplyName()))
	]; 
	this->WatchedValueEntry = InArgs._WatchedValueEntry;
}

TSharedPtr<FUnrealLuaStateViewKeyValueEntry> SWatchedUnrealLuaStateViewValue::GetWatchedValueEntry() const
{
	return this->WatchedValueEntry.Pin();
}

void SWatchedUnrealLuaStateViewValue::TickUpdate(sol::state_view& lua)
{
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> entry = this->GetWatchedValueEntry();
	if (!entry.IsValid())
	{
		return;
	}
	entry->TickUpdate(lua);
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION
