#pragma once
namespace Medical_Structs
{
	enum Anatomic_Orientation
	{
		Default,
		Axial,
		Sagittal,
		Coronal,
		Bottom,
		Side
	};
	enum Slice_Orientation
	{
		XY,
		YZ,
		XZ
	};
	enum DisplayMode
	{
		Demonstration,
		OrientationSlice,
		FloatingSlice,
		LockedSlice
	};
};

