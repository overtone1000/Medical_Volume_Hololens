
#include "TRM_D3D.h"

bool TRM::DXMathHelper::float_equal(float val1, float val2, float epsilon)
{
	return abs(val1 - val2) < epsilon;
}

/*
bool TRM::DXMathHelper::vectors_equal(float* v1, float* v2, float epsilon, int dimensions)
{
	for (int n = 0; n < dimensions; n++)
	{
		if (!(floats_equal(v1[n], v2[n], epsilon))) { return false; }
	}
	return true;
}
*/

bool TRM::DXMathHelper::xmfloat3_equal(XMFLOAT3 v1, XMFLOAT3 v2, float epsilon)
{
	XMVECTOR vv1 = XMLoadFloat3(&v1);
	XMVECTOR vv2 = XMLoadFloat3(&v2);
	XMFLOAT3 ep_v(epsilon, epsilon, epsilon);
	XMVECTOR ep = XMLoadFloat3(&ep_v);
	XMVECTOR result = XMVectorNearEqual(vv1, vv2, ep);
	XMINT3 res_int;
	XMStoreSInt3(&res_int, result);
	return res_int.x && res_int.y && res_int.z;
}

void TRM::DXMathHelper::xmfloat3_copy(XMFLOAT3* from, XMFLOAT3 * to)
{
	XMVECTOR from_v = XMLoadFloat3(from);
	XMStoreFloat3(to, from_v);
}

void TRM::DXMathHelper::xmfloat3_cross(XMFLOAT3 v1, XMFLOAT3 v2, XMFLOAT3 *return_vector)
{
	XMVECTOR vv1 = XMLoadFloat3(&v1);
	XMVECTOR vv2 = XMLoadFloat3(&v2);
	XMVECTOR result = XMVector3Cross(vv1, vv2);
	XMStoreFloat3(return_vector, result);
}

float TRM::DXMathHelper::xmfloat3_dot(XMFLOAT3 v1, XMFLOAT3 v2)
{
	float retval;
	XMVECTOR vv1 = XMLoadFloat3(&v1);
	XMVECTOR vv2 = XMLoadFloat3(&v2);
	XMVECTOR result = XMVector3Dot(vv1, vv2);
	XMStoreFloat(&retval, result);
	return retval;
}

float TRM::DXMathHelper::xmfloat3_anglebetween(XMFLOAT3 v1, XMFLOAT3 v2)
{
	XMVECTOR vv1 = XMLoadFloat3(&v1);
	XMVector3Normalize(vv1);
	XMVECTOR vv2 = XMLoadFloat3(&v2);
	XMVector3Normalize(vv2);
	XMVECTOR vres = XMVector3AngleBetweenNormals(vv1,vv2);
	float retval;
	XMStoreFloat(&retval, vres);
	return retval;
}

float TRM::DXMathHelper::xmfloat3_length(XMFLOAT3 v)
{
	float retval;
	XMVECTOR vv = XMLoadFloat3(&v);
	XMVECTOR result = XMVector3Length(vv);
	XMStoreFloat(&retval, result);
	return retval;
}

std::string TRM::DXMathHelper::xmfloat3_tostring(XMFLOAT3 v)
{
	std::string retval = "";
	retval+=TRM::Strings::tostring(v.x);
	retval += ",";
	retval += TRM::Strings::tostring(v.y);
	retval += ",";
	retval += TRM::Strings::tostring(v.z);
	return retval;

}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_rotate(XMFLOAT3 rotate_0, XMFLOAT3 origin, XMFLOAT3 axis, float angle)
{
	XMFLOAT3 torotate = xmfloat3_component_subtract(rotate_0, origin);
	XMVECTOR torotate_v= XMLoadFloat3(&torotate);
	XMVECTOR axis_v= XMLoadFloat3(&axis);
	XMVECTOR quaternion = XMQuaternionRotationAxis(axis_v, angle);
	XMVECTOR rotated = XMVector3Rotate(torotate_v, quaternion);
	XMFLOAT3 retval;
	XMStoreFloat3(&retval, rotated);
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_norm(XMFLOAT3 v)
{
	XMFLOAT3 retval;
	XMVECTOR vv = XMLoadFloat3(&v);
	XMVECTOR result = XMVector3Normalize(vv);
	XMStoreFloat3(&retval, result);
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_add(XMFLOAT3 v1, XMFLOAT3 v2)
{
	XMFLOAT3 retval;
	retval.x = v1.x + v2.x;
	retval.y = v1.y + v2.y;
	retval.z = v1.z + v2.z;
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_subtract(XMFLOAT3 v1, XMFLOAT3 v2)
{
	XMFLOAT3 retval;
	retval.x = v1.x - v2.x;
	retval.y = v1.y - v2.y;
	retval.z = v1.z - v2.z;
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_multiply(XMFLOAT3 v1, XMFLOAT3 v2)
{
	XMFLOAT3 retval;
	retval.x = v1.x * v2.x;
	retval.y = v1.y * v2.y;
	retval.z = v1.z * v2.z;
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_divide(XMFLOAT3 v1, XMFLOAT3 v2)
{
	XMFLOAT3 retval;
	retval.x = v1.x / v2.x;
	retval.y = v1.y / v2.y;
	retval.z = v1.z / v2.z;
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_average(XMFLOAT3 v1, XMFLOAT3 v2, float fraction)
{
	XMFLOAT3 retval;
	retval.x = v2.x*fraction + v1.x*(1 - fraction);
	retval.y = v2.y*fraction + v1.y*(1 - fraction);
	retval.z = v2.z*fraction + v1.z*(1 - fraction);
	return retval;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_add(XMFLOAT3 v1, float f)
{
	v1.x += f;
	v1.y += f;
	v1.z += f;
	return v1;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_subtract(XMFLOAT3 v1, float f)
{
	v1.x -= f;
	v1.y -= f;
	v1.z -= f;
	return v1;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_multiply(XMFLOAT3 v1, float f)
{
	v1.x *= f;
	v1.y *= f;
	v1.z *= f;
	return v1;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_component_divide(XMFLOAT3 v1, float f)
{
	v1.x /= f;
	v1.y /= f;
	v1.z /= f;
	return v1;
}

XMFLOAT3 TRM::DXMathHelper::xmfloat3_lerp(XMFLOAT3 start, XMFLOAT3 end, float along)
{
	return XMFLOAT3(
		along*end.x + (1.0f - along)*start.x,
		along*end.y + (1.0f - along)*start.y,
		along*end.z + (1.0f - along)*start.z);
}

XMFLOAT4X4 TRM::DXMathHelper::xmfloat4X4_inverse(XMFLOAT4X4 m)
{
	XMFLOAT4X4 retval;
	XMMATRIX in;
	in = DirectX::XMLoadFloat4x4(&m);
	XMMATRIX out = DirectX::XMMatrixInverse(nullptr, in);
	DirectX::XMStoreFloat4x4(&retval, out);
	return retval;
}

void TRM::DXMathHelper::xmfloat3_to_float3(XMFLOAT3 v, float* outval)
{
	outval[0] = v.x;
	outval[1] = v.y;
	outval[2] = v.z;
}

XMFLOAT3 TRM::DXMathHelper::Transform(XMFLOAT3 from_vector, XMMATRIX* transform)
{
	XMVECTOR multvec = XMLoadFloat3(&from_vector);
	multvec.m128_f32[3] = 1.0;
	XMVECTOR result = XMVector4Transform(multvec, *transform);
	XMFLOAT3 retval;
	XMStoreFloat3(&retval, result);
	return retval;
}

float TRM::DXMathHelper::PointPlaneDistance(XMFLOAT3 v, XMFLOAT3 plane_p[3])
{
	XMVECTOR plane[3];
	for (int n = 0; n <= 2; n++)
	{
		plane[n] = XMLoadFloat3(&plane_p[n]);
	}
	XMVECTOR point = XMLoadFloat3(&v);
	XMVECTOR fullplane = XMPlaneFromPoints(plane[0], plane[1], plane[2]);
	XMVECTOR vresult = XMPlaneDotCoord(point, fullplane);
	float retval;
	XMStoreFloat(&retval, vresult);
	return retval;
}

bool TRM::DXMathHelper::LinePlaneIntersection(XMFLOAT3 line_p[2], XMFLOAT3 plane_p[3], XMFLOAT3* result)
{
	/*
	//Solution stolen straight from wikipedia at https://en.wikipedia.org/wiki/Line%E2%80%93plane_intersection
	XMFLOAT3 vec;
	vec = xmfloat3_component_subtract(line_p[1], plane_p[0]);
	XMVECTOR vec_v = XMLoadFloat3(&vec);
	XMFLOAT3 cols[3];
	cols[0] = xmfloat3_component_subtract(line_p[1], line_p[0]);
	cols[1] = xmfloat3_component_subtract(plane_p[1], plane_p[0]);
	cols[2] = xmfloat3_component_subtract(plane_p[2], plane_p[0]);
	XMFLOAT3X3 mat;
	for (int col = 0; col <= 2; col++)
	{
		mat.m[0][col] = cols[col].x;
		mat.m[1][col] = cols[col].y;
		mat.m[2][col] = cols[col].z;
	}
	XMMATRIX mat_m = XMLoadFloat3x3(&mat);
	XMVECTOR det;
	XMMATRIX mat_inverse_m = XMMatrixInverse(&det, mat_m);

	if (det.m128_f32[0] == 0)
	{
		//TRM::Output::debug("Determinant is zero.");
		result->x = NAN;
		result->y = NAN;
		result->z = NAN;
		return false;
	}

	XMVECTOR result_v = XMVector3Transform(vec_v, mat_inverse_m);
		
	//Really just need the first value from result.
	float t = result_v.m128_f32[0];
	XMFLOAT3 slope;
	slope = xmfloat3_component_subtract(line_p[0], line_p[1]);
	result->x = slope.x * t + line_p[1].x;
	result->y = slope.y * t + line_p[1].y;
	result->z = slope.z * t + line_p[1].z;

	return true;
	*/
	XMVECTOR plane[3];
	for (int n = 0; n <= 2; n++)
	{
		plane[n] = XMLoadFloat3(&plane_p[n]);
	}
	XMVECTOR line[2];
	for (int n = 0; n <= 1; n++)
	{
		line[n] = XMLoadFloat3(&line_p[n]);
	}
	XMVECTOR fullplane = XMPlaneFromPoints(plane[0], plane[1], plane[2]);
	XMVECTOR result_v = XMPlaneIntersectLine(fullplane, line[0], line[1]);
	
	//XMFLOAT3 retval;
	XMStoreFloat3(result, result_v);
	if (isnan<float>(result->x) || isnan<float>(result->y) || isnan<float>(result->z)) {
		return false;
	}
	return true;

}

bool TRM::D3D::Textures::Create2DTextureFromFile(ID3D11Device * device, std::wstring filename, ID3D11Texture2D ** texture, ID3D11ShaderResourceView ** resourceview)
{
	IWICImagingFactory *pFactory = nullptr;
	IWICBitmapDecoder *pDecoder = nullptr;
	IWICBitmapFrameDecode* pFrame = nullptr;
	WICPixelFormatGUID format;

	HRESULT hr;

	hr = CoCreateInstance(
		CLSID_WICImagingFactory,
		NULL,
		CLSCTX_INPROC_SERVER,
		IID_IWICImagingFactory,
		(LPVOID*)&pFactory
	);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't create imaging factory.");
		return false;
	}

	hr = pFactory->CreateDecoderFromFilename(
		filename.c_str(),
		NULL,
		GENERIC_READ,
		WICDecodeMetadataCacheOnDemand,
		&pDecoder);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't decode file.");
		return false;
	}

	hr = pDecoder->GetFrame(
		NULL,
		&pFrame);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't get frame from decoder.");
		return false;
	}

	hr = pFrame->GetPixelFormat(&format);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't get pixel format.");
		return false;
	}

	DXGI_FORMAT dxgiform = DXGI_FORMAT_R32G32B32A32_FLOAT;
	unsigned int bytespp = 16;

	if (format == GUID_WICPixelFormat128bppRGBAFloat)
	{
		dxgiform = DXGI_FORMAT_R32G32B32A32_FLOAT;
		bytespp = 16;
	}
	else if (format == GUID_WICPixelFormat96bppRGBFloat)
	{
		dxgiform = DXGI_FORMAT_R32G32B32_FLOAT;
		bytespp = 12;
	}
	else if (format == GUID_WICPixelFormat24bppBGR)
	{
		//BMPs made in paint are this
		dxgiform = DXGI_FORMAT_R8G8B8A8_UNORM; //incorrect
		bytespp = 4;
	}
	else if (format == GUID_WICPixelFormat32bppBGRA)
	{
		//PNGs made in paint are this
		dxgiform = DXGI_FORMAT_B8G8R8A8_UNORM;
		bytespp = 4;
	}
	else
	{
		dxgiform = DXGI_FORMAT_B8G8R8A8_UNORM;
		bytespp = 4;
		TRM::Output::debug("Unanticipated pixel format.");
	}

	D3D11_TEXTURE2D_DESC pDesc;
	hr = pFrame->GetSize(&pDesc.Width, &pDesc.Height);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't get frame size.");
		return false;
	}

	//pDesc.Width = 
	//pDesc.Height = imagedata.height;
	pDesc.MipLevels = 1;
	pDesc.ArraySize = 1;
	pDesc.Format = dxgiform;
	pDesc.SampleDesc.Count = 1;
	pDesc.SampleDesc.Quality = 0;
	pDesc.Usage = D3D11_USAGE_IMMUTABLE;
	pDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	pDesc.CPUAccessFlags = 0; //0 for no access
	pDesc.MiscFlags = 0; //was 0 in old program


							//UINT bytespervoxel = data.pixelsize; //not very elegant, may need to make image_data a class?
							//UINT row_byte_pitch = data.width*bytespervoxel;
							//UINT imagepitch = data.width*data.height*bytespervoxel;


							//For immutable resources, pInitialData must be populated.
	D3D11_SUBRESOURCE_DATA pInitialData[1];
	pInitialData[0].SysMemPitch = bytespp*pDesc.Width;
	pInitialData[0].SysMemSlicePitch = pInitialData[0].SysMemPitch*pDesc.Height;

	unsigned char* init_data = new unsigned char[pInitialData[0].SysMemSlicePitch];

	hr = pFrame->CopyPixels(NULL, pInitialData[0].SysMemPitch, pInitialData[0].SysMemSlicePitch, init_data);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't copy pixels to texture.");
		return false;
	}

	//Set the pointer for the D3D11_SUBRESOURCE_DATA to the pixel data
	pInitialData[0].pSysMem = init_data;

	//Create the Texture2D resource
	HRESULT res = device->CreateTexture2D(&pDesc, pInitialData, texture);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't create Texture2D.");
		return false;
	}

	delete[] init_data;

	// Setup the shader resource view description.
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = pDesc.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MostDetailedMip = 0;
	srvDesc.Texture2D.MipLevels = -1;

	// Create the shader resource view for the texture.
	res = device->CreateShaderResourceView(*texture, &srvDesc, resourceview);
	if (FAILED(hr))
	{
		TRM::Output::debug("Couldn't create texture resource view.");
		return false;
	}

	return true;
}
