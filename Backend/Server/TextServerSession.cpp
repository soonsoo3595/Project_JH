#include "Server/TextServerSession.h"
#include "Protocol/TextPacket.h"
#include "Protocol/Protocol.pb.h"
#include "Core/Service.h"
#include "Core/Logger.h"

void TextServerSession::OnRecvPacket(BYTE* buffer, int32 length)
{
	if (IsConnected() == false)
	{
		return;
	}
	const int32 headerSize = static_cast<int32>(sizeof(PacketHeader));
	const uint16 packetId = TextPacket::ReadId(buffer);
	if (packetId == static_cast<uint16>(Protocol::PACKET_ID_C_LOGIN_REQUEST))
	{
		Protocol::C_LOGIN_REQUEST loginRequest;
		if (loginRequest.ParseFromArray(buffer + headerSize, length - headerSize) == false || loginRequest.request_id() == 0)
		{
			LOG_ERROR("잘못된 로그인 요청 패킷");
			(void)Disconnect();
			return;
		}

		// 임시 로그인은 계정 인증 없이 요청한 세션에만 성공을 알린다.
		Protocol::S_LOGIN_RESULT loginResponse;
		loginResponse.set_request_id(loginRequest.request_id());
		loginResponse.set_success(true);
		SendBufferRef loginBuffer;
		StatusCode loginResult = TextPacket::MakeBuffer(Protocol::PACKET_ID_S_LOGIN_RESULT, loginResponse, loginBuffer);
		if (loginResult == StatusCode::SC_SUCCESS)
		{
			loginResult = Send(loginBuffer);
		}
		if (loginResult != StatusCode::SC_SUCCESS)
		{
			LOG_ERROR("로그인 결과 송신 실패: %s", GetStatusMessage(loginResult));
			(void)Disconnect();
		}
		return;
	}

	Protocol::C_TEXT_REQUEST request;
	if (packetId != static_cast<uint16>(Protocol::PACKET_ID_C_TEXT_REQUEST)
		|| request.ParseFromArray(buffer + headerSize, length - headerSize) == false)
	{
		LOG_ERROR("잘못된 텍스트 요청 패킷");
		(void)Disconnect();
		return;
	}

	std::shared_ptr<Service> service = GetService();
	if (service == nullptr)
	{
		(void)Disconnect();
		return;
	}
	Protocol::S_TEXT_BROADCAST broadcast;
	broadcast.set_sender_session_id(GetSessionId());
	broadcast.set_text(request.text());
	SendBufferRef broadcastBuffer;
	StatusCode result = TextPacket::MakeBuffer(Protocol::PACKET_ID_S_TEXT_BROADCAST, broadcast, broadcastBuffer);
	if (result == StatusCode::SC_SUCCESS)
	{
		result = service->Broadcast(broadcastBuffer);
	}

	// 성공은 전체 세션에 송신을 요청했다는 뜻이며 원격 수신 완료를 보장하지 않는다.
	Protocol::S_TEXT_RESULT response;
	response.set_request_id(request.request_id());
	response.set_result(result == StatusCode::SC_SUCCESS ? Protocol::TEXT_RESULT_SUCCESS : Protocol::TEXT_RESULT_FAILURE);
	if (result != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("텍스트 전달 실패: %s", GetStatusMessage(result));
	}
	SendBufferRef responseBuffer;
	result = TextPacket::MakeBuffer(Protocol::PACKET_ID_S_TEXT_RESULT, response, responseBuffer);
	if (result == StatusCode::SC_SUCCESS)
	{
		result = Send(responseBuffer);
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("텍스트 처리 결과 송신 실패: %s", GetStatusMessage(result));
	}
}
