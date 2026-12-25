#pragma once

#include "CoreMinimal.h"
#include "Internationalization/Text.h"

// Success는 해당 작업의 성공이다. 비동기 요청의 즉시 반환에서는 접수 성공만 의미한다.
enum class EJHStatusCode : int32
{
	Success = 0,
	AuthInvalidEmail,
	AuthMissingPassword,
	AuthAlreadyPending,
	AuthLoginRejected,
	NetworkNotConnected,
	NetworkBusy,
	NetworkPacketTooLarge,
	NetworkSendFailed,
	NetworkSerializeFailed,
	NetworkDisconnected,
	NetworkReceiveFailed,
	NetworkResponseTimeout,
	NetworkInvalidPacketId,
	ChatEmptyMessage,
	ChatSendRejected
};

inline FText GetJHStatusMessage(const EJHStatusCode InStatusCode)
{
	switch (InStatusCode)
	{
	case EJHStatusCode::Success:
		return NSLOCTEXT("JHStatusCode", "Success", "정상적으로 처리되었습니다.");
	case EJHStatusCode::AuthInvalidEmail:
		return NSLOCTEXT("JHStatusCode", "AuthInvalidEmail", "이메일 형식을 확인해 주세요.");
	case EJHStatusCode::AuthMissingPassword:
		return NSLOCTEXT("JHStatusCode", "AuthMissingPassword", "비밀번호를 입력해 주세요.");
	case EJHStatusCode::AuthAlreadyPending:
		return NSLOCTEXT("JHStatusCode", "AuthAlreadyPending", "로그인 요청을 처리하고 있습니다.");
	case EJHStatusCode::AuthLoginRejected:
		return NSLOCTEXT("JHStatusCode", "AuthLoginRejected", "로그인 요청이 거부되었습니다.");
	case EJHStatusCode::NetworkNotConnected:
		return NSLOCTEXT("JHStatusCode", "NetworkNotConnected", "서버에 연결되어 있지 않습니다.");
	case EJHStatusCode::NetworkBusy:
		return NSLOCTEXT("JHStatusCode", "NetworkBusy", "다른 패킷을 전송하고 있습니다.");
	case EJHStatusCode::NetworkPacketTooLarge:
		return NSLOCTEXT("JHStatusCode", "NetworkPacketTooLarge", "패킷의 크기가 너무 큽니다.");
	case EJHStatusCode::NetworkSendFailed:
		return NSLOCTEXT("JHStatusCode", "NetworkSendFailed", "서버로 패킷을 전송하지 못했습니다.");
	case EJHStatusCode::NetworkSerializeFailed:
		return NSLOCTEXT("JHStatusCode", "NetworkSerializeFailed", "패킷을 생성하지 못했습니다.");
	case EJHStatusCode::NetworkDisconnected:
		return NSLOCTEXT("JHStatusCode", "NetworkDisconnected", "서버 연결이 종료되었습니다.");
	case EJHStatusCode::NetworkReceiveFailed:
		return NSLOCTEXT("JHStatusCode", "NetworkReceiveFailed", "서버 패킷을 처리하지 못했습니다.");
	case EJHStatusCode::NetworkResponseTimeout:
		return NSLOCTEXT("JHStatusCode", "NetworkResponseTimeout", "서버 응답 시간이 초과되었습니다.");
	case EJHStatusCode::NetworkInvalidPacketId:
		return NSLOCTEXT("JHStatusCode", "NetworkInvalidPacketId", "유효하지 않은 패킷 ID입니다.");
	case EJHStatusCode::ChatEmptyMessage:
		return NSLOCTEXT("JHStatusCode", "ChatEmptyMessage", "메시지를 입력해 주세요.");
	case EJHStatusCode::ChatSendRejected:
		return NSLOCTEXT("JHStatusCode", "ChatSendRejected", "서버가 메시지 전송을 거절했습니다.");
	default:
		return NSLOCTEXT("JHStatusCode", "Unknown", "알 수 없는 오류가 발생했습니다.");
	}
}
