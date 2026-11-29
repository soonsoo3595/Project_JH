#pragma once
#include "Core/Container.h"

// 잠금 이름별 획득 순서의 사이클을 진단한다. 내부 동기화는 표준 Mutex를 쓴다.
class DeadLockProfiler
{
public:
	void PushLock(const char* name);
	void PopLock(const char* name);
	void CheckCycle();
private:
	void CheckCycleLocked();
	void Dfs(int32 index);
	HashMap<String, int32> _nameToId;
	Vector<String> _idToName;
	Map<int32, Set<int32>> _lockHistory;
	Mutex _lock;
	Vector<int32> _discoveredOrder;
	int32 _discoveredCount = 0;
	Vector<bool> _finished;
	Vector<int32> _parent;
};

