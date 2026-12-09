#pragma once

#include "Core/Session.h"

class TextServerSession : public PacketSession
{
protected:
	void OnRecvPacket(BYTE* buffer, int32 length) override;
};
