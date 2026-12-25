# 언리얼 로그인 UI 개발 노트

2026-12-26 갱신 · Project JH · UE 5.8.2

현재 로그인 화면을 기준으로 각 클래스의 책임과 입력 이벤트 처리 위치를 정리했다. 이메일과 비밀번호를 로컬에서 검사한 뒤 로그인 요청을 보낸다. 서버는 계정 인증 없이 요청자에게 성공을 응답한다.

## 로그인 화면이 열리는 흐름

1. `AJHLoginPlayerController::BeginPlay()`가 `IsLocalPlayerController()`를 확인한다.
2. `CreateWidget<UJHUserWidgetBase>(this, LoginWidgetClass)`로 위젯을 생성한다. `BP_Login_PlayerController`의 클래스 기본값에서 `WBP_Login_Main`을 지정한다.
3. 컨트롤러가 `Open()`을 호출하면 공통 부모가 `Load()`를 먼저 호출한다. 최초 로드의 `OnLoad()`에서 입력창·버튼 이벤트와 Auth 결과 델리게이트를 연결하고 위젯을 뷰포트에 붙인다.
4. 공통 부모가 표시 상태로 바꾼 뒤 `OnOpen()`을 호출한다. 로그인 위젯은 Auth 상태를 화면에 반영하고 UI 전용 입력 모드와 이메일 입력창 포커스를 설정한다. 입력이 비활성 상태이면 이메일 포커스는 지정하지 않는다.
5. 로그인 성공 시 컨트롤러가 로그인 위젯의 `Close()`를 먼저 호출하고 대화창의 `Open()`으로 입력 포커스를 넘긴다.
6. 컨트롤러가 종료되면 Auth 결과 구독을 해제하고 생성한 각 위젯의 `Unload()`를 호출하고 위젯 참조를 비운다. `Unload()`는 `Close()`로 화면을 닫고 `OnUnload()`로 이벤트를 해제한 뒤 뷰포트에서 제거한다. 로그인 위젯의 `OnClose()`는 비밀번호를 지우고, 컨트롤러와 월드가 유효하면 게임 입력 모드와 커서 숨김을 복구한다.

| 구성 요소 | 책임 |
|---|---|
| `AJHLoginPlayerController` | 로그인 성공 시 화면 전환과 종료 시 언로드 요청 |
| `UJHUserWidgetBase` | `Load / Open / Close / Unload` 상태와 뷰포트 처리, 단계별 훅 호출 |
| `UJHLoginWidget` | 입력 이벤트, Auth 요청·결과 표시, 포커스, 닫을 때 비밀번호·입력 모드 정리 |
| `UJHAuthSubsystem` | 입력 검사, 로그인 요청과 응답 처리, 로그인 상태 관리 |
| `Content/Blueprints/UI/WBP_Login_Main` | UMG 디자이너에서 편집하는 화면 배치, 스타일, 비밀번호 마스킹 |

`LoginWidgetClass`는 만들 **클래스**를 담는 `TSubclassOf`이고, `LoginWidget`은 생성된 **인스턴스**를 가리키는 `TObjectPtr`이다. 컨트롤러는 공통 부모 타입으로 `Open()`과 `Unload()`를 호출하고 공통 부모가 가상 훅으로 로그인 위젯의 구현을 실행한다. 같은 C++ 부모를 유지하면서 컨트롤러 블루프린트의 클래스 기본값을 바꾸면 화면을 교체할 수 있다.

관련 소스는 [로그인 컨트롤러](../../JHGame/Source/JHGame/Player/JHLoginPlayerController.cpp), [공통 위젯](../../JHGame/Source/JHGame/UI/JHUserWidgetBase.cpp), [로그인 위젯](../../JHGame/Source/JHGame/UI/JHLoginWidget.cpp)에서 볼 수 있다.

## 로컬 컨트롤러와 위젯의 소유 플레이어

- `IsLocalPlayerController()`는 이 게임 인스턴스에서 직접 입력을 받는 플레이어인지 확인한다. 단독 실행과 일반 클라이언트의 자기 플레이어는 통과한다. 리슨 서버의 호스트도 통과한다. 데디케이티드 서버나 서버가 관리하는 원격 플레이어의 컨트롤러는 통과하지 않는다.
- `GetOwningPlayer()`는 위젯에 연결된 플레이어 컨텍스트에서 컨트롤러를 가져온다. 유효한 컨텍스트가 없으면 `nullptr`을 반환한다. 현재는 로컬 컨트롤러가 자기 자신을 전달해 위젯을 만들므로 정상 흐름에서 그 컨트롤러를 얻는다. 데디케이티드 서버에서는 위젯 생성 자체를 건너뛴다.
- 로컬 로그인 레벨에서 IOCP 서버에 접속하는 일은 언리얼의 플레이어 소유권이나 네트워크 모드를 바꾸지 않는다. 서버 권한이 필요한 로직에서 사용하는 `HasAuthority()`는 별개의 검사다.

[UUserWidget API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/UMG/Blueprint/UUserWidget)

## 입력 이벤트와 포커스

| API | 실제 로그인 화면의 동작 |
|---|---|
| `OnTextCommitted` | Enter를 누르거나 포커스가 빠질 때 호출될 수 있다. 코드는 `ETextCommit::OnEnter`만 처리한다. 이메일에서는 비밀번호 칸으로 이동하고, 비밀번호에서는 제출한다. |
| `SetUserFocus(PlayerController)` | 지정한 플레이어의 포커스를 해당 위젯으로 옮긴다. 입력 모드는 그대로 유지된다. Enter로 다음 칸에 이동하거나 검증에 실패한 입력창으로 돌아갈 때 쓴다. |
| `FInputModeUIOnly::SetWidgetToFocus()` | `SetInputMode()`를 적용할 때 포커스를 줄 Slate 위젯을 지정한다. 로그인 화면을 열 때 이메일 칸을 지정한다. |

`Edt_Email`은 UMG의 `UEditableTextBox`이고, `SetWidgetToFocus()`는 Slate의 `TSharedPtr<SWidget>`을 받는다. `GetCachedWidget()`은 이미 만들어진 내부 Slate 위젯을 반환한다. 아직 만들어지지 않았다면 빈 포인터가 나올 수 있으므로, 현재 공통 부모의 `Open()`은 `Load()`로 위젯을 뷰포트에 붙인 뒤 로그인 위젯의 `OnOpen()`을 호출한다.

현재 `OnTextChanged`는 연결하지 않으므로 입력을 고치는 것만으로 이전 안내 문구가 지워지지는 않는다. `OnClose()`는 비밀번호만 지우며 안내 문구를 직접 지우지 않는다. 다시 열 때 `RefreshLoginState()`가 Auth 상태에 맞춰 문구와 입력 활성 여부를 갱신한다. 화면 제거와 입력 모드 변경은 별개이며 현재 `OnClose()`는 유효한 컨트롤러·월드가 있으면 `FInputModeGameOnly`와 커서 숨김을 적용한다. 다른 화면으로 전환할 때는 그 화면에 맞는 입력 모드와 포커스를 지정해야 한다.

[입력창 이벤트](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Slate/SEditableTextBox/FArguments/OnTextCommitted) · [UWidget API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/UMG/UWidget?application_version=5.8) · [FInputModeUIOnly API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FInputModeUIOnly?application_version=5.8)

## 위젯 생명주기와 델리게이트

| 함수 | 호출 기준과 용도 |
|---|---|
| `Load() / OnLoad()` | 미로드 상태이면 숨김 상태를 설정하고 `bLoaded = true`로 바꾼 뒤 `OnLoad()`로 이벤트를 연결한다. 로드 상태이며 뷰포트 밖이면 `Close()`를 먼저 호출하고 `AddToViewport()`로 붙인다. 이미 로드된 인스턴스는 `OnLoad()`를 반복 호출하지 않는다. |
| `Open() / OnOpen()` | `IsOpen()`이면 종료한다. 그렇지 않으면 `Load()` 후 로드·뷰포트 상태를 확인하고 `bOpen = true`와 `SelfHitTestInvisible`을 설정한 뒤 `OnOpen()`으로 상태·입력 모드·포커스를 갱신한다. |
| `Close() / OnClose()` | `bOpen`이 참일 때만 거짓으로 바꾸고 `Collapsed`로 숨긴 뒤 `OnClose()`로 비밀번호와 입력 모드를 정리한다. 로드 상태와 이벤트 연결은 유지한다. |
| `Unload() / OnUnload()` | 로드된 경우 `Close() → bLoaded = false → OnUnload() → RemoveFromParent()` 순서다. `OnUnload()`는 Auth 결과와 자식 입력창·버튼 이벤트를 해제한다. |
| `RemoveFromParent()` | 파괴 플래그가 없으면 `Close()`를 먼저 호출한 뒤 엔진의 제거 함수를 호출한다. 직접 제거해도 닫기 훅을 거치지만 언로드나 이벤트 해제까지 수행하지는 않는다. |

최초 열기는 `Open → Load → OnLoad → AddToViewport → OnOpen`, 닫았다 다시 열기는 `Close → OnClose → Open → Load → OnOpen` 순서다. 언로드 후 다시 열면 `OnLoad()`도 다시 호출된다. `bLoaded`는 `OnLoad/OnUnload`, `bOpen`은 `OnOpen/OnClose`의 짝을 관리한다. `Load()`의 로드 상태 검사와 뷰포트 재등록 전 `Close()`는 유지한다.

`IsOpen()`은 `bOpen && IsInViewport()`로 판단한다. 화면 표시와 숨김은 `Open()/Close()`로만 한다. 외부에서 `SetVisibility()`로 직접 숨기면 `OnClose()`가 호출되지 않고, 여전히 열린 것으로 판단되어 `Open()`으로 다시 표시되지 않는다. 뷰포트 밖이면 다시 열 수 있도록 뷰포트 검사는 유지한다.

현재 로그인 이벤트 연결 위치는 `NativeOnInitialized()`가 아닌 `OnLoad()`다. `AddUniqueDynamic()`은 자식 입력창·버튼의 중복 연결을 막고 `OnUnload()`의 `RemoveDynamic()`이 해제한다. Auth 결과는 `AddUObject()`로 구독하고 `OnUnload()`에서 `RemoveAll(this)`로 해제한다. 닫힌 상태에서도 로드되어 있으면 구독은 유지되지만 `HandleLoginCompleted()`는 `IsOpen()`이 거짓이면 UI 갱신을 건너뛴다. 엔진의 `NativeConstruct/NativeDestruct`는 내부 Slate 위젯의 구성·해제 시점이며 프로젝트의 로드·언로드 훅과 구분한다.

[위젯 초기화 생명주기](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/UMG/Blueprint/UUserWidget/OnInitialized)

## 입력 검사와 임시 로그인

1. 버튼 클릭이나 비밀번호 칸의 Enter로 `SubmitLogin()`이 `Auth->RequestLogin()`을 호출한다.
2. Auth는 중복 대기 요청을 거부하고 이메일 앞뒤 공백을 제거한 뒤 이메일 형식과 비밀번호의 공백 제외 입력 여부를 검사한다. 실패하면 상태 코드를 즉시 반환하고 위젯이 안내 문구와 해당 입력창 포커스를 표시한다.
3. 검사를 통과하면 Network가 요청 번호를 부여하고 `C_LOGIN_REQUEST`(1003)를 보낸다. 이메일과 비밀번호는 전송하지 않는다. 요청이 접수되면 위젯은 비밀번호를 지우고 입력창과 버튼을 비활성화한 뒤 처리 중 문구를 표시한다.
4. #3 작업 트리의 `TextServerSession`은 유효한 요청에 계정 조회 없이 같은 요청 번호와 `success = true`를 담은 `S_LOGIN_RESULT`(1004)를 요청자에게만 보낸다. 텍스트 방송은 발생하지 않는다.
5. Network가 응답 종류와 요청 번호를 확인한 뒤 게임 스레드에서 Auth에 결과를 전달한다. 성공하면 컨트롤러가 대화창으로 전환하고 대화창에 “로그인되었습니다.”가 표시된다. 거절이나 통신 오류가 발생하면 오류 문구를 표시하고 다시 입력할 수 있다.

### 로그인 후 대화창 확인

- `WBP_Chat_Main`의 부모를 `UJHChatWidget`으로 설정하고 `BP_Login_PlayerController`의 `ChatWidgetClass`에 지정한다. 필수 요소는 TextBlock 두 개(`Txt_Connection`, `Txt_Status`), ScrollBox(`Scr_Messages`), EditableTextBox(`Edt_Message`), Button(`Btn_Send`)이다.
- #3 작업 트리의 로그인·텍스트 서버를 실행하고 `Lv_Login`에서 PIE를 시작한다. 로그인 성공 시 로그인 화면이 숨겨지고 연결 상태와 대화 입력창 포커스가 표시되는지 확인한다.
- 한글을 Enter와 버튼으로 한 번씩 보낸다. [Chat](../../JHGame/Source/JHGame/Chat/JHChatSubsystem.cpp)은 UTF-8로 변환해 `C_TEXT_REQUEST`(1000)를 보낸다. `S_TEXT_RESULT`(1001) 성공 시 상태 문구를 갱신하고 입력을 비운다. 실패하면 내용을 유지한다.
- [대화창](../../JHGame/Source/JHGame/UI/JHChatWidget.cpp)은 게임 스레드에서 `S_TEXT_BROADCAST`(1002)로 전달된 세션 번호와 본문만 목록에 추가한다. 방송이 처리 결과보다 먼저 와도 내 글이 한 번만 보이는지 확인한다. 최근 100개를 유지한다.
- 공백만 입력하면 전송하지 않는다. 연결 종료 시 상태가 바뀌고 입력과 전송이 비활성화된다. PIE 종료 시 오류가 없는지 확인한다.

### 요청·응답 메시지를 추가하는 방법

- 공용 `Enum.proto`와 `Protocol.proto`에 ID와 메시지를 정의한다. 현재 `SendRequest()`는 요청과 응답 모두에 `uint64 request_id`가 있어야 한다. 서버는 같은 번호를 돌려준다.
- [JHProtocol.cpp](../../JHGame/Source/JHProtocol/Private/JHProtocol.cpp)의 `IsResponsePacketId()`에 응답 ID를 등록한다. 방송은 `IsServerPacketId()`에 등록하고 `OnPacketReceived`에서 해당 메시지로 역직렬화한다.
- [Auth의 로그인 예시](../../JHGame/Source/JHGame/Auth/JHAuthSubsystem.cpp)처럼 담당 서브시스템의 구현 파일에서 `JHMessages.h`를 포함하고 요청 객체를 만든다. 요청 필드를 채우고 요청 패킷 ID, 응답 패킷 ID, 요청 객체, `this`, `&UJHAuthSubsystem::HandleLoginResponse`를 `SendRequest()`에 넘긴다. Network는 처리 함수의 두 번째 인자에서 응답 타입을 추론하고 `CreateUObject()`로 수신 객체를 약하게 참조한다. 지정한 패킷 ID와 메시지 타입이 서로 맞는지는 호출자가 확인한다.
- [Network](../../JHGame/Source/JHGame/Network/JHNetworkSubsystem.h)가 요청 번호를 설정하고 공통 직렬화 함수를 호출한다. 응답은 콜백에 지정한 타입으로 한 번 파싱한다. 통신 성공 시 Auth가 `S_LOGIN_RESULT::success()`를 읽는다. 통신 오류 시 응답 포인터는 `nullptr`이다. 포인터는 콜백 안에서만 사용하고 UI에는 처리 결과만 전달한다.

## Assert 매크로와 빌드 구성

**컴파일 타임 검사**는 컴파일러가 판단할 수 있는 조건을 검사한다. 타입, `sizeof`, `alignof`, `constexpr` 값에 `static_assert`를 사용한다. 조건이 거짓이면 빌드가 실패한다.

```cpp
static_assert(sizeof(PacketHeader) == 4, "PacketHeader must be 4 bytes");
```

**런타임 검사**는 실행 중에 알 수 있는 값을 검사한다. 위젯 생성 결과가 `nullptr`인지 확인하는 경우가 여기에 해당한다. 언리얼의 `check`, `verify`, `ensure`를 읽을 때는 조건식의 **평가 여부**와 **실패 시 동작**을 함께 확인한다.

| 검사 | Debug | Development | Shipping |
|---|---|---|---|
| `static_assert` | 컴파일 중 검사, 실패 시 빌드 실패 | 동일 | 동일 |
| `check`, `checkf` | 평가, 실패 시 실행 중단 | 평가, 실패 시 실행 중단 | 런타임 평가 없음 |
| `checkSlow`, `checkfSlow` | 평가, 실패 시 실행 중단 | 런타임 평가 없음 | 런타임 평가 없음 |
| `verify`, `verifyf` | 평가, 실패 시 실행 중단 | 평가, 실패 시 실행 중단 | 평가, assert 진단 꺼짐 |
| `verifySlow` | 평가, 실패 시 실행 중단 | 평가, assert 진단 꺼짐 | 평가, assert 진단 꺼짐 |
| `ensure`, `ensureMsgf` | 평가, 실패 시 진단 후 `false` 반환 | 평가, 실패 시 진단 후 `false` 반환 | 평가, 진단 없이 `bool` 반환 |
| `ensureAlways`, `ensureAlwaysMsgf` | 평가, 반복 실패도 진단하고 `false` 반환 | 평가, 반복 실패도 진단하고 `false` 반환 | 평가, 진단 없이 `bool` 반환 |

이 표는 UE 5.8.2의 기본 설정을 기준으로 한다. Shipping은 패키징된 게임 타깃이다. `USE_CHECKS_IN_SHIPPING`과 `USE_ENSURES_IN_SHIPPING`으로 해당 진단 설정을 변경할 수 있다. `ensureAlways`의 `Always`는 진단이 켜져 있을 때 같은 위치의 반복 실패도 보고한다는 뜻이다.

현재 로그인 코드는 `CreateWidget()`을 먼저 호출하고 `JH_ASSERT(IsValid(LoginWidget), ...)`로 결과를 검사한 뒤 `Open()`을 호출한다. `OnLoad()`의 필수 `BindWidget` 4개와 Auth 서브시스템, `OnOpen()`의 소유 컨트롤러도 `JH_ASSERT`로 검사한다. 별도의 위젯 생성 실패 복구 분기는 없다.

프로젝트의 [JHAssert.h](../../JHGame/Source/JHGame/JHAssert.h)는 엔진 검사 설정과 별개로 다음 계약을 제공한다.

| 검사 | 적용 범위 | 실패 시 동작 |
|---|---|---|
| `JH_STATIC_ASSERT` | 컴파일 시점 | `static_assert`로 빌드 실패 |
| `JH_ASSERT` | Shipping을 포함한 모든 빌드 | 조건을 평가하고 `LowLevelFatalError` 및 `std::abort()`로 종료 |
| `JH_ASSERT_DBG` | Debug | `JH_ASSERT`와 동일하며 다른 구성에서는 조건을 평가하지 않음 |
| `JH_ASSERT_DEV` | Debug / Development | `JH_ASSERT`와 동일하며 다른 구성에서는 조건을 평가하지 않음 |

반드시 호출해야 하는 동작은 Assert 밖에서 먼저 실행하고 결과만 검사한다. 입력 오류·통신 실패처럼 예상 가능한 실패는 상태 코드와 일반 분기로 처리한다.

Project JH 백엔드의 `CORE_STATIC_ASSERT`는 `static_assert`를 감싼다. `CORE_ASSERT`는 백엔드의 Debug와 Release 모두에서 조건을 한 번 평가하고 실패하면 즉시 종료한다.

[언리얼의 Assert 매크로](https://dev.epicgames.com/documentation/unreal-engine/asserts-in-unreal-engine) · [백엔드 CoreMacro.h](../../Backend/Core/CoreMacro.h)

## BindWidget을 읽는 법

- `BindWidget`은 C++ 멤버와 디자이너 요소를 이름과 호환 타입으로 연결한다. 로그인 화면에는 `Edt_Email`과 `Edt_Password`가 `EditableTextBox`, `Btn_Login`이 `Button`, `Txt_Status`가 `TextBlock`으로 연결된다. 이름을 바꿀 때는 디자이너와 C++을 함께 바꾸고 Widget Blueprint를 컴파일해 확인한다.
- 위젯이 생성되는데 화면이 뜨지 않으면 `BP_Login_PlayerController`의 `LoginWidgetClass`, 뷰포트 등록 순으로 확인한다. 화면은 뜨는데 입력이 반응하지 않으면 바인딩 이름·타입, 이벤트 연결, 입력 모드와 포커스를 본다.


## LOCTEXT와 안내 문구

`#define LOCTEXT_NAMESPACE "JHLogin"`은 이 소스 파일의 `LOCTEXT()` 호출에 쓰이는 번역 네임스페이스를 정한다. 예를 들어 `LOCTEXT("Pending", "로그인 요청을 처리하고 있습니다.")`는 네임스페이스 `JHLogin`, 키 `Pending`, 원문으로 구성된 `FText`다. 같은 문구의 번역 식별자가 유지되도록 키를 안정적으로 관리하고, 파일 끝에서 `#undef LOCTEXT_NAMESPACE`로 매크로 정의를 끝낸다.

화면 안내처럼 번역하는 문구에는 `FText`를 유지하고, 입력 값을 Auth에 전달할 때는 `FString`으로 변환한다. 이메일 형식 검사는 Auth가 담당한다.

[언리얼 텍스트 현지화](https://dev.epicgames.com/documentation/unreal-engine/text-localization-in-unreal-engine)
