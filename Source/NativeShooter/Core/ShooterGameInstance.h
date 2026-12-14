#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "ShooterGameInstance.generated.h"

class UShooterSaveGame;

/** One LAN game found on the network. */
struct FLanServerInfo
{
	FString Name;
	int32 CurrentPlayers = 0;
	int32 MaxPlayers = 0;
	int32 PingMs = 0;
};

DECLARE_MULTICAST_DELEGATE(FOnShooterServerListChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnShooterStatusChanged, const FString&);

/**
 * Lives for the whole app run: holds the local player profile (save game) and
 * wraps hosting / finding / joining LAN games through the Null online subsystem.
 */
UCLASS()
class NATIVESHOOTER_API UShooterGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	// ---- Profile (saved locally) ----
	FString GetPlayerName() const;
	void SetPlayerName(const FString& NewName);
	FName GetPrimaryWeaponId() const;
	FName GetSecondaryWeaponId() const;
	void SaveProfile();

	// ---- LAN multiplayer ----
	void HostLanGame(const FString& ServerName);
	void FindLanGames();
	void JoinFoundServer(int32 Index);
	void JoinAddress(const FString& Address);
	void ReturnToMainMenu();

	const TArray<FLanServerInfo>& GetFoundServers() const { return FoundServers; }
	bool IsSearching() const { return bSearching; }

	FOnShooterServerListChanged OnServerListChanged;
	FOnShooterStatusChanged OnStatusChanged;

private:
	void LoadProfile();
	void SetStatus(const FString& Text);
	IOnlineSessionPtr GetSessions() const;

	void CreateLanSession();
	void StartListenServer();

	void OnDestroyBeforeHostComplete(FName SessionName, bool bWasSuccessful);
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	UPROPERTY()
	TObjectPtr<UShooterSaveGame> Profile;

	TSharedPtr<FOnlineSessionSearch> SessionSearch;
	TArray<FOnlineSessionSearchResult> FoundResults;
	TArray<FLanServerInfo> FoundServers;

	FString PendingServerName;
	bool bSearching = false;

	FDelegateHandle DestroyHandle;
	FDelegateHandle CreateHandle;
	FDelegateHandle FindHandle;
	FDelegateHandle JoinHandle;
};
