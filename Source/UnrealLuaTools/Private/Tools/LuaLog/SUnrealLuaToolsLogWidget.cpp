// Fill out your copyright notice in the Description page of Project Settings.


#include "Tools/LuaLog/SUnrealLuaToolsLogWidget.h"
#include "Session/UnrealLuaToolsEditorSession.h"
#include "SlateOptMacros.h"
#include "Engine/World.h"
#include "Subsystem/UnrealLuaTools.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Utility/WidgetStyles.h"
#include "Widgets/Input/SButton.h"
BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SUnrealLuaToolsLogWidget::Construct(const FArguments& InArgs)
{
	SGamescreenDockableWindowWidget::Construct(SGamescreenDockableWindowWidget::FArguments()
	.ExternalWindowAnchors(InArgs._ExternalWindowAnchors)
	.ExternalWindowSize(InArgs._ExternalWindowSize)
	.ExternalWindowPosition(InArgs._ExternalWindowPosition)
	.GameScreenAnchors(InArgs._GameScreenAnchors)
	.BackgroundColor(InArgs._BackgroundColor)
	.Title(InArgs._Title)
	.Session(InArgs._Session)
	.GameScreenAlignment(InArgs._GameScreenAlignment)
	.InitiallyHidden(InArgs._InitiallyHidden)
	.StartAsWindow(InArgs._StartAsWindow)
	.ExternalWindowSizingRule(InArgs._ExternalWindowSizingRule)
	.DockingMode(InArgs._DockingMode)
	.AllowViewModeSwitch(InArgs._AllowViewModeSwitch)
	);
	
	this->WindowBodyVBox->AddSlot()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		[
			SNew(SButton)
			.Text(FText::FromString("Toggle Pause"))
			.TextStyle(&UnrealLuaTools::SlateStyles::GetEditableTextBoxStyle()->TextStyle)
			.OnClicked(this, &SUnrealLuaToolsLogWidget::NotifyResumeGameButtonClicked)	
		]
		+ SHorizontalBox::Slot()
		[
			SNew(SButton)
			.Text(FText::FromString("Clear Log"))
			.TextStyle(&UnrealLuaTools::SlateStyles::GetEditableTextBoxStyle()->TextStyle)
			.OnClicked(this, &SUnrealLuaToolsLogWidget::NotifyClearLogButtonClicked)
		]
	]
	.AutoHeight();
	this->WindowBodyVBox->AddSlot()
	[
		SNew(SBox)
		.MaxDesiredHeight(300.0f) // Prevents the list from growing taller than 300px
		[
			SAssignNew(LogList, SListView<TSharedPtr<FUnrealLuaToolsLogEntry>>)
			.ListItemsSource(&LogListElements)
			.OnGenerateRow(this, &SUnrealLuaToolsLogWidget::NotifyLogListGenerateRow)
		]
	]
	.FillHeight(1.0f) 
	.Padding(FMargin(10))
	.HAlign(HAlign_Fill);
	
	
	UUnrealLuaTools::Get()->GetOnLuaLogEventDelegate().AddSP(this, &SUnrealLuaToolsLogWidget::NotifyLuaLogEvent);
}
END_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SUnrealLuaToolsLogWidget::NotifyLuaLogEvent(FLuaLogContext logEvent)
{
	if (logEvent.World != nullptr && this->Session->GetWorld() != logEvent.World)
	{
		//Log event does not belong to our world
		return;
	}
	auto logEntry = MakeShared<FUnrealLuaToolsLogEntry>(FUnrealLuaToolsLogEntry{logEvent.Actor, logEvent.LogType, logEvent.Message});
	this->LogListElements.Add(logEntry);
	this->LogList->RequestListRefresh();
}

TSharedRef<ITableRow> SUnrealLuaToolsLogWidget::NotifyLogListGenerateRow(TSharedPtr<FUnrealLuaToolsLogEntry> logEntry, const TSharedRef<STableViewBase>& tableViewBase)
{
	auto rowWidget = SNew(SHorizontalBox)
		+SHorizontalBox::Slot()
		[
			SNew(STextBlock)
			.Text(FText::FromString(logEntry->Message))
		]
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		.HAlign(HAlign_Fill);
	return
		SNew( STableRow< TSharedPtr<FString> >, tableViewBase )
		[
			rowWidget
		];
}

FReply SUnrealLuaToolsLogWidget::NotifyResumeGameButtonClicked() const
{
	if (!this->Session.IsValid())
	{
		return FReply::Handled();
	}
	UWorld* world = this->Session->GetWorld();
	if (!world)
	{
		return FReply::Handled();	
	}
	UGameplayStatics::SetGamePaused(world, !world->IsPaused());
	return FReply::Handled();
}

FReply SUnrealLuaToolsLogWidget::NotifyClearLogButtonClicked()
{
	this->LogListElements.Empty();
	this->LogList->RequestListRefresh();
	return FReply::Handled();
}
