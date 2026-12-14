#include "Core/ShooterGameInstance.h"

#include "NativeShooter.h"
#include "Save/ShooterSaveGame.h"
#include "Weapons/ShooterWeaponCatalog.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "OnlineSubsystem.h"

namespace
{
	const FName ServerNameKey(TEXT("SERVERNAME"));
}

void UShooterGameInstance::Init()
{
	Super::Init();
	LoadProfile();
}

// ---------------------------------------------------------------------------
// Profile
// ---------------------------------------------------------------------------

void UShooterGameInstance::LoadProfile()
{
	Profile = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(ShooterConst::ProfileSlot, 0))
	{
		Profile = Cast<UShooterSaveGame>(UGameplayStatics::LoadGameFromSlot(ShooterConst::ProfileSlot, 0));
	}
	if (!Profile)
	{
		Profile = Cast<UShooterSaveGame>(UGameplayStatics::CreateSaveGameObject(UShooterSaveGame::StaticClass()));
		if (Profile)
		{
			Profile->PrimaryWeaponId = FWeaponCatalog::DefaultPrimary();
			Profile->SecondaryWeaponId = FWeaponCatalog::DefaultSecondary();
		}
		SaveProfile();
	}
}

void UShooterGameInstance::SaveProfile()
{
	if (Profile)
	{
		UGameplayStatics::SaveGameToSlot(Profile, ShooterConst::ProfileSlot, 0);
	}
}

FString UShooterGameInstance::GetPlayerName() const
{
	return Profile ? Profile->PlayerName : FString(TEXT("Player"));
}

void UShooterGameInstance::SetPlayerName(const FString& NewName)
{
	FString Clean = NewName.TrimStartAndEnd();
	if (Clean.IsEmpty())
	{
		Clean = TEXT("Player");
	}
	Clean = Clean.Left(20);

	if (Profile && Profile->PlayerName != Clean)
	{
		Profile->PlayerName = Clean;
		SaveProfile();
	}
}

FName UShooterGameInstance::GetPrimaryWeaponId() const
{
	return (Profile && !Profile->PrimaryWeaponId.IsNone()) ? Profile->PrimaryWeaponId : FWeaponCatalog::DefaultPrimary();
}

FName UShooterGameInstance::GetSecondaryWeaponId() const
{
	return (Profile && !Profile->SecondaryWeaponId.IsNone()) ? Profile->SecondaryWeaponId : FWeaponCatalog::DefaultSecondary();
}

// ---------------------------------------------------------------------------
// LAN sessions
// ---------------------------------------------------------------------------

IOnlineSessionPtr UShooterGameInstance::GetSessions() const
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	return Subsystem ? Subsystem->GetSessionInterface() : nullptr;
}

void UShooterGameInstance::SetStatus(const FString& Text)
{
	UE_LOG(LogShooter, Log, TEXT("Status: %s"), *Text);
	OnStatusChanged.Broadcast(Text);
}

void UShooterGameInstance::HostLanGame(const FString& ServerName)
{
	PendingServerName = ServerName.TrimStartAndEnd();
	if (PendingServerName.IsEmpty())
	{
		PendingServerName = GetPlayerName() + TEXT("'s game");
	}

	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		SetStatus(TEXT("No online subsystem found: starting without LAN discovery (join by IP)."));
		StartListenServer();
		return;
	}

	SetStatus(TEXT("Creating game..."));

	if (Sessions->GetNamedSession(NAME_GameSession))
	{
		// An old session is still around: remove it first, then create the new one.
		DestroyHandle = Sessions->AddOnDestroySessionCompleteDelegate_Handle(
			FOnDestroySessionCompleteDelegate::CreateUObject(this, &UShooterGameInstance::OnDestroyBeforeHostComplete));
		Sessions->DestroySession(NAME_GameSession);
		return;
	}

	CreateLanSession();
}

void UShooterGameInstance::OnDestroyBeforeHostComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnDestroySessionCompleteDelegate_Handle(DestroyHandle);
	}
	CreateLanSession();
}

void UShooterGameInstance::CreateLanSession()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		StartListenServer();
		return;
	}

	FOnlineSessionSettings Settings;
	Settings.bIsLANMatch = true;
	Settings.NumPublicConnections = ShooterConst::MaxPlayers;
	Settings.NumPrivateConnections = 0;
	Settings.bShouldAdvertise = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowInvites = false;
	Settings.bUsesPresence = false;
	Settings.bAllowJoinViaPresence = false;
	Settings.bIsDedicated = false;
	Settings.Set(ServerNameKey, PendingServerName, EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	CreateHandle = Sessions->AddOnCreateSessionCompleteDelegate_Handle(
		FOnCreateSessionCompleteDelegate::CreateUObject(this, &UShooterGameInstance::OnCreateSessionComplete));

	if (!Sessions->CreateSession(0, NAME_GameSession, Settings))
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
		SetStatus(TEXT("Could not create the LAN game."));
	}
}

void UShooterGameInstance::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnCreateSessionCompleteDelegate_Handle(CreateHandle);
	}

	if (!bWasSuccessful)
	{
		SetStatus(TEXT("Could not create the LAN game."));
		return;
	}
	StartListenServer();
}

void UShooterGameInstance::StartListenServer()
{
	const FString Options = FString::Printf(TEXT("listen?game=%s?ScoreLimit=%d?TimeLimit=%d"),
		ShooterConst::DeathmatchGameClass, ShooterConst::DefaultScoreLimit, ShooterConst::DefaultTimeLimitSeconds);
	UGameplayStatics::OpenLevel(GetWorld(), FName(ShooterConst::MapPath), /*bAbsolute*/ true, Options);
}

void UShooterGameInstance::FindLanGames()
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid())
	{
		SetStatus(TEXT("No online subsystem found: use \"Join by IP\"."));
		return;
	}
	if (bSearching)
	{
		return;
	}

	FoundResults.Reset();
	FoundServers.Reset();
	OnServerListChanged.Broadcast();

	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->bIsLanQuery = true;
	SessionSearch->MaxSearchResults = 20;

	FindHandle = Sessions->AddOnFindSessionsCompleteDelegate_Handle(
		FOnFindSessionsCompleteDelegate::CreateUObject(this, &UShooterGameInstance::OnFindSessionsComplete));

	bSearching = true;
	SetStatus(TEXT("Searching for LAN games..."));
	if (!Sessions->FindSessions(0, SessionSearch.ToSharedRef()))
	{
		bSearching = false;
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
		SetStatus(TEXT("Search could not be started."));
	}
}

void UShooterGameInstance::OnFindSessionsComplete(bool bWasSuccessful)
{
	bSearching = false;
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		Sessions->ClearOnFindSessionsCompleteDelegate_Handle(FindHandle);
	}

	FoundResults.Reset();
	FoundServers.Reset();

	if (bWasSuccessful && SessionSearch.IsValid())
	{
		for (const FOnlineSessionSearchResult& Result : SessionSearch->SearchResults)
		{
			if (!Result.IsValid())
			{
				continue;
			}

			FString Name;
			if (!Result.Session.SessionSettings.Get(ServerNameKey, Name) || Name.IsEmpty())
			{
				Name = Result.Session.OwningUserName;
			}

			FLanServerInfo Info;
			Info.Name = Name;
			Info.MaxPlayers = Result.Session.SessionSettings.NumPublicConnections;
			Info.CurrentPlayers = Info.MaxPlayers - Result.Session.NumOpenPublicConnections;
			Info.PingMs = Result.PingInMs;

			FoundResults.Add(Result);
			FoundServers.Add(Info);
		}
	}

	SetStatus(FoundServers.Num() > 0
		? FString::Printf(TEXT("Found %d LAN game(s)."), FoundServers.Num())
		: FString(TEXT("No LAN games found. Is the host in the same network?")));
	OnServerListChanged.Broadcast();
}

void UShooterGameInstance::JoinFoundServer(int32 Index)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (!Sessions.IsValid() || !FoundResults.IsValidIndex(Index))
	{
		return;
	}

	SetStatus(TEXT("Joining..."));
	JoinHandle = Sessions->AddOnJoinSessionCompleteDelegate_Handle(
		FOnJoinSessionCompleteDelegate::CreateUObject(this, &UShooterGameInstance::OnJoinSessionComplete));

	if (!Sessions->JoinSession(0, NAME_GameSession, FoundResults[Index]))
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
		SetStatus(TEXT("Could not join this game."));
	}
}

void UShooterGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSessionPtr Sessions = GetSessions();
	if (Sessions.IsValid())
	{
		Sessions->ClearOnJoinSessionCompleteDelegate_Handle(JoinHandle);
	}

	if (Result != EOnJoinSessionCompleteResult::Success || !Sessions.IsValid())
	{
		SetStatus(TEXT("Could not join this game (full or no longer available)."));
		return;
	}

	FString Address;
	if (Sessions->GetResolvedConnectString(SessionName, Address))
	{
		if (APlayerController* PC = GetFirstLocalPlayerController())
		{
			PC->ClientTravel(Address, TRAVEL_Absolute);
		}
	}
	else
	{
		SetStatus(TEXT("Could not resolve the host address."));
	}
}

void UShooterGameInstance::JoinAddress(const FString& Address)
{
	const FString Clean = Address.TrimStartAndEnd();
	if (Clean.IsEmpty())
	{
		SetStatus(TEXT("Please enter an IP address, e.g. 192.168.0.12"));
		return;
	}

	SetStatus(FString::Printf(TEXT("Connecting to %s ..."), *Clean));
	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		PC->ClientTravel(Clean, TRAVEL_Absolute);
	}
}

void UShooterGameInstance::ReturnToMainMenu()
{
	if (IOnlineSessionPtr Sessions = GetSessions())
	{
		if (Sessions->GetNamedSession(NAME_GameSession))
		{
			Sessions->DestroySession(NAME_GameSession);
		}
	}
	UGameplayStatics::OpenLevel(GetWorld(), FName(ShooterConst::MapPath), /*bAbsolute*/ true);
}
