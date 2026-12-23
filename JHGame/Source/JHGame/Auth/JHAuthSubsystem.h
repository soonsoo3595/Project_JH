// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Game/JHSubsystemBase.h"
#include "JHProtocol.h"
#include "JHAuthSubsystem.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FJHLoginCompleted, EJHStatusCode);

// 공개 API와 결과 통지는 게임 스레드 전용이다.
UCLASS()
class JHGAME_API UJHAuthSubsystem : public UJHSubsystemBase
{
	GENERATED_BODY()

public:
	UJHAuthSubsystem() = default;

	virtual void Initialize(FSubsystemCollectionBase& InCollection) override;
	virtual void Deinitialize() override;

	// Success는 요청 접수다. 인증 성공은 OnLoginCompleted에서 확인한다.
	EJHStatusCode RequestLogin(const FString& InEmail, const FString& InPassword);
	bool IsLoginPending() const;
	bool IsLoggedIn() const;

public:
	FJHLoginCompleted OnLoginCompleted;

protected:
	// Network 연결 지점. Success 반환 시 현재 요청의 최종 결과를 나중에 통지해야 한다.
	// 결과를 이 함수 안에서 동기 호출하지 않으며, 입력 참조를 호출 이후 보관하지 않는다.
	virtual EJHStatusCode SendLoginRequest(const FString& InEmail, const FString& InPassword);

	// 현재 요청에 대응하는 결과만 게임 스레드에서 전달한다. 즉시 거부에는 호출하지 않는다.
	void HandleLoginCompleted(const EJHStatusCode InStatusCode);

private:
	EJHStatusCode ValidateLoginInput(const FString& InEmail, const FString& InPassword) const;
	void HandleLoginResponse(const EJHStatusCode InStatusCode, bool bInSuccess);
	void HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload);

private:
	bool bLoginPending = false;
	bool bLoggedIn = false;
};
