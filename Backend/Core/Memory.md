# 메모리 할당 모듈

사용자 요청으로 이전 프로젝트의 다음 코드를 현재 백엔드에 맞춰 가져왔다.

- [Memory.h/cpp](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/Memory.h)
- [MemoryPool.h/cpp](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/MemoryPool.h)
- [Allocator.h/cpp](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/Allocator.h)

## 구성

- `MemoryPool`: 같은 크기의 블록을 Windows SLIST로 반납·재사용한다. 비어 있으면 새 블록을 만든다. 캐시는 풀 소멸 시 해제한다.
- `Memory`: 헤더 포함 32~1024바이트는 32바이트 간격, 1152~2048은 128바이트 간격, 2304~4096은 256바이트 간격으로 풀을 선택한다. 더 큰 요청은 일반 정렬 할당으로 처리한다.
- `BaseAllocator`: 기본 정렬은 malloc/free, 더 큰 정렬은 정렬 할당/해제.
- `PoolAllocator`: Memory의 풀 할당. 기본 정렬보다 큰 타입은 별도 정렬 할당으로 처리한다.
- `Allocator`: 공통 할당 정책을 선택하는 별칭. 기본값은 PoolAllocator다.
- `StlAllocator<T>`: 표준 컨테이너가 선택한 Allocator를 사용하도록 연결하는 할당자.
- `StompAllocator`: 정렬된 데이터 끝에 접근 불가 페이지를 두는 디버깅용 할당자. 정렬 패딩 이내의 작은 초과 쓰기와 앞쪽 침범까지 모두 탐지하는 것은 아니다.

Container.h의 동적 컨테이너와 String/WString은 StlAllocator를 사용한다. Queue/Stack/PriorityQueue도 기본 기반 컨테이너를 통해 적용되며, 동적 할당이 없는 Array는 제외한다. Service의 IOCP·Session 팩토리·Listener 생성은 MakeShared를 사용한다. AcceptEvent는 Xnew로 생성하고 모든 완료 처리 후 Listener 소멸 시 Xdelete로 해제한다. Logger의 문자열·UTF-16 변환 버퍼·문자열 스트림도 선택한 할당 정책을 사용한다.

Memory 내부 두 벡터와 MemoryPool 관리 객체의 생성은 초기화 재진입을 막기 위해 기본 할당을 유지한다. 실제 블록 확보용 CRT/Windows API와 FILE·소켓 등 외부 자원은 원래 API로 해제한다. 표준 라이브러리·운영체제의 내부 할당까지 전역 교체하는 방식은 아니다. 메모리 블록 재사용과 Session 연결 수명·풀 반환은 별개이며 이 모듈이 소켓이나 IOCP를 정리하지 않는다.

## 사용

```cpp
#include "Core/Memory.h"

Session* session = Xnew<Session>();
Xdelete(session);

std::shared_ptr<Session> shared = MakeShared<Session>();
std::vector<int32, StlAllocator<int32>> values;
```

`Xnew`와 `Xdelete`는 같은 실제 타입으로 짝지어 사용한다. new/delete나 다른 할당자의 포인터와 혼용하지 않는다. `Xnew`·`Xdelete`·`StlAllocator`는 모두 Allocator 별칭을 사용한다. `MakeShared`는 객체를 Xnew/Xdelete로 관리하고 shared_ptr 제어 블록에도 StlAllocator를 전달한다. 객체와 제어 블록은 별도로 할당된다. 객체는 마지막 강한 참조가 해제될 때 소멸하며 남은 weak_ptr는 제어 블록만 유지한다.

원시 Allocate/Alloc은 할당 실패 시 nullptr를 반환한다. `Xnew`와 `StlAllocator`는 할당 실패·크기 초과 시 nullptr로 실행을 계속하지 않고 std::abort로 종료한다. 이 모듈에서 직접 throw/try-catch는 사용하지 않는다. 객체 생성자와 표준 컨테이너 자체는 기존 C++ 예외 동작을 유지하며 Xnew는 생성 실패 시 RAII로 원시 블록을 반납한다.

## 수명과 정렬

Memory는 CoreGlobal의 첫 번째 멤버이며 GMemory는 해당 객체를 가리키는 재할당 불가 포인터다. Memory → Logger → DeadLockProfiler → SendBufferManager → ThreadManager 순서로 생성하고 역순으로 소멸한다. PoolAllocator는 GMemory를 사용하며 기존 GetInstance 싱글턴과 강제 선행 호출은 제거했다. GMemory 주소는 constexpr 접근자를 통해 상수 초기화하므로 CoreGlobal의 후속 멤버 생성 중에도 주소가 준비된다. 실제 Memory 생성 전이나 소멸 후 사용할 수 있다는 의미는 아니며 다른 번역 단위의 임의 전역 객체 생성 순서까지 보장하지 않는다. 할당 정책을 사용하는 전역 객체는 CoreGlobal 안에서 수명을 관리하고, 모든 외부 객체·컨테이너·TLS 참조를 반납하고 워커를 합류한 뒤 CoreGlobal을 소멸해야 한다. 메모리 모듈만 따로 연결하는 프로그램도 소유 Memory와 GMemory 정의가 필요하다.

크기는 std::size_t로 받고 헤더 합산·STL 개수 곱셈의 오버플로를 확인한다. 풀은 MEMORY_ALLOCATION_ALIGNMENT 정렬을 보장하며 타입 정렬이 더 크면 PoolAllocator가 정렬 할당으로 우회한다. 세 할당자는 Alloc(size, alignment)와 Release(ptr, alignment)를 제공한다. alignment는 0이 아닌 2의 거듭제곱이며 기본값은 MEMORY_ALLOCATION_ALIGNMENT다. 원시 호출에서 alignment를 직접 지정했다면 Release에도 같은 값을 전달한다.

## 할당 정책 선택

Core/Allocator.h의 한 줄을 변경하고 전체를 다시 빌드한다.

```cpp
using Allocator = PoolAllocator; // 기본값
// using Allocator = BaseAllocator;
// using Allocator = StompAllocator;
```

실행 중 정책을 바꾸지 않는다. 같은 프로그램의 모든 번역 단위는 같은 별칭을 사용하며 할당한 정책으로 해제해야 한다. 각 구체 할당자와 Memory를 직접 호출하는 코드는 별칭의 영향을 받지 않는다.

Memory는 크기별 풀 관리만 담당한다. 기존 JH_USE_STOMP_ALLOCATOR/USE_STOMP_ALLOCATOR 매크로 전환은 제거했다. Stomp를 선택하면 공통 헬퍼가 StompAllocator를 직접 사용하고 큰 정렬도 보호 페이지 배치에 반영한다. 가상 메모리 사용량이 크므로 성능 비교용 기본 모드로 사용하지 않는다.

Memory 내부의 풀·조회표 컨테이너는 표준 할당자를 유지해야 한다. 이 컨테이너까지 PoolAllocator를 사용하는 컨테이너로 바꾸면 Memory 초기화가 자신에게 재진입할 수 있다.

메모리 풀의 속도 개선은 아직 벤치마크하지 않았다.
