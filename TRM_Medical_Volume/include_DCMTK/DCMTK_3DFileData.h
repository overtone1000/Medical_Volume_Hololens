#pragma once

#include <string>

//DCMTK includes
#include <dcmtk/config/osconfig.h>
#include <dcmtk/ofstd/ofstd.h>
#include <dcmtk/oflog/oflog.h>
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmdata/dcistrmf.h>
#include <dcmtk/dcmimgle/dcmimage.h>

#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
//#pragma comment(lib, "NetAPI32.lib")
//#pragma comment(lib, "Wsock32.lib")
//#pragma comment(lib, "ofstd.lib")
//#pragma comment(lib, "oflog.lib")

//DirectX includes
#include <DirectXMath.h>

using namespace DirectX;


class DCMTK_3DFileData
{
public:
	DCMTK_3DFileData();
	~DCMTK_3DFileData();
	std::string filename;
	bool validdicom;
	std::string StudyUID;
	std::string SeriesUID;
	std::string PatientPosition;
	std::string Orientation;
	std::string PixelSpacing;
	void set_position_abs(XMFLOAT3 position_abs_newval);
	void set_position_orig(XMFLOAT3 position_orig_newval);
	XMFLOAT3 position_abs();
	XMFLOAT3 position_orig();
	XMFLOAT3 position_rel();
	XMFLOAT3 depth_direction();
	float distance();
	static bool compare(DCMTK_3DFileData d1, DCMTK_3DFileData d2);
private:
	void updatevalues();
	XMFLOAT3 position_abs_v;
	XMFLOAT3 position_orig_v;
	XMFLOAT3 position_rel_v;
	XMFLOAT3 depth_direction_v;
	float distance_v;
};

