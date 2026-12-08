#include "Core/CoreTLS.h"

thread_local uint32 LThreadId = 0;
thread_local uint64 LEndTickCount = 0;
thread_local Stack<int32> LLockStack;
// 청크 반환 시 락 진단을 쓰므로 락 스택보다 먼저 소멸해야 한다.
thread_local SendBufferChunkRef LSendBufferChunk;
thread_local JobQueue* LCurrentJobQueue = nullptr;
