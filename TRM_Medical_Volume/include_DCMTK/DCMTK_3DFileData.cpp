#include "DCMTK_3DFileData.h"

using namespace DirectX;

DCMTK_3DFileData::DCMTK_3DFileData()
{
}


DCMTK_3DFileData::~DCMTK_3DFileData()
{
}

void DCMTK_3DFileData::set_position_abs(XMFLOAT3 position_abs_newval)
{
	XMVECTOR v = XMLoadFloat3(&position_abs_newval);
	XMStoreFloat3(&position_abs_v, v);
	updatevalues();
}

void DCMTK_3DFileData::set_position_orig(XMFLOAT3 position_orig_newval)
{
	XMVECTOR v = XMLoadFloat3(&position_orig_newval);
	XMStoreFloat3(&position_orig_v, v);
	updatevalues();
}

XMFLOAT3 DCMTK_3DFileData::position_abs()
{
	return position_abs_v;
}

XMFLOAT3 DCMTK_3DFileData::position_orig()
{
	return position_orig_v;
}

XMFLOAT3 DCMTK_3DFileData::position_rel()
{
	return position_rel_v;
}

XMFLOAT3 DCMTK_3DFileData::depth_direction()
{
	return depth_direction_v;
}

float DCMTK_3DFileData::distance()
{
	return distance_v;
}

bool DCMTK_3DFileData::compare(DCMTK_3DFileData d1, DCMTK_3DFileData d2)
{
	return d1.distance() < d2.distance();
}

void DCMTK_3DFileData::updatevalues()
{
	//posrel
	XMVECTOR v1 = XMLoadFloat3(&position_abs_v);
	XMVECTOR v2 = XMLoadFloat3(&position_orig_v);
	XMVECTOR position_rel_xmvector = XMVectorSubtract(v1, v2);
	XMStoreFloat3(&position_rel_v, position_rel_xmvector);

	//cosdepth
	XMVECTOR norm_result = XMVector3Normalize(position_rel_xmvector);
	XMStoreFloat3(&depth_direction_v, norm_result);

	//distance
	XMVECTOR length_result = XMVector3Length(position_rel_xmvector);
	XMStoreFloat(&distance_v, length_result);
}