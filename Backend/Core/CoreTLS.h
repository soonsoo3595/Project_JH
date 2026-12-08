#pragma once

#include "Core/Types.h"
#include "Core/Container.h"

// 운영체제 ID와 별개인 프로젝트 내부 스레드 ID. 초기화 전에는 0이다.
extern thread_local uint32 LThreadId;
extern thread_local SendBufferChunkRef LSendBufferChunk;
extern thread_local uint64 LEndTickCount;
extern thread_local Stack<int32> LLockStack;
extern thread_local JobQueue* LCurrentJobQueue;
