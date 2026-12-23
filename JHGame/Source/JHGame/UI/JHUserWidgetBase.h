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
