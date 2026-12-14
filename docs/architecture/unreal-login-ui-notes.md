# 언리얼 로그인 UI 개발 노트

2026-12-14 · Project JH · UE 5.8.2

오늘 작성한 로그인 화면을 기준으로, 각 클래스가 무엇을 담당하고 입력 이벤트가 어디서 처리되는지 정리했다. 현재 흐름은 이메일 형식과 비밀번호 입력을 확인하는 데까지다.

## 로그인 화면이 열리는 흐름

1. `AJHLoginPlayerController::BeginPlay()`가 `IsLocalPlayerController()`를 확인한다.
2. `CreateWidget<UJHUserWidgetBase>(this, LoginWidgetClass)`로 위젯을 생성한다. `BP_Login_PlayerController`의 클래스 기본값에서 `WBP_Login_Main`을 지정한다.
3. 위젯의 `NativeOnInitialized()`에서 입력창과 버튼 이벤트를 연결한다.
4. 컨트롤러가 `Open()`을 호출하면 공통 부모가 위젯을 뷰포트에 붙이고, 로그인 위젯이 UI 전용 입력 모드와 이메일 입력창 포커스를 설정한다.
5. 컨트롤러가 종료되면 `Close()`를 호출하고 위젯 참조를 비운다. 로그인 위젯은 화면을 닫을 때 비밀번호와 안내 문구를 지운다.

| 구성 요소 | 책임 |
|---|---|
| `AJHLoginPlayerController` | 위젯 생성과 열기·닫기 요청 |
| `UJHUserWidgetBase` | `Open()`과 `Close()`의 공통 뷰포트 처리 |
| `UJHLoginWidget` | 로그인 입력 이벤트, 유효성 검사, 포커스, 닫을 때 입력 정리 |
| `Content/Blueprints/UI/WBP_Login_Main` | UMG 디자이너에서 편집하는 화면 배치, 스타일, 비밀번호 마스킹 |

`LoginWidgetClass`는 만들 **클래스**를 담는 `TSubclassOf`이고, `LoginWidget`은 생성된 **인스턴스**를 가리키는 `TObjectPtr`이다. 컨트롤러는 공통 부모 타입으로 `Open()`과 `Close()`를 호출하고, 가상 함수가 로그인 위젯의 구현을 실행한다. 같은 C++ 부모를 유지하면서 컨트롤러 블루프린트의 클래스 기본값을 바꾸면 화면을 교체할 수 있다.

관련 소스는 [로그인 컨트롤러](../../JHGame/Source/JHGame/Player/JHLoginPlayerController.cpp), [공통 위젯](../../JHGame/Source/JHGame/UI/JHUserWidgetBase.cpp), [로그인 위젯](../../JHGame/Source/JHGame/UI/JHLoginWidget.cpp)에서 볼 수 있다.

## 로컬 컨트롤러와 위젯의 소유 플레이어

- `IsLocalPlayerController()`는 이 게임 인스턴스에서 직접 입력을 받는 플레이어인지 확인한다. 단독 실행과 일반 클라이언트의 자기 플레이어는 통과한다. 리슨 서버의 호스트도 통과한다. 데디케이티드 서버나 서버가 관리하는 원격 플레이어의 컨트롤러는 통과하지 않는다.
- `GetOwningPlayer()`는 위젯에 연결된 플레이어 컨텍스트에서 컨트롤러를 가져온다. 유효한 컨텍스트가 없으면 `nullptr`을 반환한다. 현재는 로컬 컨트롤러가 자기 자신을 전달해 위젯을 만들므로 정상 흐름에서 그 컨트롤러를 얻는다. 데디케이티드 서버에서는 위젯 생성 자체를 건너뛴다.
- 로컬 로그인 레벨에서 IOCP 서버에 접속하는 일은 언리얼의 플레이어 소유권이나 네트워크 모드를 바꾸지 않는다. 서버 권한이 필요한 로직에서 사용하는 `HasAuthority()`는 별개의 검사다.

[UUserWidget API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/UMG/Blueprint/UUserWidget)

## 입력 이벤트와 포커스

| API | 실제 로그인 화면의 동작 |
|---|---|
| `OnTextChanged` | 입력이 바뀌면 이전 오류나 안내 문구를 지운다. |
| `OnTextCommitted` | Enter를 누르거나 포커스가 빠질 때 호출될 수 있다. 코드는 `ETextCommit::OnEnter`만 처리한다. 이메일에서는 비밀번호 칸으로 이동하고, 비밀번호에서는 제출한다. |
| `SetUserFocus(PlayerController)` | 지정한 플레이어의 포커스를 해당 위젯으로 옮긴다. 입력 모드는 그대로 유지된다. Enter로 다음 칸에 이동하거나 검증에 실패한 입력창으로 돌아갈 때 쓴다. |
| `FInputModeUIOnly::SetWidgetToFocus()` | `SetInputMode()`를 적용할 때 포커스를 줄 Slate 위젯을 지정한다. 로그인 화면을 열 때 이메일 칸을 지정한다. |

`Edt_Email`은 UMG의 `UEditableTextBox`이고, `SetWidgetToFocus()`는 Slate의 `TSharedPtr<SWidget>`을 받는다. `GetCachedWidget()`은 이미 만들어진 내부 Slate 위젯을 반환한다. 아직 만들어지지 않았다면 빈 포인터가 나올 수 있으므로, 현재 코드는 먼저 `Super::Open()`을 호출해 위젯을 뷰포트에 붙인다.

화면을 제거하는 것과 입력 모드를 되돌리는 것은 별개다. 현재 로그인 종료 경로는 위젯을 정리한다. 같은 컨트롤러에서 다른 화면이나 게임플레이를 이어 붙일 때는 다음 화면에 맞는 입력 모드와 포커스를 명시해야 한다.

[입력창 이벤트](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Slate/SEditableTextBox/FArguments/OnTextCommitted) · [UWidget API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/UMG/UWidget?application_version=5.8) · [FInputModeUIOnly API](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FInputModeUIOnly?application_version=5.8)

## 위젯 생명주기와 델리게이트

| 함수 | 호출 기준과 용도 |
|---|---|
| `NativeOnInitialized()` | 런타임 위젯 인스턴스당 한 번 초기화한다. 현재 로그인 위젯이 `BindWidget` 자식의 이벤트를 연결하는 위치다. |
| `NativeConstruct()` | 내부 Slate 위젯의 구성 시점이다. 같은 인스턴스에서도 다시 호출될 수 있다. |
| `NativeDestruct()` | 내부 Slate 위젯이 해제되는 시점이다. C++ 소멸자와 별개이며, 같은 인스턴스에서도 여러 번 호출될 수 있다. |
| `Open()` / `Close()` | 프로젝트가 정한 명시적인 화면 표시·종료 동작이다. 포커스 지정이나 비밀번호 초기화처럼 열고 닫을 때마다 필요한 처리를 둔다. |

`AddUniqueDynamic()`은 같은 객체와 함수의 중복 등록을 막는다. 화면이 닫힐 때 등록을 풀어 주는 기능은 없다. 현재처럼 같은 위젯 인스턴스에서 자기 자식의 이벤트를 계속 사용하는 경우에는 `NativeDestruct()`에 `RemoveDynamic()`을 둘 필요가 없다. 한 번만 바인딩한 뒤 `NativeDestruct()`에서 해제하면, 같은 인스턴스를 다시 열었을 때 `NativeOnInitialized()`가 다시 호출되지 않아 입력 처리가 끊길 수 있다.

`GameInstance`나 서브시스템처럼 UI보다 오래 살아 있는 객체를 구독하고 화면이 열린 동안에만 알림을 받아야 한다면, 열 때 등록하고 닫을 때 `RemoveDynamic()`으로 해제하는 식으로 짝을 맞춘다.

[위젯 초기화 생명주기](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/UMG/Blueprint/UUserWidget/OnInitialized)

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

현재 로그인 코드는 `CreateWidget()`을 먼저 호출하고 `JH_ASSERT_DEV`로 결과를 검사한다. 이어지는 `if (LoginWidget)`이 모든 빌드에서 결과를 확인하므로, Shipping에서 위젯 생성에 실패하면 `Open()`을 건너뛴다. 위젯 초기화 시 필수 `BindWidget` 4개와 화면을 열 때 소유 컨트롤러도 `JH_ASSERT_DEV`로 검사한다. 반드시 호출해야 하는 함수를 `check(InitializeSomething())`처럼 넣으면 Shipping에서 호출이 빠질 수 있다. 실행 중 발생할 수 있는 실패에는 일반 `if`로 처리 경로를 둔다.

Project JH 백엔드의 `CORE_STATIC_ASSERT`는 `static_assert`를 감싼다. `CORE_ASSERT`는 백엔드의 Debug와 Release 모두에서 조건을 한 번 평가하고 실패하면 즉시 종료한다.

[언리얼의 Assert 매크로](https://dev.epicgames.com/documentation/unreal-engine/asserts-in-unreal-engine) · [백엔드 CoreMacro.h](../../Backend/Core/CoreMacro.h)

## BindWidget을 읽는 법

- `BindWidget`은 C++ 멤버와 디자이너 요소를 이름과 호환 타입으로 연결한다. 로그인 화면에는 `Edt_Email`과 `Edt_Password`가 `EditableTextBox`, `Btn_Login`이 `Button`, `Txt_Status`가 `TextBlock`으로 연결된다. 이름을 바꿀 때는 디자이너와 C++을 함께 바꾸고 Widget Blueprint를 컴파일해 확인한다.
- 위젯이 생성되는데 화면이 뜨지 않으면 `BP_Login_PlayerController`의 `LoginWidgetClass`, 뷰포트 등록 순으로 확인한다. 화면은 뜨는데 입력이 반응하지 않으면 바인딩 이름·타입, 이벤트 연결, 입력 모드와 포커스를 본다.


## LOCTEXT와 안내 문구

`#define LOCTEXT_NAMESPACE "JHLogin"`은 이 소스 파일의 `LOCTEXT()` 호출에 쓰이는 번역 네임스페이스를 정한다. 예를 들어 `LOCTEXT("InvalidEmail", "이메일 형식을 확인해 주세요.")`는 네임스페이스 `JHLogin`, 키 `InvalidEmail`, 원문으로 구성된 `FText`다. 같은 문구의 번역 식별자가 유지되도록 키를 안정적으로 관리하고, 파일 끝에서 `#undef LOCTEXT_NAMESPACE`로 매크로 정의를 끝낸다.

화면 안내처럼 번역하는 문구에는 `FText`를 유지하고, 현재 이메일 형식 검사처럼 문자열 분석이 필요한 지점에서 `FString`으로 변환한다.

[언리얼 텍스트 현지화](https://dev.epicgames.com/documentation/unreal-engine/text-localization-in-unreal-engine)
