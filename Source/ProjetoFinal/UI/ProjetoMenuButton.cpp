#include "UI/ProjetoMenuButton.h"

#include "Components/ButtonSlot.h"
#include "Rendering/DrawElements.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Input/SButton.h"

namespace
{
	class SProjetoMenuFocusButton : public SButton
	{
	public:
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
			FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle,
			bool bParentEnabled) const override
		{
			const int32 BaseLayer = SButton::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
			if (!HasKeyboardFocus())
			{
				return BaseLayer;
			}

			const FVector2D Size = AllottedGeometry.GetLocalSize();
			const float Inset = 2.0f;
			TArray<FVector2D> OutlinePoints;
			OutlinePoints.Add(FVector2D(Inset, Inset));
			OutlinePoints.Add(FVector2D(Size.X - Inset, Inset));
			OutlinePoints.Add(FVector2D(Size.X - Inset, Size.Y - Inset));
			OutlinePoints.Add(FVector2D(Inset, Size.Y - Inset));
			OutlinePoints.Add(FVector2D(Inset, Inset));

			FSlateDrawElement::MakeLines(
				OutDrawElements,
				BaseLayer + 1,
				AllottedGeometry.ToPaintGeometry(),
				OutlinePoints,
				ESlateDrawEffect::None,
				FLinearColor(1.0f, 0.78f, 0.18f, 1.0f),
				true,
				3.0f);
			return BaseLayer + 1;
		}
	};
}

TSharedRef<SWidget> UProjetoMenuButton::RebuildWidget()
{
	MyButton = SNew(SProjetoMenuFocusButton)
		.OnClicked(BIND_UOBJECT_DELEGATE(FOnClicked, SlateHandleClicked))
		.OnPressed(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandlePressed))
		.OnReleased(BIND_UOBJECT_DELEGATE(FSimpleDelegate, SlateHandleReleased))
		.OnHovered_UObject(this, &ThisClass::SlateHandleHovered)
		.OnUnhovered_UObject(this, &ThisClass::SlateHandleUnhovered)
		.ButtonStyle(&WidgetStyle)
		.ClickMethod(ClickMethod)
		.TouchMethod(TouchMethod)
		.PressMethod(PressMethod)
		.IsFocusable(IsFocusable);

	if (GetChildrenCount() > 0)
	{
		Cast<UButtonSlot>(GetContentSlot())->BuildSlot(MyButton.ToSharedRef());
	}

	return MyButton.ToSharedRef();
}
