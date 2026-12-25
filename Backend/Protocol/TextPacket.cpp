#include "Protocol/TextPacket.h"
#include "Core/CoreGlobal.h"

uint16 TextPacket::ReadId(const BYTE* buffer)
{
	return static_cast<uint16>(buffer[2] | (static_cast<uint16>(buffer[3]) << 8));
}

StatusCode TextPacket::MakeBuffer(Protocol::PacketId id, const google::protobuf::MessageLite& message, OUT SendBufferRef& buffer)
{
	const int32 headerSize = static_cast<int32>(sizeof(PacketHeader));
	const std::size_t bodySize = message.ByteSizeLong();
	if (bodySize > PacketSession::MAX_PACKET_SIZE - headerSize)
	{
		return StatusCode::SC_PACKET_TOO_LARGE;
	}
	const int32 packetSize = headerSize + static_cast<int32>(bodySize);
	SendBufferRef created = GSendBufferManager->Open(packetSize);
	BYTE* data = created->GetWritePos();
	const uint16 packetId = static_cast<uint16>(id);
	data[0] = static_cast<BYTE>(packetSize & 0xff);
	data[1] = static_cast<BYTE>((packetSize >> 8) & 0xff);
	data[2] = static_cast<BYTE>(packetId & 0xff);
	data[3] = static_cast<BYTE>((packetId >> 8) & 0xff);
	if (message.SerializeToArray(data + headerSize, static_cast<int32>(bodySize)) == false)
	{
		return StatusCode::SC_PACKET_SERIALIZATION_FAILED;
	}
	const StatusCode result = created->Close(packetSize);
	if (result == StatusCode::SC_SUCCESS)
	{
		buffer = created;
	}
	return result;
}
