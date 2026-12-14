#include "UI/ShooterMenuWidgets.h"

#include "Core/ShooterGameInstance.h"

#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	TSharedRef<SWidget> MakeButton(const FString& Label, const FOnClicked& OnClicked)
	{
		return SNew(SButton)
			.HAlign(HAlign_Center)
			.ContentPadding(FMargin(14.f, 8.f))
			.OnClicked(OnClicked)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
				.Text(FText::FromString(Label))
			];
	}

	TSharedRef<SWidget> MakeHeading(const FString& Text)
	{
		return SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.65f, 0.15f)))
			.Text(FText::FromString(Text));
	}
}

// ---------------------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------------------

SMainMenuWidget::SMainMenuWidget()
	: PanelBrush(FLinearColor(0.02f, 0.025f, 0.03f, 0.85f))
{
}

void SMainMenuWidget::Construct(const FArguments& InArgs)
{
	GameInstance = InArgs._GameInstance;
	UShooterGameInstance* GI = GameInstance.Get();

	StatusText = TEXT("Welcome! Host a game or search for one on your network.");

	if (GI)
	{
		GI->OnServerListChanged.AddSP(this, &SMainMenuWidget::RebuildServerList);
		GI->OnStatusChanged.AddSP(this, &SMainMenuWidget::HandleStatus);
	}

	ChildSlot
	.HAlign(HAlign_Left)
	.VAlign(VAlign_Center)
	.Padding(FMargin(70.f, 0.f))
	[
		SNew(SBox)
		.WidthOverride(560.f)
		[
			SNew(SBorder)
			.BorderImage(&PanelBrush)
			.Padding(FMargin(28.f))
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 38))
					.Text(FText::FromString(TEXT("NATIVE SHOOTER")))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)))
					.Text(FText::FromString(TEXT("LAN Deathmatch  -  working title")))
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
				[
					MakeHeading(TEXT("PLAYER NAME"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
				[
					SAssignNew(NameBox, SEditableTextBox)
					.Text(FText::FromString(GI ? GI->GetPlayerName() : FString(TEXT("Player"))))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
					.MinDesiredWidth(240.f)
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
				[
					MakeButton(TEXT("HOST LAN GAME"), FOnClicked::CreateSP(this, &SMainMenuWidget::OnHostClicked))
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
				[
					MakeHeading(TEXT("GAMES ON YOUR NETWORK"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
				[
					SNew(SBox)
					.MinDesiredHeight(110.f)
					[
						SAssignNew(ServerListBox, SVerticalBox)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
				[
					MakeButton(TEXT("REFRESH LIST"), FOnClicked::CreateSP(this, &SMainMenuWidget::OnRefreshClicked))
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)
				[
					MakeHeading(TEXT("JOIN BY IP"))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, 8.f, 0.f)
					[
						SAssignNew(IpBox, SEditableTextBox)
						.HintText(FText::FromString(TEXT("e.g. 192.168.0.12")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 15))
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						MakeButton(TEXT("JOIN"), FOnClicked::CreateSP(this, &SMainMenuWidget::OnJoinIpClicked))
					]
				]

				+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
					.ColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.9f, 1.f)))
					.AutoWrapText(true)
					.Text_Lambda([this]() { return FText::FromString(StatusText); })
				]

				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeButton(TEXT("QUIT"), FOnClicked::CreateSP(this, &SMainMenuWidget::OnQuitClicked))
				]
			]
		]
	];

	RebuildServerList();
}

void SMainMenuWidget::CommitPlayerName()
{
	if (UShooterGameInstance* GI = GameInstance.Get())
	{
		if (NameBox.IsValid())
		{
			GI->SetPlayerName(NameBox->GetText().ToString());
		}
	}
}

FReply SMainMenuWidget::OnHostClicked()
{
	CommitPlayerName();
	if (UShooterGameInstance* GI = GameInstance.Get())
	{
		GI->HostLanGame(GI->GetPlayerName() + TEXT("'s game"));
	}
	return FReply::Handled();
}

FReply SMainMenuWidget::OnRefreshClicked()
{
	CommitPlayerName();
	if (UShooterGameInstance* GI = GameInstance.Get())
	{
		GI->FindLanGames();
	}
	return FReply::Handled();
}

FReply SMainMenuWidget::OnJoinIpClicked()
{
	CommitPlayerName();
	if (UShooterGameInstance* GI = GameInstance.Get())
	{
		GI->JoinAddress(IpBox.IsValid() ? IpBox->GetText().ToString() : FString());
	}
	return FReply::Handled();
}

FReply SMainMenuWidget::OnQuitClicked()
{
	FPlatformMisc::RequestExit(false);
	return FReply::Handled();
}

void SMainMenuWidget::HandleStatus(const FString& NewStatus)
{
	StatusText = NewStatus;
}

void SMainMenuWidget::RebuildServerList()
{
	if (!ServerListBox.IsValid())
	{
		return;
	}
	ServerListBox->ClearChildren();

	UShooterGameInstance* GI = GameInstance.Get();
	if (!GI)
	{
		return;
	}

	const TArray<FLanServerInfo>& Servers = GI->GetFoundServers();
	if (Servers.Num() == 0)
	{
		ServerListBox->AddSlot().AutoHeight()
		[
			SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.6f, 0.6f)))
			.Text(FText::FromString(GI->IsSearching() ? TEXT("Searching...") : TEXT("(no games listed - press REFRESH LIST)")))
		];
		return;
	}

	TWeakObjectPtr<UShooterGameInstance> WeakGI = GI;
	for (int32 Index = 0; Index < Servers.Num(); ++Index)
	{
		const FLanServerInfo& Info = Servers[Index];
		const FString Label = FString::Printf(TEXT("%s    %d/%d players    %d ms"),
			*Info.Name, Info.CurrentPlayers, Info.MaxPlayers, Info.PingMs);

		ServerListBox->AddSlot().AutoHeight().Padding(0.f, 2.f)
		[
			MakeButton(Label, FOnClicked::CreateLambda([WeakGI, Index]()
			{
				if (UShooterGameInstance* G = WeakGI.Get())
				{
					G->JoinFoundServer(Index);
				}
				return FReply::Handled();
			}))
		];
	}
}

// ---------------------------------------------------------------------------
// Pause menu
// ---------------------------------------------------------------------------

SPauseMenuWidget::SPauseMenuWidget()
	: PanelBrush(FLinearColor(0.02f, 0.025f, 0.03f, 0.92f))
	, DimBrush(FLinearColor(0.f, 0.f, 0.f, 0.45f))
{
}

void SPauseMenuWidget::Construct(const FArguments& InArgs)
{
	OnResume = InArgs._OnResume;
	OnLeave = InArgs._OnLeave;
	OnQuit = InArgs._OnQuit;

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(&DimBrush)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(380.f)
			[
				SNew(SBorder)
				.BorderImage(&PanelBrush)
				.Padding(FMargin(28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 18.f)
					[
						SNew(STextBlock)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 30))
						.Text(FText::FromString(TEXT("PAUSED")))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						MakeButton(TEXT("RESUME"), FOnClicked::CreateLambda([this]() { OnResume.ExecuteIfBound(); return FReply::Handled(); }))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)
					[
						MakeButton(TEXT("LEAVE TO MAIN MENU"), FOnClicked::CreateLambda([this]() { OnLeave.ExecuteIfBound(); return FReply::Handled(); }))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						MakeButton(TEXT("QUIT GAME"), FOnClicked::CreateLambda([this]() { OnQuit.ExecuteIfBound(); return FReply::Handled(); }))
					]
				]
			]
		]
	];
}
