#include "JHUserWidgetBase.h"

void UJHUserWidgetBase::Open()
{
	if (IsInViewport() == false)
	{
		AddToViewport();
	}
}

void UJHUserWidgetBase::Close()
{
	RemoveFromParent();
}
