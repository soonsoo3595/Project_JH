#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JHUserWidgetBase.generated.h"

UCLASS(Abstract)
class JHGAME_API UJHUserWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void RemoveFromParent() override;

	UFUNCTION(BlueprintCallable, Category = "UI")
	void Load();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void Unload();

	// 화면 표시와 숨김은 Open()/Close()로만 한다.
	// SetVisibility로 직접 숨기면 OnClose()가 호출되지 않고 Open()으로 다시 표시되지 않는다.
	UFUNCTION(BlueprintCallable, Category = "UI")
	void Open();

	UFUNCTION(BlueprintCallable, Category = "UI")
	void Close();

	bool IsOpen() const;

protected:
	// 하위 위젯은 단계별 훅에서 연결, 초기화 및 정리 작업을 수행한다.
	virtual void OnLoad() {}
	virtual void OnUnload() {}
	virtual void OnOpen() {}
	virtual void OnClose() {}

private:
	bool bLoaded = false;
	bool bOpen = false;
};
