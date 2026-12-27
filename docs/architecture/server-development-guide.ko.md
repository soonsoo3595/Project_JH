# 페이크 솔라리스 | IOCP 서버 개발과 수정 기록

**Project JH · 2026년 12월 27일 · Windows C++ 백엔드와 Unreal Engine 5.8.2**

기준은 [dev에 #2 1단계를 병합한 커밋 a4b83e7](https://github.com/soonsoo3595/Project_JH/tree/a4b83e771ade65e35fad91f9f4a901a43a554a8d)이다. 본문과 그림은 이 파일 하나로 읽을 수 있다. 소스 링크는 당시 버전에 고정했다. GitHub 접속이 가능한 PC에서 열면 이후 코드가 바뀌어도 같은 위치를 볼 수 있다.

이 문서에서 가장 중요한 질문은 **클라이언트가 접속을 끊은 순간, 서버는 그 클라이언트의 메모리를 반환해도 될까?** 이다. 답은 아직 모른다는 것이다. Windows에 맡긴 작업이 남아 있는지, 다른 워커가 지금 그 세션을 처리하는지 확인해야 한다. 최근 서버 수정 대부분이 이 질문과 연결된다.

## 읽는 순서

1. 서버의 구성과 클래스별 책임
2. 채팅 한 건이 두 화면에 나타나는 과정
3. TCP에서 패킷 경계를 복원하는 방법
4. F1에서 오류 뒤의 채팅이 방송된 이유
5. F2에서 정상 응답이 시간 초과로 판정된 이유
6. 두 워커가 같은 연결을 종료하는 상황
7. 세션 상태와 서비스의 두 목록
8. 비동기 작업의 시작부터 완료까지
9. 종료 요청과 최종 정리
10. 소켓 닫기 실패와 한 번의 재시도
11. 메모리 풀과 버퍼 수명
12. 검증 결과와 남은 작업
13. 소스 읽기 순서와 면접 복습

처음 읽을 때는 2장의 채팅 흐름을 먼저 따라가자. 그다음 6장에서 같은 연결이 끊겼다고 가정하면 왜 7~10장의 관리 코드가 필요한지 이해하기 쉽다.

---

## 1. 서버의 구성과 클래스별 책임

현재 Windows UE 클라이언트 두 개가 독립 C++ 서버에 접속해 한글 메시지를 주고받는다. 클라이언트 하나를 종료해도 남은 클라이언트가 통신할 수 있고, 종료한 쪽을 새 프로세스로 실행해 다시 접속할 수 있다.

```text
UE 클라이언트 A ── TCP ──┐
                         ├── C++ 백엔드 프로세스
UE 클라이언트 B ── TCP ──┘      │
                               ├─ Listener      새 연결 수락
                               ├─ Service       세션 생성·관리·방송
                               ├─ Session A     A의 소켓·버퍼·상태
                               ├─ Session B     B의 소켓·버퍼·상태
                               └─ IOCP          완료된 작업을 워커에 전달
```

현재 로그인은 통신 확인용이다. 로그인 패킷에는 요청 번호만 담으며 계정 자격 증명을 검증하지 않는다. 실제 인증, MySQL 저장, 게임 월드의 이동·전투 동기화는 이 단계에서 구현하지 않았다.

### 각 클래스는 어떤 질문에 답하는가?

| 클래스 | 담당하는 질문 | 주요 역할 |
|---|---|---|
| [Service](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Service.cpp) | 누구를 관리하고 누구에게 보낼까? | 세션 생성, 전체 소유 추적, 활성 목록, 정원, 방송 |
| [Listener](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Listener.cpp) | 새 접속을 어떻게 받을까? | 수신 대기 소켓 관리, AcceptEx 등록, 접속 후보 처리 |
| [Session](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.h) | 이 연결에서 지금 무엇을 해도 될까? | 소켓, 버퍼, 비동기 송수신, 상태 전이, 종료 |
| [IocpCore](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/IocpCore.cpp) | 어느 객체의 작업이 끝났을까? | Windows 완료 통지에서 이벤트와 소유자를 찾아 처리 호출 |
| [IocpEvent](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/IocpEvent.h) | 어떤 비동기 요청의 결과일까? | 작업 종류, OVERLAPPED, 소유 참조와 제출 여부 관리 |
| [PacketSession](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L709) | 수신한 바이트 중 어디까지가 완성된 패킷일까? | 헤더 해석, 길이 검증, 반복 파싱 |
| [TextServerSession](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Server/TextServerSession.cpp) | 완성된 패킷으로 무슨 일을 할까? | 임시 로그인과 채팅 메시지 해석, 방송·응답 생성 |

### IOCP를 쓰는 이유

IOCP는 Windows의 I/O Completion Port다. 서버는 소켓마다 데이터를 기다리는 전용 스레드를 하나씩 둘 필요 없이, 여러 소켓의 완료 통지를 하나의 완료 포트로 모아 워커들이 처리하게 할 수 있다.

```text
서버가 WSARecv를 호출해 수신을 요청
  → Windows가 요청을 관리
  → 수신이 끝나면 완료 통지가 IOCP에 들어옴
  → 워커가 GetQueuedCompletionStatus로 완료 결과를 꺼냄
  → 이벤트의 종류와 소유자를 확인해 해당 Session을 처리
```

이벤트 종류는 접속 수락(Accept), 외부 연결(Connect), 수신(Recv), 송신(Send), 연결 해제(Disconnect)로 나뉜다. 같은 세션의 수신 완료와 송신 완료를 서로 다른 워커가 처리할 수 있다. 이 점이 이후의 종료 문제를 이해하는 열쇠다.

## 2. 채팅 한 건이 두 화면에 나타나는 과정

A와 B가 접속한 상태에서 A가 **안녕하세요**를 보낸다고 하자. A의 세션 번호는 100이고, 이번 요청 번호는 1이라고 가정한다.

### 2.1 요청 번호와 세션 번호

- `request_id = 1`은 A가 보낸 여러 요청 중 어떤 요청에 대한 응답인지 찾는 번호다.
- `sender_session_id = 100`은 서버가 방송을 보낼 때 발신 연결을 나타내는 번호다. 영구 계정 ID로 쓰지 않는다.

| ID | 메시지 | 방향과 의미 |
|---:|---|---|
| 1000 | C_TEXT_REQUEST | A → 서버. 요청 번호와 채팅 본문 |
| 1001 | S_TEXT_RESULT | 서버 → A. 같은 요청 번호의 처리 결과 |
| 1002 | S_TEXT_BROADCAST | 서버 → A와 B. 발신 세션 번호와 채팅 본문 |
| 1003 | C_LOGIN_REQUEST | 클라이언트 → 서버. 임시 로그인 요청 번호 |
| 1004 | S_LOGIN_RESULT | 서버 → 요청자. 로그인 요청 번호와 성공 여부 |

공용 원본은 [Enum.proto](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Protocol/Enum.proto)와 [Protocol.proto](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Protocol/Protocol.proto)다. Protobuf는 메시지 안의 필드와 값을 바이트로 바꾼다. 서버는 여기에 길이와 메시지 종류를 나타내는 4바이트 헤더를 붙인다.

### 2.2 서버가 수신한 뒤 호출되는 함수

```text
IocpCore::Dispatch                 완료 이벤트에서 대상 찾기
  └─ Session::Dispatch             Recv 완료인지 확인
      └─ Session::ProcessRecv      수신 버퍼에 새 바이트 반영
          └─ PacketSession::OnRecv 완성된 프레임을 하나씩 분리
              └─ TextServerSession::ProcessRecvPacket
                  ├─ C_TEXT_REQUEST 해석
                  ├─ Service::Broadcast로 A와 B에 방송 요청
                  └─ Send로 A에게 S_TEXT_RESULT 전송 요청
```

실제 [채팅 핸들러](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Server/TextServerSession.cpp#L55)는 발신자 번호를 현재 서버 세션에서 가져온다.

```cpp
Protocol::S_TEXT_BROADCAST broadcast;
broadcast.set_sender_session_id(GetSessionId());
broadcast.set_text(request.text());
```

A에게는 방송과 처리 결과가 모두 돌아온다. UI에서 서로 다른 역할을 담당한다.

| A가 받은 것 | 화면에서 하는 일 |
|---|---|
| 방송 1002 | 대화 목록에 발신자와 메시지 한 줄 추가 |
| 결과 1001 | 내가 보낸 요청의 성공·실패 상태 갱신 |

A가 전송 버튼을 누른 순간 한 줄을 추가하고 방송을 받아 또 추가하면 같은 메시지가 두 번 보인다. 이 프로젝트는 방송을 기준으로 대화 목록을 갱신한다.

### 2.3 방송 성공이 보장하는 범위

[Service::Broadcast](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Service.cpp#L55)는 잠금을 잡고 대상 세션 참조를 복사한 뒤 잠금을 풀고 각 세션에 `Send`를 호출한다. 한 대상에서 오류가 나도 다음 대상에 대한 시도는 계속하며 첫 실패 결과를 보존한다.

따라서 A의 성공 응답은 서버가 대상들에게 송신 요청을 접수했다는 뜻이다. B의 화면에 표시됐는지는 B의 실행 결과를 봐야 한다. 반대로 일부 대상에게 이미 전달된 뒤 다른 대상에서 실패하면 A는 실패 결과를 받을 수 있다. 이미 전달된 메시지는 취소되지 않는다.

## 3. TCP에서 패킷 경계를 복원하는 방법

TCP는 바이트의 순서를 보장한다. 송신 측에서 호출한 `send` 횟수와 수신 측의 완료 횟수는 달라질 수 있다. 예를 들어 A, B, C 세 패킷을 보냈을 때 아래 세 가지가 모두 가능하다.

```text
각각 수신      [A]       [B]        [C]
한 번에 수신   [A B C]
나뉘어 수신    [A 앞]    [A 뒤 B]   [C]
```

### 3.1 헤더의 두 필드

```text
바이트 위치    0       1       2       3       4 ...
             └ 전체 길이 ┘    └ 패킷 ID ┘    └ Protobuf 본문 ...
```

두 필드는 각각 2바이트 부호 없는 정수이며 리틀 엔디안으로 읽는다. 전체 길이는 헤더를 포함해 4~6000바이트, 본문은 최대 5996바이트다. 한글의 글자 수와 UTF-8 바이트 수, Protobuf 직렬화 후 길이는 서로 다르다.

예를 들어 헤더가 `1C 00 E8 03`이라면 전체 길이는 0x001C = 28바이트, ID는 0x03E8 = 1000이다. 헤더 뒤에 24바이트가 있어야 완성된 채팅 요청으로 파싱을 시도할 수 있다.

### 3.2 수신 버퍼에서 처리한 만큼만 이동한다

패킷 A의 길이가 30, B의 길이가 40인데 현재 45바이트만 받았다고 하자.

```text
첫 수신 45바이트    [ A 30바이트 ][ B 앞 15바이트 ]
처리한 바이트 수    30
버퍼에 남는 부분                 [ B 앞 15바이트 ]
다음 수신                        [ B 앞 15바이트 ][ B 뒤 25바이트 ]
이제 처리할 수 있는 B                            총 40바이트
```

[PacketSession::OnRecv](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L709)가 반환하는 정수의 의미가 중요하다.

| 반환값 | 의미 | 처리 |
|---|---|---|
| 0 | 현재 처리한 완성 패킷이 없음 | 지금까지 받은 바이트 보존 |
| 양수 | 앞에서부터 소비한 바이트 수 | 그만큼 읽기 위치를 옮기고 나머지 보존 |
| -1 | 치명적 오류 | 기존 수신 오류 경로로 전달해 종료 처리 |

여기서 **파서가 0을 반환하는 것**과 **Windows의 정상 수신 완료 길이가 0인 것**은 다르다. 전자는 데이터가 덜 왔을 수 있다는 뜻이고, 후자는 이 서버의 TCP 수신 경로에서 상대가 송신을 끝냈다는 신호로 처리한다.

### 3.3 실제로 관측한 수신 경계

#8 검증에서 제품의 Core와 텍스트 세션을 연결한 별도 로컬 프로그램을 사용했다. 송신 계획으로 결과를 추측하지 않고 IOCP에서 전달한 완료 길이와 처리 후 버퍼에 남은 바이트를 기록했다.

| 사례 | 실제 완료 길이 | 확인한 동작 |
|---|---|---|
| 헤더 분할 | 2 + 26 | 처음 2바이트는 보존, 다음 수신 후 요청 101 한 번 처리 |
| 본문 분할 | 26 + 3 | 길이 29인 메시지가 완성될 때까지 대기, 요청 201 한 번 처리 |
| 복수 프레임 | 66 | 22바이트씩 301 → 302 → 303 순서대로 처리 |
| 완성 + 미완성 | 36 + 25 | 처음에 401을 처리하고 7바이트 보존, 다음에 402만 처리 |

총 요청 7건, 방송 7건, 성공 응답 7건, 최종 잔여 0바이트였다. F1 이후 계측 콜백을 수정한 뒤에도 Debug와 Release에서 각각 4건 모두 통과했다. 관측한 사례의 결과이며 매 실행에서 TCP가 같은 길이로 나뉜다는 보장은 없다.

---

## 4. F1 — 오류 패킷 뒤의 채팅이 방송되던 문제

### 4.1 연결 해제를 요청해도 반복문은 계속될 수 있다

한 번에 받은 바이트 안에 두 개의 완성된 프레임이 들어 있다.

```text
[ A: 길이는 정상, ID는 잘못됨 ][ B: 정상 채팅 ]
```

기존 구조에서 A를 검사한 함수는 연결 해제를 요청하고 자기 함수에서 반환했다. 그런데 그 함수를 호출한 쪽은 여전히 패킷을 반복 처리하는 중이었다. 아래는 당시 문제를 보여 주는 의사 코드다.

```text
상위 파서가 완성 패킷마다 반복
    하위 처리 함수 호출
        A가 잘못됐으면 연결 해제를 요청하고 하위 함수에서 반환
    다음 패킷으로 이동
    B의 채팅 처리
```

연결 해제는 비동기로 진행될 수 있다. A에서 연결 해제를 요청한 시점과 실제 정리가 끝나는 시점 사이에 B가 다른 사용자에게 방송될 수 있었다.

### 4.2 상위 파서에 계속 처리해도 되는지 알려 준다

[현재 파서](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L709)의 핵심 부분이다.

```cpp
if (ProcessRecvPacket(buffer + processLength, header.size) == false)
{
    return -1;
}
processLength += header.size;
```

`ProcessRecvPacket`의 반환값은 **다음 프레임을 처리해도 되는지**를 의미한다. 채팅 방송 자체의 성공 여부는 별도 결과 메시지에 담는다.

| 상황 | 서버가 하는 일 |
|---|---|
| 길이가 4 미만이거나 6000 초과 | 파서가 즉시 -1 반환 |
| 아직 프레임이 덜 도착함 | 반복을 멈추고 앞에서 처리한 길이만 반환 |
| 잘못된 요청 ID, 파싱 불가능한 본문, 임시 로그인 요청 번호 0 | 텍스트 처리 함수가 false 반환, 파서가 -1 반환 |
| 정상 채팅의 방송 처리 실패 | 요청자에게 실패 결과 전송을 시도하고 다음 패킷 처리 허용 |

`-1`은 [RecvBuffer::OnRead](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/RecvBuffer.cpp#L33)에서 유효하지 않은 소비 길이로 처리된다. [Session::ProcessRecv](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L596)는 오류를 확인해 `HandleError`를 호출하고 반환한다. 후속 프레임으로 넘어가거나 정상 수신을 다시 예약하지 않는다.

### 4.3 전후 비교

잘못된 ID, 손상된 본문, 임시 로그인 요청 번호 0의 세 사례에서 바로 뒤에 정상 채팅을 붙였다. 별도 실제 IOCP 검사에서 같은 수신 버퍼에 두 프레임이 들어온 상황을 확인했다.

| 사례당 관측값 | 수정 전 | 수정 후 |
|---|---:|---:|
| 패킷 처리 콜백 | 2회 | 오류 패킷만 1회 |
| 뒤에 붙은 정상 채팅 처리 | 1회 | 0회 |
| 다른 세션으로 나간 방송 | 1회 | 0회 |

다른 접속자는 이후에도 정상적으로 채팅을 보낼 수 있었다. 한 연결의 프로토콜 오류가 다른 연결의 통신을 끊지 않는지도 함께 확인했다.

**함께 수정한 로컬 테스트 두 곳**도 구분해 두자. Protobuf 검사에서는 사라진 `TextPacketId` 참조를 `Protocol::PACKET_ID_C_TEXT_REQUEST`로 바꿨다. 기존 6000바이트 허용·6001바이트 거부 기준은 유지했다. #8 도구에서는 기존 `void OnRecvPacket` 대신 `bool ProcessRecvPacket`을 계측하고 부모 함수의 반환값을 그대로 전달했다. 이 변경이 있어야 F1 이후의 실제 호출 경로를 검사할 수 있다.

## 5. F2 — 제시간에 받은 응답이 시간 초과로 표시되던 문제

F2는 **UE 클라이언트 쪽** 수정이다. 서버와 연결된 사례이므로 함께 정리한다. 네트워크 워커는 서버 응답을 큐에 넣고 게임 스레드는 큐에서 꺼내 로그인·채팅 화면에 결과를 전달한다.

### 5.1 문제가 발생하는 순서

아래는 경합을 설명하기 위한 예시 시각이다. 기준은 송신 완료 기록 시각이다.

| 경과 시간 | 실행 주체 | 동작 |
|---:|---|---|
| 0초 | 워커 | 송신 완료를 기록한다. 기한은 5초다. |
| 4.990초 | 게임 스레드 | 큐가 비어 있음을 확인한다. |
| 4.999초 | 워커 | 응답 시각을 기록하고 큐에 넣는다. |
| 5.001초 | 게임 스레드 | 현재 시각을 새로 읽고 만료를 확정한다. |
| 5.010초 | 게임 스레드 | 응답을 꺼내지만 대기 요청 번호가 이미 지워져 있다. |

문제는 빈 큐를 봤던 순간과 시각을 읽은 순간 사이에 큐의 내용이 바뀔 수 있었다는 점이다.

### 5.2 어떻게 순서를 맞췄나?

[JHTcpConnection](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/JHGame/Source/JHGame/Network/JHTcpConnection.cpp)에서 워커의 시각 기록·큐 등록과 게임 스레드의 큐 확인·빈 큐 시각 확보에 같은 `IncomingMutex`를 사용한다. [JHNetworkSubsystem](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/JHGame/Source/JHGame/Network/JHNetworkSubsystem.cpp)은 잠금을 푼 뒤 확보한 시각으로 만료를 판단하고 결과 콜백을 호출한다.

- **워커가 먼저 잠금을 얻었다면** 게임 스레드가 이벤트를 확인하고 워커의 기록 시각을 사용한다.
- **게임 스레드가 먼저 빈 큐를 확인했다면** 그 순간 시각도 함께 보관한다. 그 시각이 기한 전이면 나중에 게임 스레드 실행이 늦어져도 그 판단에서 요청을 만료시키지 않는다.

판정 기준은 워커가 기록한 시간이다. 네트워크 장치에 데이터가 도착한 물리적 시각까지 측정한 것은 아니다.

### 5.3 경계 검사와 실시간 검사를 나눈 이유

정확히 5.000초에 맞춰 패킷을 보내는 일은 운영체제의 실행 일정 때문에 어렵다. 그래서 정확한 비교 연산은 시각을 주입해서, 실제 두 스레드의 처리 순서는 TCP 루프백에서 별도로 살폈다.

| 로그인·채팅 각각 실행 | 성공 횟수 | 만료 횟수 |
|---|---:|---:|
| 4.999초로 기록 | 1 | 0 |
| 5.000초로 기록 | 0 | 1 |
| 5.001초로 기록 | 0 | 1 |
| 무응답 | 0 | 1 |
| 실제 TCP에서 제때 기록하고 게임 스레드만 늦게 처리 | 1 | 0 |

최종 사용자 빌드에서는 총 10건이 통과했다. 실제 TCP 두 사례에서 게임 스레드는 기한을 채팅 약 50.44ms, 로그인 약 50.79ms 넘겨 처리했다. 둘 다 성공은 한 번, 만료는 0번이었다. 완료된 요청의 중복 응답과 다음 요청을 기다리는 중에 들어온 이전 번호도 무시했고, 다음 번호는 정상 완료됐다.

---

## 6. #2 — 두 워커가 같은 연결을 종료하면 어떻게 될까?

다시 백엔드로 돌아오자. A의 네트워크가 끊어진 순간 송신과 수신이 모두 진행 중이었다고 하자.

```text
워커 1                            워커 2
수신 오류를 받음                  송신 오류를 받음
    │                                  │
    └────── 같은 Session A의 종료 요청 ──┘
```

둘 모두 독립적으로 종료를 시작하면 종료 알림과 목록 제거가 중복될 수 있다. 반대로 한 워커가 너무 빨리 정리해 버리면 다른 워커가 아직 쓰는 메모리가 반환될 수 있다. 그래서 다음 세 질문에 따로 답해야 한다.

1. 지금부터 새 작업을 막아야 하는가?
2. 기존 작업이 사용하는 객체와 버퍼가 아직 살아 있는가?
3. 종료 알림과 최종 정리를 지금 딱 한 번 실행해도 되는가?

### 6.1 shared_ptr만으로 해결되지 않는 이유

두 워커가 같은 세션을 가리키는 `shared_ptr`를 하나씩 가지고 있을 수 있다. 둘 다 유효한 참조이므로 객체는 살아 있다. 그러나 두 워커가 동시에 `Disconnect()`를 호출하는 것까지 참조 카운트가 막아 주지는 않는다.

| 수단 | 담당하는 일 |
|---|---|
| shared_ptr | 강한 참조가 남아 있는 동안 C++ 객체 소멸 방지 |
| SessionState | 새 송수신 요청을 허용할 상태인지 판단 |
| SessionLifetime | 아직 끝나지 않은 작업 수와 종료 이력 기록 |
| 잠금 | 상태 확인과 변경을 여러 스레드가 어긋나게 실행하지 않도록 보호 |
| _finalizing | 최종 정리가 이미 시작됐다면 다른 워커의 중복 진입 차단 |

**단일 종료 주체**란 같은 스레드가 마지막까지 일해야 한다는 뜻이 아니다. 워커 1이 종료를 시작하고 마지막 완료 이벤트를 받은 워커 2가 최종 정리를 맡아도, 하나의 종료 절차 안에서 각 작업이 한 번만 실행되면 된다.

## 7. 세션 상태와 서비스의 두 목록

### 7.1 SessionState

[Session.h의 실제 상태 정의](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.h#L13)를 흐름으로 옮겼다.

```text
Created → Prepared ─┬─ AcceptPending  (서버의 접속 수락 대기)
                    └─ ConnectPending (C++ 클라이언트의 연결 대기)
                            ↓
                        Activating
                            ↓
                          Active
                            ↓
                          Closing
                            ↓
                          Closed
```

준비·연결·활성화 도중 실패하면 Active에 이르기 전에 Closing으로 들어갈 수 있다.

| 상태 | 의미 |
|---|---|
| Created | 객체가 생성됐다. |
| Prepared | 초기화가 끝나 연결을 준비했다. |
| AcceptPending / ConnectPending | 수락 또는 연결 요청의 완료를 기다린다. |
| Activating | 서비스 등록과 실제 활성화 사이의 처리 구간이다. |
| Active | 정상 송수신이 가능한 상태다. |
| Closing | 새 작업을 차단하고 기존 작업을 회수한다. |
| Closed | 세션의 최종 종료 처리가 완료된 상태다. 외부 참조가 남아 있으면 객체는 더 오래 살아 있을 수 있다. |

예를 들어 `IsConnected() == false`를 봐도 메모리 반납이 끝났다고 결론 내리면 안 된다. Closing도 연결 상태는 아니지만 처리할 일이 남아 있다. 그래서 로컬 할당 통합 검사에서는 종료 대기 조건을 Closed로 변경했다.

### 7.2 Service가 관리하는 두 목록

[Service::CreateSession](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Service.cpp#L84)부터 [ReleaseSession](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Service.cpp#L179)까지 읽으면 두 목록을 나눈 이유가 보인다.

| 세션 | 전체 소유 목록 | 방송에 쓰는 활성 목록 |
|---|---|---|
| A, 정상 연결 | 포함 | 포함 |
| B, 접속 수락 대기 | 포함 | 제외 |
| C, 연결 종료 처리 중 | 최종 반납 전까지 포함 | 최종화 전까지 남을 수 있음 |

전체 소유 목록은 준비 단계에서 실패한 세션까지 추적한다. 서비스가 어떤 객체를 아직 책임지고 있는지 확인할 수 있다. 활성 목록은 접속 정원과 방송 대상을 관리하는 데 쓴다.

현재 두 가지 한계가 있다. [ProcessConnect](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L531)는 Active 전환 전에 서비스 목록에 등록하므로 준비 중인 세션이 방송 대상으로 잠시 보일 수 있다(F3). 반대로 Closing에 들어간 세션도 최종화 전까지 목록에 남을 수 있다. 후자는 이미 종료 중이어서 Send를 거절하고, 다른 사용자가 메시지를 받았더라도 발신자가 실패 결과를 받을 수 있다.

## 8. 비동기 작업의 시작부터 완료까지

[SessionLifetime](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.h#L25)에는 지금 진행 중인 작업을 세는 값과 과거에 일어난 일을 누적하는 값이 함께 있다.

| 진행 중인 작업 | 무엇을 세는가? |
|---|---|
| pendingIo | 제출 준비부터 완료 처리 반납까지 추적 중인 I/O |
| submitting | 제출 절차가 아직 끝나지 않은 작업 |
| dispatching | 워커가 완료 이벤트를 처리하고 있는 작업 |
| callbacks | 실행 중인 업무·연결·종료 콜백 등 보호 구간 |

이 네 수를 합쳐서 진행 중인 요청 수를 계산하면 틀린다. 같은 수신 요청 하나가 여러 열에 동시에 포함될 수 있기 때문이다.

### 8.1 수신 요청 하나를 숫자로 따라가기

다른 작업이 없고, 다음 수신을 등록하기 직전까지만 본 예시다. 표의 값은 각 함수 내부의 순서를 설명하기 위해 단순화했다.

| 시점 | pendingIo | submitting | dispatching | callbacks |
|---|---:|---:|---:|---:|
| 시작 전 | 0 | 0 | 0 | 0 |
| BeginSubmission으로 등록 준비 | 1 | 1 | 0 | 0 |
| Windows가 요청 접수, EndSubmission 완료 | 1 | 0 | 0 | 0 |
| 워커가 완료 통지 처리 시작 | 1 | 0 | 1 | 0 |
| OnRecv 실행 중 | 1 | 0 | 1 | 1 |
| OnRecv 반환 | 1 | 0 | 1 | 0 |
| EndDispatch에서 해당 작업 반납 | 0 | 0 | 0 | 0 |

정상 연결이라면 이후 다시 수신을 등록할 수 있다. 따라서 잠깐 0이 된 순간만 보고 세션 종료 여부를 판단하면 안 된다.

### 8.2 요청을 제출하는 쪽

[BeginSubmission과 EndSubmission](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L75)은 요청을 보내기 전에 이벤트를 초기화하고 자기 자신에 대한 참조를 Owner에 저장한다. 제출 여부를 표시한 뒤 `pendingIo`와 `submitting`을 증가시킨다. 아주 빨리 완료되더라도 어떤 작업이 걸려 있는지 먼저 알 수 있다.

| Windows 호출 결과 | 누가 반납하는가? |
|---|---|
| 즉시 성공 또는 비동기 진행 중(WSA_IO_PENDING) | 현재 프로젝트의 완료 통지 방식에서는 완료 처리 경로가 반납한다. 제출자는 submitting만 줄인다. |
| 요청 등록 자체가 즉시 실패 | 제출자가 Owner와 제출 표시를 지우고 pendingIo도 줄인다. 오지 않을 완료 통지를 기다리지 않는다. |

핵심은 한 작업을 두 경로에서 모두 반납하거나 양쪽에서 모두 놓치지 않는 것이다.

### 8.3 완료를 처리하는 쪽

[IocpCore::Dispatch](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/IocpCore.cpp)의 핵심 순서를 간추리면 다음과 같다. 오류 검사와 진단용 카운터는 생략했다.

```cpp
IocpObjectRef iocpObject = iocpEvent->GetOwner();
iocpEvent->SetOwner(nullptr);

iocpObject->BeginDispatch(iocpEvent);
iocpObject->Dispatch(iocpEvent, numOfBytes, error);
iocpObject->EndDispatch(iocpEvent);
```

먼저 지역 변수에 강한 참조를 확보한다. 그다음 이벤트의 Owner를 비운다. 처리 중에 다른 곳에서 Session 참조를 놓더라도 이 함수가 가진 참조가 객체를 살려 둔다.

[EndDispatch](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L106)는 파생 클래스의 Dispatch가 반환한 뒤 이벤트의 제출 표시를 해제하고 계수를 줄인다. 같은 이벤트를 재사용하는 시점을 뒤로 미뤄 이전 처리와 새 등록이 겹치지 않도록 한다. 이후 필요한 등록을 시도하고 `TryFinalizeClose()`로 종료 조건을 다시 확인한다.

## 9. 종료 요청과 최종 정리

### 9.1 BeginClose에서 먼저 새 업무를 막는다

[BeginClose](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L214)는 잠금 안에서 처음 한 번만 Closing으로 바꾼다. 이미 Closed면 종료 처리를 다시 시작하지 않는다.

- 오류나 일반 연결 해제 요청에서 `BeginClose(true)`로 들어오면 연결 상태에 따라 비동기 DisconnectEx를 요청할 수 있다. 즉시 실패해도 종료 중이라는 상태를 유지한다.
- `RequestClose()`는 `BeginClose(false)`로 들어가 소켓 닫기를 진행한다. 해제 완료를 처리할 때도 이 경로를 사용한다.
- Closing에 처음 진입할 때 아직 제출하지 않은 송신 대기 큐를 비운다.

예를 들어 메시지 A는 이미 WSASend에 넘겼고 B와 C는 대기 중이라면, B와 C의 대기 참조는 버릴 수 있다. A의 버퍼는 완료가 회수될 때까지 유지해야 한다. 먼저 풀에 돌려주면 다른 메시지가 같은 메모리를 덮어쓸 수 있다.

### 9.2 TryFinalizeClose에서 끝낼 수 있는지 판단한다

[실제 최종화 조건](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L260)은 다음과 같다.

```cpp
if (_state.load() != SessionState::Closing || _finalizing ||
    _socket != INVALID_SOCKET || _lifetime.pendingIo != 0 ||
    _lifetime.submitting != 0 || _lifetime.dispatching != 0 ||
    _lifetime.callbacks != 0)
{
    return;
}
```

이 조건은 하나라도 남아 있으면 일단 돌아간다는 뜻이다. 잠금을 잡은 채 다른 워커가 끝날 때까지 기다리지 않는다. 남은 작업이 반환되는 경로에서 다시 확인한다.

```text
Closing 상태 + 소켓 닫힘 + 진행 중인 네 종류의 작업 모두 0
  → 잠금 안에서 _finalizing 설정, 남은 송신 버퍼 참조 정리
  → 잠금 밖에서 필요한 경우에만 OnDisconnected 호출
  → Closed로 전환하고 최종화 횟수 기록
  → 서비스의 활성 목록에서 제거하고 전체 소유 참조 반납
```

연결 준비 중 실패해 OnConnected에 진입하지 않은 세션에는 OnDisconnected를 호출하지 않는다. 연결 알림을 시작한 세션은 종료 알림을 한 번만 받는다. 최종화 함수가 지역 참조를 유지하므로 목록에서 제거되는 도중에도 함수가 사용하는 객체가 살아 있다.

### 9.3 왜 여러 번 확인하는가?

워커 1이 연결 종료를 요청할 때 워커 2가 OnRecv를 실행 중일 수 있다. 이때 소켓이 닫혀도 callbacks나 dispatching이 남으므로 최종화가 보류된다. 워커 2가 콜백과 완료 처리를 마치고 마지막 작업을 반납하면 그제야 최종화할 수 있다. 반대로 두 워커가 거의 동시에 마지막 검사를 해도 먼저 설정한 `_finalizing`이 중복 진입을 막는다.

## 10. 소켓 닫기 실패와 한 번의 재시도

### 10.1 리뷰에서 무엇을 발견했나?

첫 구현은 추가 종료 요청이 들어오면 같은 Closing 상태에서 소켓 닫기를 다시 시도할 수 있었다. 그런데 마지막 DisconnectEx 완료를 처리하던 도중 닫기에 실패했다면 더 이상 새 이벤트가 오지 않을 수 있다.

```text
마지막 완료 통지 처리 → 소켓 닫기 실패 → 유효한 소켓이 남음
                                          ↓
                          최종화 조건 불충족, 추가 이벤트 없음
                                          ↓
                          Closing 상태와 서비스 소유 참조가 남음
```

기존 검사는 테스트 코드가 나중에 RequestClose를 한 번 더 호출했다. 재시도가 가능하다는 사실은 확인했지만, 아무도 다시 요청하지 않는 상황은 빠져 있었다.

### 10.2 최종 수정

[CloseSocketLocked](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L174)는 첫 실패의 원본 오류를 남긴 뒤, 아직 자동 재시도를 쓰지 않았다면 같은 종료 상태와 잠금 안에서 한 번 더 닫기를 시도한다. 세션 수명 전체에서 자동 재시도는 최대 한 번이다.

| 관측값 | 첫 시도 성공 | 첫 실패 후 성공 | 두 번 모두 실패한 직후 |
|---|---:|---:|---:|
| 닫기 시도 | 1 | 2 | 2 |
| 닫기 성공 | 1 | 1 | 0 |
| 최종화 가능 여부 | 나머지 작업 회수 후 가능 | 나머지 작업 회수 후 가능 | 불가능 |
| 소켓·소유 참조 | 정리 가능 | 정리 가능 | 그대로 유지 |

두 번째도 실패하면 최초·마지막 오류를 남기고 Closing을 유지한다. 자동으로 무한 반복하거나 닫힌 것처럼 처리하지 않는다. 이후 명시적인 복구가 필요할 수 있다. **지속 실패 테스트의 통과는 이 보존 동작이 맞았다는 뜻이다. 자원이 저절로 모두 회수됐다는 뜻은 아니다.**

### 10.3 검증에서 무엇을 셌나?

실제 IOCP 워커 두 개를 사용하고 소켓 닫기 함수 경계에 실패를 주입했다. 연결이 끝난 경우와 연결 준비가 실패한 경우에 각각 한 번만 실패하는 상황과 계속 실패하는 상황을 검사했다.

- 단발 실패에서는 추가 종료 요청 없이 닫기 시도 2회, 성공 1회, Closing 진입·최종화·소유 반납 각 1회, 최종 잔여 0을 확인했다.
- 종료 알림은 연결된 세션에서 1회, 준비 중 실패한 세션에서 0회였다.
- 지속 실패에서는 시도 2회 뒤 중단했고 성공·최종화·소유 반납·종료 알림은 모두 0회였다. 이후 테스트 정리를 위한 명시적인 복구는 판정과 분리했다.

## 11. 메모리 풀과 버퍼 수명

| 구성 요소 | 목적 | 사용이 끝나는 기준 |
|---|---|---|
| [MemoryPool](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Memory.md) | 반복해서 필요한 메모리 블록을 보관하고 재사용 | 해당 블록을 사용하는 작업이 끝나고 반환될 때 |
| ObjectPool | 같은 타입의 객체를 생성·소멸하고 저장 공간을 재사용 | 해당 타입의 반환 경로가 실행될 때 |
| SendBuffer / SendBufferChunk | 여러 송신 데이터를 청크에 나눠 담아 관리 | 관련 송신과 마지막 참조가 모두 끝났을 때 |
| TLS | 워커별 내부 정보나 현재 사용하는 송신 청크 참조 보관 | 해당 스레드의 정리 절차가 끝날 때 |

메모리를 풀에 반환하는 순간 다른 객체가 그 공간을 다시 사용할 수 있다. 그래서 비동기 송신이 진행되는 동안 버퍼를 소유하고, 작업 큐와 워커가 참조를 놓을 때까지 메모리 관리 객체를 유지해야 한다. 풀 적용으로 얻은 실제 성능 향상은 아직 측정하지 않았다.

### 과거 MemoryPool 미반납 Assert

Debug 서비스 종료 검사에서 미반납 검사가 한 번 실패했다. 후속 단독 검사 5회와 임시 진단 100회에서는 재현되지 않았다. **원인은 미확정이다.** 세션 참조, 이벤트 Owner, 작업 큐가 캡처한 객체, TLS 청크, 전역 객체 소멸 순서는 조사 후보이며 확인된 원인이 아니다.

후속 조사에서는 종료 요청 직전, 소켓 닫기 후, 완료 회수 후, 워커 합류 후, 메모리 풀 소멸 직전의 잔여 수와 소유자를 비교할 계획이다. 예를 들어 소켓이 닫혔는데도 완료 처리 후까지 특정 이벤트가 참조를 보유한다면 해당 이벤트의 제출·반납 기록부터 따라가면 된다.

## 12. 검증 결과와 남은 작업

### 12.1 어떤 버전에서 무엇을 확인했는가?

| 작업 | 관측된 결과 | 해석할 때 주의할 점 |
|---|---|---|
| [#8 두 UE 통신](https://github.com/soonsoo3595/Project_JH/issues/8) | 양쪽 한글 표시, A 종료 후 B 기존 연결 유지, A 재접속 성공 | A는 새 프로세스·새 세션으로 접속했다. 서버는 마지막에 강제 종료했다. |
| [F1 · PR #12](https://github.com/soonsoo3595/Project_JH/pull/12) | Debug·Release 각각 CTest 12/12, 오류 뒤 방송 0건 | 오류 수신 경계는 별도 IOCP 도구로 관측했다. |
| [F2 · PR #13](https://github.com/soonsoo3595/Project_JH/pull/13) | 사용자 UE 빌드에서 경계 자동화 10/10 | 주입 검사 8건과 실제 TCP 동시성 2건이다. |
| [#2 1단계 · PR #14](https://github.com/soonsoo3595/Project_JH/pull/14) 최초 구현 | Debug·Release 각각 전체 CTest 12/12, 두 워커 수명 검사, F1 회귀 통과 | 다중 워커 오류는 완료 인자·함수 경계에 주입했다. F1 회귀는 단일 완료 스레드로 검사했다. |
| 같은 PR의 소켓 닫기 재시도 보완 후 | Debug·Release 각각 관련 CTest 3/3, 별도 실패 주입 4/4 | 마지막 보완 후 전체 CTest는 다시 실행하지 않았다. |

로컬 테스트 소스와 실행 로그는 프로젝트 정책에 따라 Git 추적에서 제외했다. 이 문서에는 다른 PC에서도 검증 내용을 판단할 수 있도록 입력 조건과 결과를 옮겼다. 저장소를 새로 받으면 로컬 전용 도구나 비공유 UE 에셋까지 자동으로 복원되지는 않는다.

### 12.2 개별 연결과 서버 전체의 종료를 구분한다

**현재 구현한 범위는 개별 세션의 종료와 수명 추적이다.** [이슈 #2](https://github.com/soonsoo3595/Project_JH/issues/2)는 계속 열려 있다. 서버 전체를 종료하려면 접속을 받는 Listener부터 워커, 큐, 메모리 관리자까지 순서에 맞춰 정리해야 한다.

다음은 확정한 전체 종료 설계다. 아래 순서 전체가 현재 동작하는 것은 아니다.

```text
신규 접속과 작업 접수 차단
  → 이미 제출 중인 호출 정리
  → Listener와 세션 소켓 닫기
  → 취소된 작업을 포함한 I/O 완료와 콜백 회수
  → 워커 종료 및 합류
  → 작업 큐·TLS·외부 참조와 메모리 정리
```

워커부터 멈추면 남아 있는 I/O 완료 통지를 처리할 주체가 사라질 수 있다. 그래서 완료 회수가 워커 합류보다 앞에 있다. 종료 시작 5초에 경고하고 총 10초에 실패를 보고하되, 남은 자원은 안전하게 회수할 때까지 유지하는 정책을 정했다. 10초를 강제 종료 기한으로 쓰지 않는다.

### 12.3 콘텐츠 개발로 넘어가며 보류한 항목

| 항목 | 남은 확인 또는 개선 |
|---|---|
| Listener | Accept 즉시 실패 재귀 제거, 50ms~1초 지연 재시도, 종료 중 재등록 차단 |
| 전체 ServiceStop | 신규 요청 차단, 부분 시작 실패 롤백, 전체 완료 회수와 워커 합류 |
| 방송 목록 | 준비 중인 세션의 조기 공개(F3), Closing 세션을 제외하는 시점 |
| C++ TestClient | ConnectEx 완료 후 연결 컨텍스트 갱신(F4) |
| 문자열과 로그 | 널 문자·개행 표시(F5), 일부 원본 오류 진단 |
| 추가 검증 | WSARecv·WSASend 즉시 실패, 느린 수신자의 송신 적체, 장시간 부하, 과거 풀 오류 원인 |

현재 우선순위는 게임 콘텐츠 개발이다. 보류 목록은 이후 관련 기능을 만들거나 안정화 작업을 재개할 때 참고한다.

## 13. 소스 읽기 순서와 면접 복습

### 13.1 한 번에 하나의 연결만 따라가기

1. **접속** — [서버 Main](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Server/Main.cpp) → [ServerService::Start](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Service.cpp#L221) → [Listener::RegisterAccept](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Listener.cpp#L137) → [ProcessAccept](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Listener.cpp#L190) → [Session::ProcessConnect](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L531). 접속 대기 객체가 처음 생성되는 지점과 사용자에게 연결을 알리는 지점을 찾는다.
2. **수신과 방송** — [RegisterRecv](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L419) → [IocpCore](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/IocpCore.cpp) → [ProcessRecv](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L596) → [패킷 파서](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L709) → [텍스트 처리](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Server/TextServerSession.cpp#L7) → [Broadcast](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Service.cpp#L55). A가 보낸 문자열이 B의 송신 요청이 되는 순간을 찾는다.
3. **송신** — [Send](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L674) → [RegisterSend](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L458) → [ProcessSend](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L632). 대기 큐와 Windows에 이미 제출한 버퍼를 각각 누가 가지고 있는지 확인한다.
4. **종료** — [HandleError](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L700) → [BeginClose](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L214) → [Dispatch](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L306) → [CloseSocketLocked](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L174) → [EndDispatch](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L106) → [TryFinalizeClose](https://github.com/soonsoo3595/Project_JH/blob/a4b83e771ade65e35fad91f9f4a901a43a554a8d/Backend/Core/Session.cpp#L260). 각 단계에서 즉시 정리할 수 없는 이유를 한 가지씩 설명한다.

### 13.2 스스로 답해 볼 질문

| 질문 | 답변에서 빠지면 안 되는 내용 |
|---|---|
| 왜 IOCP를 사용했나? | 여러 소켓의 완료 통지를 워커가 나눠 처리한다. 같은 연결을 여러 워커가 처리할 수 있다. |
| TCP 패킷이 반만 오면 어떻게 하나? | 완성된 앞부분만 소비하고 미완성 바이트를 다음 수신까지 보존한다. |
| WSA_IO_PENDING이면 다시 보내야 하나? | 이미 비동기 요청이 접수됐다. 완료를 기다리고 같은 작업을 중복 제출하지 않는다. |
| 방송 성공이면 B가 화면에서 읽었나? | 서버의 송신 요청 성공과 원격 수신·화면 표시·읽음 확인은 각각 다른 단계다. |
| 잘못된 프레임 뒤의 정상 채팅은 왜 버리나? | 해당 연결을 종료하기로 결정한 뒤 같은 버퍼에서 추가 업무를 수행하지 않도록 한다. |
| shared_ptr가 있는데 왜 종료 상태와 잠금이 필요한가? | 객체가 살아 있다는 사실만으로 중복 종료와 동시 상태 변경을 막을 수 없다. |
| 소켓을 닫고도 객체를 유지하는 이유는? | 미완료 I/O와 이미 실행 중인 콜백이 이벤트·버퍼·세션을 사용할 수 있다. |
| 종료 과정의 가장 까다로운 테스트는 무엇이었나? | 마지막 완료 후 추가 이벤트가 없는 상황에서 단발 실패를 주입해 외부 도움 없이 복구하는지 확인했다. |
| 아직 증명하지 못한 것은 무엇인가? | 서버 전체 정상 종료, 지속 실패 자동 복구, 부하 안정성, 메모리 풀 오류 원인과 성능 효과다. |

### 13.3 1분 설명 예시

> Windows IOCP와 C++로 여러 클라이언트의 비동기 송수신을 처리하고, Unreal 클라이언트 두 개에서 한글 채팅을 검증했습니다. TCP 수신 경계가 메시지 경계와 다르기 때문에 4바이트 헤더로 완성된 패킷만 처리하고 나머지는 버퍼에 남겼습니다. 잘못된 패킷 뒤에도 채팅이 실행되는 문제는 패킷 처리 결과를 상위 파서로 전달해 해결했습니다. 가장 신경 쓴 부분은 연결 종료입니다. 여러 워커가 같은 세션의 오류를 동시에 처리할 수 있어서 Closing 전이는 한 번만 허용하고, 소켓이 닫히고 제출·완료 처리·콜백이 모두 끝났을 때 최종화하도록 했습니다. 실제 IOCP 워커 두 개와 오류 주입 검사로 이 동작을 확인했습니다. 서버 프로세스 전체의 정상 종료는 후속 과제로 남아 있습니다.

마지막으로 코드를 읽을 때는 **지금 이 버퍼를 누가 쓰고 있는가, 다음에 누가 반납하는가, 그 작업이 두 번 실행되거나 한 번도 실행되지 않을 수 있는가**를 반복해서 물어보자. 이 세 질문이 패킷 처리와 세션 종료 코드를 연결해 준다.
