#pragma once

namespace ButtonTypes
{
	enum ButtonType
	{
		Undefined,
		Move,
		Scale,
		Window,
		Rotate,
		Orientation
	};

	static std::wstring IconName(ButtonType type)
	{
		switch (type)
		{
		case Move: return L"Move";
		case Scale: return L"Scale";
		case Window: return L"Window";
		case Rotate: return L"Rotate";
		case Orientation: return L"Orientation";
		}
	}
}