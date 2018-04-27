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
		//Orientation,
		Face_Me,
		Interaction_Mode,
		Load,
		Save,
		Lock,
		None,
		Perspective
	};

	static std::wstring IconName(ButtonType type)
	{
		switch (type)
		{
		case Move: return L"Move";
		case Scale: return L"Scale";
		case Window: return L"Window";
		case Rotate: return L"Rotate";
		//case Orientation: return L"Orientation";
		case Face_Me: return L"Face_Me";
		case Interaction_Mode: return L"Interaction_Mode";
		case Load: return L"Load";
		case Save: return L"Save";
		case Lock: return L"Lock";
		case None: return L"None";
		case Perspective: return L"Perspective";
		default: return L"Unknown";
		}
	}
}