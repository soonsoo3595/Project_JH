// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Game/JHSubsystemBase.h"
#include "JHAuthSubsystem.generated.h"

namespace Protocol
{
	class S_LOGIN_RESULT;
}

DECLARE_MULTICAST_DELEGATE_OneParam(FJHLoginCompleted, EJHStatusCode);

// 공개 API와 결과 통지는 게임 스레드 전용이다.
UCLASS()
class JHGAME_API UJHAuthSubsystem : public UJHSubsystemBase
{
	GENERATED_BODY()

public:
	UJHAuthSubsystem() = default;

	virtual void Deinitialize() override;

	// Success는 요청 접수다. 임시 로그인 결과는 OnLoginCompleted에서 확인한다.
	EJHStatusCode RequestLogin(const FString& InEmail, const FString& InPassword);
	bool IsLoginPending() const;
	bool IsLoggedIn() const;

public:
	FJHLoginCompleted OnLoginCompleted;

protected:
	// 임시 로그인은 요청 번호만 전송한다. Success 반환 시 최종 결과는 응답 콜백에서 통지한다.
	virtual EJHStatusCode SendLoginRequest();

	// 현재 요청에 대응하는 결과만 게임 스레드에서 전달한다. 즉시 거부에는 호출하지 않는다.
	void HandleLoginCompleted(const EJHStatusCode InStatusCode);

private:
	void HandleLoginResponse(const EJHStatusCode InStatusCode, const Protocol::S_LOGIN_RESULT* InResponse);
	EJHStatusCode ValidateLoginInput(const FString& InEmail, const FString& InPassword) const;

private:
	bool bLoginPending = false;
	bool bLoggedIn = false;
};
