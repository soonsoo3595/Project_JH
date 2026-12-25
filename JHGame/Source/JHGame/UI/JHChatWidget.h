#pragma once

#include "CoreMinimal.h"
#include "UI/JHUserWidgetBase.h"
#include "JHChatWidget.generated.h"

class UButton;
class UEditableTextBox;
class UScrollBox;
class UTextBlock;

UCLASS(Abstract)
class JHGAME_API UJHChatWidget : public UJHUserWidgetBase
{
	GENERATED_BODY()

protected:
	virtual void OnLoad() override;
	virtual void OnUnload() override;
	virtual void OnOpen() override;
	virtual void OnClose() override;

private:
	UFUNCTION()
	void HandleMessageCommitted(const FText& InText, ETextCommit::Type InMethod);

	UFUNCTION()
	void SubmitMessage();

	void HandleTextSent(EJHStatusCode InStatusCode);
	void HandleTextReceived(uint64 InSenderSessionId, const FString& InText);
	void HandleDisconnected(EJHStatusCode InStatusCode);
	void RefreshInput();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Connection = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> Scr_Messages = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Status = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> Edt_Message = nullptr;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Btn_Send = nullptr;

	bool bConnected = false;	// 로그인에 성공한 연결을 유지하는 동안만 전송한다.
	bool bPending = false;		// 전송 결과를 기다리는 동안 중복 입력을 막는다.
};
