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
			// Hug the chamfered octagonal contour of T_UI_Btn_* (6px/2 = 3px shadow margin, 10px/2 = 5px chamfer)
			const float Inset = 2.5f;
			const float Chamfer = 5.5f;
			const float L = Inset;
			const float R = Size.X - Inset;
			const float T = Inset;
			const float B = Size.Y - Inset;

			TArray<FVector2D> OutlinePoints;
			OutlinePoints.Reserve(9);
			OutlinePoints.Add(FVector2D(L + Chamfer, T));
			OutlinePoints.Add(FVector2D(R - Chamfer, T));
			OutlinePoints.Add(FVector2D(R, T + Chamfer));
			OutlinePoints.Add(FVector2D(R, B - Chamfer));
			OutlinePoints.Add(FVector2D(R - Chamfer, B));
			OutlinePoints.Add(FVector2D(L + Chamfer, B));
			OutlinePoints.Add(FVector2D(L, B - Chamfer));
			OutlinePoints.Add(FVector2D(L, T + Chamfer));
			OutlinePoints.Add(FVector2D(L + Chamfer, T));

			FSlateDrawElement::MakeLines(
				OutDrawElements,
				BaseLayer + 1,
				AllottedGeometry.ToPaintGeometry(),
				OutlinePoints,
				ESlateDrawEffect::None,
				FLinearColor(1.0f, 0.90f, 0.52f, 0.90f),
				true,
				1.75f);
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
