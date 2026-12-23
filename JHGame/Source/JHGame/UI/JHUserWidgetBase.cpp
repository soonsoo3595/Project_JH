#include "JHUserWidgetBase.h"

void UJHUserWidgetBase::RemoveFromParent()
{
	if (HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed) == false)
	{
		Close();
	}
	Super::RemoveFromParent();
}

void UJHUserWidgetBase::Load()
{
	if (bLoaded == false)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		bLoaded = true;
		OnLoad();
	}
	if (bLoaded && IsInViewport() == false)
	{
		Close();
		AddToViewport();
	}
}

void UJHUserWidgetBase::Unload()
{
	if (bLoaded == false)
	{
		return;
	}

	Close();
	bLoaded = false;
	OnUnload();
	RemoveFromParent();
}

void UJHUserWidgetBase::Open()
{
	if (IsOpen())
	{
		return;
	}
	Load();
	if (bLoaded == false || IsInViewport() == false)
	{
		return;
	}

	bOpen = true;
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	OnOpen();
}

void UJHUserWidgetBase::Close()
{
	if (bOpen == false)
	{
		return;
	}

	bOpen = false;
	SetVisibility(ESlateVisibility::Collapsed);
	OnClose();
}

bool UJHUserWidgetBase::IsOpen() const
{
	return bLoaded && bOpen && IsInViewport() && IsVisible();
}
