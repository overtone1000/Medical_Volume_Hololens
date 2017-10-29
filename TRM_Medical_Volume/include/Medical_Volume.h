#pragma once

#include <list>


#include "Medical_Texture3D.h"
#include "Raycaster.h"
#include "DXMathHelper.h"

#include <d3d11.h>
//#include "DCMTK_Operations.h"
#include "Data_2D.h"
#include "Mesh.h"

#include "colorshader.h"
#include "textureshader.h"

#include <cmath>

#include "Transform_Transition.h"

#include "Medical_Structs.h"

#include "SpatialModel.h"
#include "RegularGrid.h"

using namespace DirectX;
using namespace Medical_Structs;

class Medical_Volume
{

public:
	Medical_Volume();
	~Medical_Volume();

	Medical_Texture3D* GetTexture();
	ID3D11SamplerState* GetSamplerState();

	void ReleaseResources();

	bool Initialize(ID3D11Device* device, HWND hwnd, char* textureFilename);
	bool Initialized();
	bool Render(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix);

	void EnableRendering();
	void DisableRendering();
	bool RenderingEnabled();

	SpatialModel* model;

private:
	bool rendering_enabled = true;

	

protected:
	
	Raycaster raycaster;

	void InitializeSpatialModel(ID3D11Device* device, float scale, bool modelspace_is_righthanded);
	SpatialModel* CreateRegularGridModel(ID3D11Device* device, float scale, bool modelspace_is_righthanded);
	SpatialModel* CreateSectionedPyramidModel(ID3D11Device* device, float scale, bool modelspace_is_righthanded);

	struct VertexType_col
	{
		XMFLOAT3 position;
		XMFLOAT4 color;
	};
	struct VertexType_tex
	{
		XMFLOAT3 position;
		XMFLOAT3 texture;
	};
	struct VertexType_rc
	{
		XMFLOAT3 position;
		unsigned int slice_orientation;
	};

	Medical_Texture3D* t3D = nullptr;
	
#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct positionsdata
	{
		XMFLOAT3 modelcenter;
		float padding;
		//16 bute boundary
	};
	static_assert((sizeof(positionsdata) % (sizeof(float) * 4)) == 0, "Align to 16 bytes");

	bool update_positions = true;
	ID3D11Buffer* m_positions;

	bool m_loadingComplete = false;

	struct SpatialParameters
	{
		XMFLOAT3 origin;
		XMFLOAT3 volumedimension;
	};

	
	
	bool LoadTexture(ID3D11Device*, std::string);

	ID3D11SamplerState* GetSamplerState(ID3D11Device* dev);

private:
	DisplayMode mode=DisplayMode::FloatingSlice;
protected:
	void BuildOrientationPairs();
	static const int numberofviews = 6;
	Transform_Transition::View views[numberofviews];

public:
	Transform_Transition::View GetOrientationView(Anatomic_Orientation orientation);

	void SetDisplayMode(DisplayMode mode);

protected:
	struct SliceLocationParameters
	{
		float current_texturespacedistance = 0.5;
		float slice_displacement_low = 0;
		float slice_displacement_high = 1;
		XMFLOAT3 texture_plane[3];
		XMFLOAT3 texture_plane_normal;
		Transform_Transition::View cam_adjustment;
	};
	SliceLocationParameters slice_status;
	Anatomic_Orientation slice_orientation = Anatomic_Orientation::Default;

private:
	struct intersection
	{
		XMFLOAT3 location = XMFLOAT3();
		float angle;
		static bool intersection_comparison(intersection i1, intersection i2)
		{
			return i1.angle > i2.angle;
		};
	};

public:
	void Update(ID3D11Device* device, XMFLOAT3 camera_position, Transform_Transition::View camera_view, long long currenttime);
	void SetSliceOrientation(Anatomic_Orientation new_orientation);

	//The slice
	Mesh<VertexType_tex> mesh_slice; //= Mesh<VertexType_tex>(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	bool UpdateSliceBuffers(ID3D11Device* device, Slice_Orientation orientation);
	void OrientSliceTowardCamera(long long currenttime);
	void OrientSliceTowardCamera(long long currenttime, Transform_Transition::View cameraview);
	void OrientSliceAlongOrientation(ID3D11Device * device); //This needs to be rewritten to not call UpdateSliceBuffers(ID3D11Device*,XMFLOAT3). Too inefficient.
	bool UpdateSliceBuffers(ID3D11Device* device, XMFLOAT3 texturespaceplane[3]); //This needs to be completely rewritten.
	bool UpdateSliceBuffers(ID3D11Device* device);
	bool UpdateSliceBuffers2(ID3D11Device* device);
	
	
	void TexturespaceDistanceDelta(float texturespacedistance_delta);
	bool UpdateSliceBuffersDemo(ID3D11Device* device);

	//Cube around slice
	Mesh<VertexType_col> mesh_slicerim;
	bool UpdateSliceRimBuffers(ID3D11Device* device);
	bool UpdateSliceRimBuffers(ID3D11Device* device, XMFLOAT3* points, int point_count);

	//Cube around slice
	Mesh<VertexType_col> mesh_cube;
	bool UpdateCubeBuffers(ID3D11Device* device);

	//3D cursor
	Mesh<VertexType_col> mesh_3Dcursor;
	bool Update3DcursorBuffers(ID3D11Device * device, XMFLOAT3 point, float size);
	bool Update3DcursorBuffers(ID3D11Device * device, int numberofcursors, XMFLOAT3* points, float size);
	bool Update3DcursorBuffers(ID3D11Device * device, int numberofcursors, XMFLOAT3* points, XMFLOAT4* colors, float size);

	//Axes
	Mesh<VertexType_col> mesh_axes;
	bool UpdateAxesBuffers(ID3D11Device* device, float size);

	//Raycasting
	Mesh<VertexType_rc> mesh_raycast;
	bool UpdateRayCastingVertexBuffers(ID3D11Device* device);

protected:
	float democursorsize=20;
	ID3D11SamplerState* CreateSamplerState(ID3D11Device* dev);
	int lastmillis = 0;
	int demosection = 0;
	float sectionfraction = 0.0;
	ID3D11SamplerState* sampler=nullptr;
	textureshader* t_shader;
	colorshader* c_shader;
};

