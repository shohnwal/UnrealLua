// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UIWidgets/GamescreenDockableWindowWidget.h"
#include "Utility/LuaLogContext.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

/**
 * 
 */

struct UNREALLUATOOLS_API FUnrealLuaToolsLogEntry
{
	TWeakObjectPtr<UObject> SourceObject;
	ELuaLogContextType LogType;
	FString Message;
};
class UNREALLUATOOLS_API SUnrealLuaToolsLogWidget : public SGamescreenDockableWindowWidget
{
public:
	SLATE_BEGIN_ARGS(SUnrealLuaToolsLogWidget)
	{
	}
	SLATE_ARGS_GameScreenDockableWindowWidgetArgs()
		
	SLATE_END_ARGS()

	TSharedRef<ITableRow> NotifyLogListGenerateRow(TSharedPtr<FUnrealLuaToolsLogEntry> logEntry, const TSharedRef<STableViewBase>& tableViewBase);
	FReply NotifyResumeGameButtonClicked() const;
	FReply NotifyClearLogButtonClicked();
	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	
	void NotifyLuaLogEvent(FLuaLogContext logEvent);
	
	TSharedPtr<SListView<TSharedPtr<FUnrealLuaToolsLogEntry>>> LogList = {};
	TArray<TSharedPtr<FUnrealLuaToolsLogEntry>> LogListElements = {};
};
