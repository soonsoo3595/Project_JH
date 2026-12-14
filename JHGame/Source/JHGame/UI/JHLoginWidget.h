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

public:
	virtual void Open() override;
	virtual void Close() override;

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Edt_Email;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Edt_Password;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Login;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Status;

private:
	UFUNCTION()
	void OnEmailCommitted(const FText& Text, ETextCommit::Type Method);

	UFUNCTION()
	void OnPasswordCommitted(const FText& Text, ETextCommit::Type Method);

	UFUNCTION()
	void ClearStatus(const FText& Text);

	UFUNCTION()
	void SubmitLogin();
};
