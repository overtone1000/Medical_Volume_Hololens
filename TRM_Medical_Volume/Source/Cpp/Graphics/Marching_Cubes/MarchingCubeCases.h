#pragma once

#include "..\..\Common\TRM_utils.h"
#include <string>

namespace MarchingCubeCases
{
	enum BaseCase
	{
		Other,
		_01,
		_02,
		_03,
		_04,
		_05,
		_06,
		_07,
		_08,
		_09,
		_10,
		_11,
		_12,
		_13,
		_01_Inverse,
		_02_Inverse,
		_03_Inverse,
		_04_Inverse,
		_05_Inverse,
		_06_Inverse,
		_07_Inverse,
		_08_Inverse,
		_09_Inverse,
		_10_Inverse,
		_11_Inverse,
		_12_Inverse,
		_13_Inverse
	};
	enum FullCase {
		Other_0,
		_01_0,
		_02_0,
		_03_1,
		_03_2,
		_04_1_1,
		_04_1_2,
		_05_0,
		_06_1_1,
		_06_1_2,
		_06_2,
		_07_1,
		_07_2,
		_07_3,
		_07_4_1,
		_07_4_2,
		_08_0,
		_09_0,
		_10_1_1,
		_10_1_2,
		_10_2,
		_10_3_1, //Not shown in the article, but this happens if both face saddles are greater than threshold
		_10_3_2, //Is there a scenario here where the internal saddle might be less than threshold but both faces are above?
		_11_0,
		_12_1_1,
		_12_1_2,
		_12_2,
		_13_1,
		_13_2,
		_13_3,
		_13_4,
		_13_5_1,
		_13_5_2
	};
	enum InternalSaddleCase
	{
		BothOut,
		OnlyTrue,
		OnlyFalse,
		FalseAndTrue,
		NoCheck
	};
	static  MarchingCubeCases::BaseCase base_case_inverse(MarchingCubeCases::BaseCase bc)
	{
		switch (bc)
		{
		case  BaseCase::_01: return BaseCase::_01_Inverse;
		case  BaseCase::_02: return BaseCase::_02_Inverse;
		case  BaseCase::_03: return BaseCase::_03_Inverse;
		case  BaseCase::_04: return BaseCase::_04_Inverse;
		case  BaseCase::_05: return BaseCase::_05_Inverse;
		case  BaseCase::_06: return BaseCase::_06_Inverse;
		case  BaseCase::_07: return BaseCase::_07_Inverse;
		case  BaseCase::_08: return BaseCase::_08_Inverse;
		case  BaseCase::_09: return BaseCase::_09_Inverse;
		case  BaseCase::_10: return BaseCase::_10_Inverse;
		case  BaseCase::_11: return BaseCase::_11_Inverse;
		case  BaseCase::_12: return BaseCase::_12_Inverse;
		case  BaseCase::_13: return BaseCase::_13_Inverse;

		case  BaseCase::_01_Inverse: return BaseCase::_01;
		case  BaseCase::_02_Inverse: return BaseCase::_02;
		case  BaseCase::_03_Inverse: return BaseCase::_03;
		case  BaseCase::_04_Inverse: return BaseCase::_04;
		case  BaseCase::_05_Inverse: return BaseCase::_05;
		case  BaseCase::_06_Inverse: return BaseCase::_06;
		case  BaseCase::_07_Inverse: return BaseCase::_07;
		case  BaseCase::_08_Inverse: return BaseCase::_08;
		case  BaseCase::_09_Inverse: return BaseCase::_09;
		case  BaseCase::_10_Inverse: return BaseCase::_10;
		case  BaseCase::_11_Inverse: return BaseCase::_11;
		case  BaseCase::_12_Inverse: return BaseCase::_12;
		case  BaseCase::_13_Inverse: return BaseCase::_13;

		default: return BaseCase::Other;
		}
	}
	static std::string BaseCase_ToString(BaseCase c)
	{
		switch (c)
		{
		case  BaseCase::_01: return "01";
		case  BaseCase::_02: return "02";
		case  BaseCase::_03: return "03";
		case  BaseCase::_04: return "04";
		case  BaseCase::_05: return "05";
		case  BaseCase::_06: return "06";
		case  BaseCase::_07: return "07";
		case  BaseCase::_08: return "08";
		case  BaseCase::_09: return "09";
		case  BaseCase::_10: return "10";
		case  BaseCase::_11: return "11";
		case  BaseCase::_12: return "12";
		case  BaseCase::_13: return "13";

		case  BaseCase::_01_Inverse: return "01_Inverse";
		case  BaseCase::_02_Inverse: return "02_Inverse";
		case  BaseCase::_03_Inverse: return "03_Inverse";
		case  BaseCase::_04_Inverse: return "04_Inverse";
		case  BaseCase::_05_Inverse: return "05_Inverse";
		case  BaseCase::_06_Inverse: return "06_Inverse";
		case  BaseCase::_07_Inverse: return "07_Inverse";
		case  BaseCase::_08_Inverse: return "08_Inverse";
		case  BaseCase::_09_Inverse: return "09_Inverse";
		case  BaseCase::_10_Inverse: return "10_Inverse";
		case  BaseCase::_11_Inverse: return "11_Inverse";
		case  BaseCase::_12_Inverse: return "12_Inverse";
		case  BaseCase::_13_Inverse: return "13_Inverse";

		default: return "Other";
		}
	}
	static std::string FullCase_ToString(FullCase c)
	{
		switch (c)
		{
		case Other_0: return "Other";
		case _01_0: return "01.0";
		case _02_0: return "02.0";
		case  _03_1: return "03.1";
		case _03_2: return "03.2";
		case _04_1_1: return "04.1.1";
		case _04_1_2: return "04.1.2";
		case _05_0: return "05.0";
		case _06_1_1: return "06.1.1";
		case _06_1_2: return "06.1.2";
		case _06_2: return "06.2";
		case _07_1: return "07.1";
		case _07_2: return "07.2";
		case _07_3: return "07.3";
		case _07_4_1: return "07.4.1";
		case _07_4_2: return "07.4.2";
		case _08_0: return "08.0";
		case _09_0: return "09.0";
		case _10_1_1: return "10.1.1";
		case _10_1_2: return "10.1.2";
		case _10_2: return "10.2";
		case _10_3_1: return "10.3.1"; //Not shown in the article: return ""; but this happens if both face saddles are greater than threshold
		case _10_3_2: return "10.3.2"; //Is there a scenario here where the internal saddle might be less than threshold but both faces are above?
		case _11_0: return "11.0";
		case _12_1_1: return "12.1.1";
		case _12_1_2: return "12.1.2";
		case _12_2: return "12.2";
		case _13_1: return "13.1";
		case _13_2: return "13.2";
		case _13_3: return "13.3";
		case _13_4: return "13.4";
		case _13_5_1: return "13.5.1";
		case _13_5_2: return "13.5.2";
		default: return "Unanticipated (" + TRM_utils::tostring(c) + ")";
		}
	}
};