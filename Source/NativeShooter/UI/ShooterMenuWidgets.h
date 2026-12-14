#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Brushes/SlateColorBrush.h"

class SEditableTextBox;
class SVerticalBox;
class UShooterGameInstance;

/** Main menu: player name, host a LAN game, find/join LAN games, join by IP, quit. */
class SMainMenuWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMainMenuWidget) {}
		SLATE_ARGUMENT(TWeakObjectPtr<UShooterGameInstance>, GameInstance)
	SLATE_END_ARGS()

	SMainMenuWidget();

	void Construct(const FArguments& InArgs);

private:
	FReply OnHostClicked();
	FReply OnRefreshClicked();
	FReply OnJoinIpClicked();
	FReply OnQuitClicked();

	void RebuildServerList();
	void HandleStatus(const FString& NewStatus);
	void CommitPlayerName();

	TWeakObjectPtr<UShooterGameInstance> GameInstance;

	TSharedPtr<SEditableTextBox> NameBox;
	TSharedPtr<SEditableTextBox> IpBox;
	TSharedPtr<SVerticalBox> ServerListBox;

	FSlateColorBrush PanelBrush;
	FString StatusText;
};

/** In-game pause menu: resume, back to main menu, quit. */
class SPauseMenuWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPauseMenuWidget) {}
		SLATE_EVENT(FSimpleDelegate, OnResume)
		SLATE_EVENT(FSimpleDelegate, OnLeave)
		SLATE_EVENT(FSimpleDelegate, OnQuit)
	SLATE_END_ARGS()

	SPauseMenuWidget();

	void Construct(const FArguments& InArgs);

private:
	FSimpleDelegate OnResume;
	FSimpleDelegate OnLeave;
	FSimpleDelegate OnQuit;

	FSlateColorBrush PanelBrush;
	FSlateColorBrush DimBrush;
};
