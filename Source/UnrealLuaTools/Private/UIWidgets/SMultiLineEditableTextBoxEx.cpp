// Fill out your copyright notice in the Description page of Project Settings.


#include "UIWidgets/SMultiLineEditableTextBoxEx.h"
#include "SlateOptMacros.h"
#include "VectorTypes.h"
#include "Components/HorizontalBox.h"
#include "Utility/LuaLogMacros.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Text/STextBlock.h"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SMultiLineEditableTextBoxEx::Construct(const FArguments& InArgs)
{
	SMultiLineEditableTextBox::Construct(SMultiLineEditableTextBox::FArguments()
	.Style(InArgs._Style)
	.Marshaller(InArgs._Marshaller)
	.Text(InArgs._Text)
	.HintText(InArgs._HintText)
	.SearchText(InArgs._SearchText)
	.Font(InArgs._Font)
	.ForegroundColor(InArgs._ForegroundColor)
	.ReadOnlyForegroundColor(InArgs._ReadOnlyForegroundColor)
	.FocusedForegroundColor(InArgs._FocusedForegroundColor)
	.Justification(InArgs._Justification)
	.MaximumLength(InArgs._MaximumLength)
	.LineHeightPercentage(InArgs._LineHeightPercentage)
	.IsReadOnly( InArgs._IsReadOnly )
	.AllowMultiLine( InArgs._AllowMultiLine )
	.IsCaretMovedWhenGainFocus ( InArgs._IsCaretMovedWhenGainFocus )
	.SelectAllTextWhenFocused( InArgs._SelectAllTextWhenFocused )
	.ClearTextSelectionOnFocusLoss( InArgs._ClearTextSelectionOnFocusLoss )
	.RevertTextOnEscape( InArgs._RevertTextOnEscape )
	.ClearKeyboardFocusOnCommit( InArgs._ClearKeyboardFocusOnCommit )
	.AllowContextMenu(InArgs._AllowContextMenu)
	.AlwaysShowScrollbars( InArgs._AlwaysShowScrollbars )
	.HScrollBar(InArgs._HScrollBar)
	.VScrollBar(InArgs._VScrollBar)
	.WrapTextAt(InArgs._WrapTextAt)
	.AutoWrapText(InArgs._AutoWrapText)
	.WrappingPolicy(InArgs._WrappingPolicy)
	.SelectAllTextOnCommit( InArgs._SelectAllTextOnCommit )
	.SelectWordOnMouseDoubleClick( InArgs._SelectWordOnMouseDoubleClick )
	.BackgroundColor(InArgs._BackgroundColor)		
	.Padding(InArgs._Padding)
	.Margin(InArgs._Margin)
	.ErrorReporting(InArgs._ErrorReporting)
	.ModiferKeyForNewLine(InArgs._ModiferKeyForNewLine)
	.VirtualKeyboardOptions(InArgs._VirtualKeyboardOptions)
	.VirtualKeyboardTrigger(InArgs._VirtualKeyboardTrigger)
	.VirtualKeyboardDismissAction(InArgs._VirtualKeyboardDismissAction)
	.TextShapingMethod(InArgs._TextShapingMethod)
	.TextFlowDirection(InArgs._TextFlowDirection)
	.OverflowPolicy(InArgs._OverflowPolicy)
	.HScrollBarPadding(InArgs._HScrollBarPadding)
	.VScrollBarPadding(InArgs._VScrollBarPadding)
	//.OnContextMenuOpening(InArgs._OnContextMenuOpening)
	.OnContextMenuOpening(InArgs._OnContextMenuOpening)
	.OnIsTypedCharValid(InArgs._OnIsTypedCharValid)
	.OnTextChanged(this, &SMultiLineEditableTextBoxEx::NotifyTextChanged)
	.OnTextCommitted(InArgs._OnTextCommitted)
	.OnVerifyTextChanged(InArgs._OnVerifyTextChanged)
	.OnHScrollBarUserScrolled(InArgs._OnHScrollBarUserScrolled)
	.OnVScrollBarUserScrolled(InArgs._OnVScrollBarUserScrolled)
	.OnCursorMoved(InArgs._OnCursorMoved)
	.OnKeyCharHandler(InArgs._OnKeyCharHandler)
	.OnKeyDownHandler_Raw(this, &SMultiLineEditableTextBoxEx::NotifyTextKeyDown)
	.ContextMenuExtender_Raw(this, &SMultiLineEditableTextBoxEx::ExtendContextMenu)
	.CreateSlateTextLayout(InArgs._CreateSlateTextLayout)
	);
	
	this->OnTextChanged = InArgs._OnTextChanged;

	bool showLineNumbers = InArgs._ShowLineNumbers;
	if (showLineNumbers)
	{
		this->Box->InsertSlot(0)
		.Padding(2, 0, 8, 0)
		.AutoWidth()
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			[
				SNew(SBox)
				[
					SAssignNew(LineNumbersScrollBox, SListView<TSharedPtr<FUnreaLLuaMultilineTextBoxLineNumberData>>)
					.ListItemsSource(&LineNumbersItems)
					.Orientation(Orient_Vertical)
					.ScrollbarVisibility(EVisibility::Collapsed)
					.ConsumeMouseWheel(EConsumeMouseWheel::Never)
					.AllowOverscroll(EAllowOverscroll::Yes)
					.OnGenerateRow(this, &SMultiLineEditableTextBoxEx::OnGenerateNumbersListItem )
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SAssignNew(LineNumbersPadding, SSpacer)
				.Size(FVector2D(4.0f, 11.0f))
				.Visibility(EVisibility::Collapsed)
			]
		];
	}
	
	this->OnKeyDownHandler = InArgs._OnKeyDownHandler;
	
	UnrealLuaTools::SlateStyles::GetOnStyleChangedDelegate().AddSPLambda(this, [this]()
	{
		this->SetStyle(UnrealLuaTools::SlateStyles::GetEditableTextBoxStyle());
		
		if (this->LineNumbersScrollBox.IsValid())
		{
			for (auto item : this->LineNumbersItems)
			{
				if (item->TextBlock.IsValid())
				{
					TSharedPtr<STextBlock> ptr = item->TextBlock.Pin();
					ptr->SetTextStyle(&UnrealLuaTools::SlateStyles::GetLuaSyntaxStyle().CommentTextStyle);
					ptr->SetFont(UnrealLuaTools::SlateStyles::GetLuaSyntaxStyle().CommentTextStyle.Font);
					ptr->Invalidate(EInvalidateWidgetReason::Layout);
				}
			}
			this->LineNumbersScrollBox->RequestListRefresh();	
		}
	});
	
}
END_SLATE_FUNCTION_BUILD_OPTIMIZATION

void SMultiLineEditableTextBoxEx::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SMultiLineEditableTextBox::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (this->LineNumbersScrollBox.IsValid() && LineNumbersScrollBox.IsValid() && this->GetEditableText()->GetVScrollBar().IsValid())
	{
		// DistanceFromTop() returns the normalized top position (0.0 to 1.0 - ThumbSizeFraction)
		const double DistanceFromTop = this->GetEditableText()->GetVScrollBar()->DistanceFromTop();
		const float TotalContentHeight = this->LineNumbersScrollBox->GetDesiredSize().Y;
		const int32 NumItems = this->LineNumbersScrollBox->GetNumItemsBeingObserved();
		const double scrollOffset = DistanceFromTop * NumItems;
		if (this->LineNumbersScrollBox->GetScrollOffset() != scrollOffset)
		{
			this->LineNumbersScrollBox->SetScrollOffset(scrollOffset);
		}
		
		if (this->LineNumbersPadding->GetVisibility() == EVisibility::Collapsed && this->GetEditableText()->GetHScrollBar()->IsNeeded())
		{
			this->LineNumbersPadding->SetVisibility(EVisibility::HitTestInvisible);
		}
		else if (this->LineNumbersPadding->GetVisibility() == EVisibility::HitTestInvisible && !this->GetEditableText()->GetHScrollBar()->IsNeeded())
		{
			this->LineNumbersPadding->SetVisibility(EVisibility::Collapsed);
		}
	}
}

void SMultiLineEditableTextBoxEx::NotifyTextChanged(const FText& text)
{
	this->UpdateLineNumbers();
}

FReply SMultiLineEditableTextBoxEx::NotifyTextKeyDown(const FGeometry& geometry, const FKeyEvent& keyEvent)
{
	if (keyEvent.GetKey() == EKeys::Tab)
	{
		if (!keyEvent.GetModifierKeys().AnyModifiersDown())
		{
			this->InsertTextAtCursor(FString{"\t"});
			return FReply::Handled();
		}
		else if (keyEvent.GetModifierKeys().IsShiftDown())
		{
			FTextLocation currentLoc = this->GetCursorLocation();
			int32 line = currentLoc.GetLineIndex();
			int32 offset = currentLoc.GetOffset();
			if (offset > 0)
			{
				FString currentLine{};
				this->GetCurrentTextLine(currentLine);
				if (currentLine[offset] == '\t' || currentLine[offset] == ' ')
				{
					currentLine.RemoveAt(offset);
				}
			}
		}
	}

	if (this->OnKeyDownHandler.IsBound())
	{
		return this->OnKeyDownHandler.Execute(geometry, keyEvent);
	}

	return FReply::Unhandled();
}

TSharedPtr<SMultiLineEditableText> SMultiLineEditableTextBoxEx::GetEditableText() const
{
	return this->EditableText;
}

void SMultiLineEditableTextBoxEx::DeleteSelectedText()
{
	this->EditableText->DeleteSelectedText();
}


void SMultiLineEditableTextBoxEx::NotifyInsertTextFromContextMenu(FString text)
{
	this->InsertTextAtCursor(text);
}

int32 SMultiLineEditableTextBoxEx::GetNumLines() const
{
	return this->GetEditableText()->GetTextLineCount();
}

FTextSelection SMultiLineEditableTextBoxEx::GetTextSelection() const
{
	return this->GetEditableText()->GetSelection();
}

void SMultiLineEditableTextBoxEx::UpdateLineNumbers()
{
	const int32 numLines = this->GetNumLines();
	const int32 numItems = this->LineNumbersItems.Num();
	if (numLines == numItems)
	{
		return;
	}
	else if (numItems > numLines)
	{
		//Text now has less lines than before -> pop unnecessary
		this->LineNumbersItems.SetNum(numLines);
		this->LineNumbersScrollBox->RequestListRefresh();
		return;
	}
	else
	{
		//Text now has more lines than before -> Add more items
		verify(numItems < numLines);
		int32 lineNumber = numItems + 1;
		for (; lineNumber < numLines + 1; lineNumber++)
		{
			int32 numLineNumberDigits = FMath::Floor(FMath::LogX(10.f, static_cast<float>(lineNumber))) + 1;
			this->LineNumbersItems.Emplace(MakeShared<FUnreaLLuaMultilineTextBoxLineNumberData>(nullptr, nullptr, lineNumber, numLineNumberDigits, false));
		}
		this->LineNumbersScrollBox->RequestListRefresh();
	}
}

void SMultiLineEditableTextBoxEx::NotifyLineNumberButtonPressed(int32 lineNumber)
{
	int32 index = lineNumber - 1;
	if (!this->LineNumbersItems.IsValidIndex(index))
	{
		return;
	}
	TSharedPtr<FUnreaLLuaMultilineTextBoxLineNumberData> item = this->LineNumbersItems[index];
	item->LineBreak = !item->LineBreak;
	if (item->Button.IsValid())
	{
		TSharedPtr<SButton> button = item->Button.Pin();
		if (item->LineBreak)
		{
			button->SetRenderOpacity(1.f);
		}
		else
		{
			button->SetRenderOpacity(0.f);
		}
	}
	return;
}

TSharedRef<ITableRow> SMultiLineEditableTextBoxEx::OnGenerateNumbersListItem(TSharedPtr<FUnreaLLuaMultilineTextBoxLineNumberData> item, const TSharedRef<STableViewBase>& tableViewBase)
{
	int32 numLines = this->LineNumbersItems.Num();
	int32 numDigitsAllItems = FMath::Floor(FMath::LogX<int32>(10.f, static_cast<float>(numLines))) + 1;
	
	int32 numPaddingSpaces = numDigitsAllItems - item->NumDigits;

	FStringBuilderBase builder;
	builder.Reserve(item->NumDigits + 1);
	while (numPaddingSpaces > 0)
	{
		builder << " ";
		numPaddingSpaces--;
	}
	builder << item->LineNumber;
	
	TSharedPtr<STextBlock> textBlock = item->TextBlock.Pin();
	if (!textBlock)
	{
		textBlock = SNew(STextBlock)
			.Text(FText::FromString(builder.GetData()))
			.TextStyle(&UnrealLuaTools::SlateStyles::GetLuaSyntaxStyle().CommentTextStyle)
			.Visibility(EVisibility::HitTestInvisible);
		item->TextBlock = textBlock;
	}

	TSharedPtr<SButton> button = item->Button.Pin();
	if (!button)
	{
		button = SNew(SButton)
		.ContentPadding(0)
		.RenderOpacity(item->LineBreak ? 1.f : 0.f)
		.ButtonColorAndOpacity(FSlateColor{FLinearColor{1.f,0.5f,0.5f,1}});
		
		FOnClicked del;
		del.BindSPLambda(this, [this, lineNumber = item->LineNumber]()
		{
			this->NotifyLineNumberButtonPressed(lineNumber);
			return FReply::Handled();
		});
		button->SetOnClicked(del);
		item->Button = button;
	}

	return SNew(STableRow< TSharedPtr<FString> >, tableViewBase )
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			button.ToSharedRef()	
		]
		+ SOverlay::Slot()
		[
			textBlock.ToSharedRef()
		]
	];
}

TSharedRef<SMultiLineEditableTextBoxEx> SMultiLineEditableTextBoxEx::GetEditableTextBox()
{
	return this->SharedThis(this);	
}

void SMultiLineEditableTextBoxEx::SelectText(const FTextLocation& InSelectionStart, const FTextLocation& InCursorLocation)
{
	this->GetEditableText()->SelectText(InSelectionStart, InCursorLocation);
}

void SMultiLineEditableTextBoxEx::ExtendContextMenu(FMenuBuilder& menuBuilder)
{
}
