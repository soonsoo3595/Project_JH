#include "Core/DeadLockProfiler.h"
#include "Core/CoreTLS.h"
#include "Core/CoreMacro.h"
#include <cstdio>

void DeadLockProfiler::PushLock(const char* name)
{
	CORE_ASSERT(name != nullptr);
	LockGuard guard(_lock);
	const String key(name);
	auto found = _nameToId.find(key);
	int32 lockId;
	if (found == _nameToId.end())
	{
		lockId = static_cast<int32>(_idToName.size());
		_nameToId.emplace(key, lockId);
		_idToName.push_back(key);
	}
	else
	{
		lockId = found->second;
	}
	// 이미 소유한 락의 재진입은 새로운 순서 제약이 아니다.
	bool recursive = false;
	Stack<int32> held = LLockStack;
	while (held.empty() == false)
	{
		if (held.top() == lockId)
		{
			recursive = true;
			break;
		}
		held.pop();
	}
	if (LLockStack.empty() == false && recursive == false)
	{
		const int32 previous = LLockStack.top();
		if (_lockHistory[previous].insert(lockId).second)
		{
			CheckCycleLocked();
		}
	}
	LLockStack.push(lockId);
}

void DeadLockProfiler::PopLock(const char* name)
{
	CORE_ASSERT(name != nullptr);
	LockGuard guard(_lock);
	auto found = _nameToId.find(String(name));
	CORE_ASSERT(found != _nameToId.end());
	CORE_ASSERT(LLockStack.empty() == false && LLockStack.top() == found->second);
	LLockStack.pop();
}

void DeadLockProfiler::CheckCycle()
{
	LockGuard guard(_lock);
	CheckCycleLocked();
}

void DeadLockProfiler::CheckCycleLocked()
{
	const int32 count = static_cast<int32>(_idToName.size());
	_discoveredOrder.assign(count, -1);
	_finished.assign(count, false);
	_parent.assign(count, -1);
	_discoveredCount = 0;
	for (int32 index = 0; index < count; ++index)
	{
		Dfs(index);
	}
}

void DeadLockProfiler::Dfs(int32 here)
{
	if (_discoveredOrder[here] != -1)
	{
		return;
	}
	_discoveredOrder[here] = _discoveredCount++;
	auto found = _lockHistory.find(here);
	if (found != _lockHistory.end())
	{
		for (int32 there : found->second)
		{
			if (_discoveredOrder[there] == -1)
			{
				_parent[there] = here;
				Dfs(there);
			}
			else if (_finished[there] == false)
			{
				std::fprintf(stderr, "잠금 순서 사이클: %s -> %s\n", _idToName[here].c_str(), _idToName[there].c_str());
				for (int32 node = here; node != there; node = _parent[node])
				{
					std::fprintf(stderr, "%s -> %s\n", _idToName[_parent[node]].c_str(), _idToName[node].c_str());
				}
				CORE_ASSERT(false && "DEADLOCK_DETECTED");
			}
		}
	}
	_finished[here] = true;
}

