// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "state_view.hpp"
#include "Widgets/SCompoundWidget.h"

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

	SLATE_ARGUMENT(TSharedPtr<FUnrealLuaStateViewKeyValueEntry>, WatchedValueEntry)
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	TSharedPtr<FUnrealLuaStateViewKeyValueEntry> GetWatchedValueEntry() const;
	void TickUpdate(sol::state_view& lua);

	TWeakPtr<FUnrealLuaStateViewKeyValueEntry> WatchedValueEntry = {};
};
