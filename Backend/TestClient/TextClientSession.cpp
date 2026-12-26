#include "TestClient/TextClientSession.h"
#include "Protocol/TextPacket.h"
#include "Protocol/Protocol.pb.h"
#include "Core/Logger.h"

StatusCode TextClientSession::SendText(uint64 requestId, const std::string& text)
{
	Protocol::C_TEXT_REQUEST request;
	request.set_request_id(requestId);
	request.set_text(text);
	SendBufferRef buffer;
	const StatusCode result = TextPacket::MakeBuffer(Protocol::PACKET_ID_C_TEXT_REQUEST, request, buffer);
	return result == StatusCode::SC_SUCCESS ? Send(buffer) : result;
}

void TextClientSession::OnConnected()
{
	LOG_INFO("텍스트 서버 연결 완료. 한 줄을 입력하면 전송합니다.");
}

bool TextClientSession::ProcessRecvPacket(BYTE* buffer, int32 length)
{
	if (IsConnected() == false)
	{
		return true;
	}
	const int32 headerSize = static_cast<int32>(sizeof(PacketHeader));
	const BYTE* body = buffer + headerSize;
	const int32 bodySize = length - headerSize;
	switch (static_cast<Protocol::PacketId>(TextPacket::ReadId(buffer)))
	{
	case Protocol::PACKET_ID_S_TEXT_RESULT:
	{
		Protocol::S_TEXT_RESULT response;
		if (response.ParseFromArray(body, bodySize) && Protocol::TextResult_IsValid(response.result()))
		{
			LOG_INFO("TEXT_RESULT request_id=%llu result=%d", static_cast<unsigned long long>(response.request_id()), static_cast<int>(response.result()));
			return true;
		}
		break;
	}
	case Protocol::PACKET_ID_S_TEXT_BROADCAST:
	{
		Protocol::S_TEXT_BROADCAST broadcast;
		if (broadcast.ParseFromArray(body, bodySize))
		{
			// 텍스트는 서버가 전달한 메시지를 수신했을 때만 표시한다.
			LOG_INFO("TEXT_BROADCAST sender_session_id=%llu text=%s", static_cast<unsigned long long>(broadcast.sender_session_id()), broadcast.text().c_str());
			return true;
		}
		break;
	}
	default:
		break;
	}
	LOG_ERROR("잘못된 텍스트 응답 패킷");
	return false;
}
