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
	Protocol::C_TEXT_REQUEST request;
	const int32 headerSize = static_cast<int32>(sizeof(PacketHeader));
	if (TextPacket::ReadId(buffer) != static_cast<uint16>(TextPacketId::C_TEXT_REQUEST)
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
	StatusCode result = TextPacket::MakeBuffer(TextPacketId::S_TEXT_BROADCAST, broadcast, broadcastBuffer);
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
	result = TextPacket::MakeBuffer(TextPacketId::S_TEXT_RESULT, response, responseBuffer);
	if (result == StatusCode::SC_SUCCESS)
	{
		result = Send(responseBuffer);
	}
	if (result != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("텍스트 처리 결과 송신 실패: %s", GetStatusMessage(result));
	}
}
