#pragma once

#include "Core/Session.h"

class TextServerSession : public PacketSession
{
protected:
	bool ProcessRecvPacket(BYTE* buffer, int32 length) override;
};
