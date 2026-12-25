#pragma once

#include "CoreMinimal.h"
#include "UI/JHUserWidgetBase.h"
#include "JHLoginWidget.generated.h"

class UButton;
class UEditableTextBox;
class UTextBlock;

UCLASS(Abstract)
class JHGAME_API UJHLoginWidget : public UJHUserWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void OnLoad() override;
	virtual void OnUnload() override;
	virtual void OnOpen() override;
	virtual void OnClose() override;

private:
	UFUNCTION()
	void HandleEmailCommitted(const FText& InText, ETextCommit::Type InMethod);

	UFUNCTION()
	void HandlePasswordCommitted(const FText& InText, ETextCommit::Type InMethod);

	UFUNCTION()
	void SubmitLogin();

	void HandleLoginCompleted(const EJHStatusCode InStatusCode);
	void RefreshLoginState();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Edt_Email = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Edt_Password = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Login = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Status = nullptr;
};
