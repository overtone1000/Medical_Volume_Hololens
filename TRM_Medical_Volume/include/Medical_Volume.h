#pragma once

#include <list>

#include <DirectXMath.h>
#include "Medical_Texture3D.h"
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

using namespace DirectX;
using namespace Medical_Structs;

class Medical_Volume
{
public:
	Medical_Volume();
	~Medical_Volume();

	XMFLOAT3 Modelspace_to_Texturespace(XMFLOAT3 realspace_vector);
	XMFLOAT3 Texturespace_to_Modelspace(XMFLOAT3 texturespace_vector);
	XMFLOAT3 Voxelspace_to_Texturespace(XMFLOAT3 voxelspace_vector);
	XMFLOAT3 Voxelspace_to_Modelspace(XMFLOAT3 voxelspace_vector); //Needs to be done?

	XMFLOAT3 Modelspace_VolumeCenter();

	Medical_Texture3D* GetTexture();
	ID3D11SamplerState* GetSamplerState();

	void ReleaseResources();

	bool Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, HWND hwnd, char* textureFilename);
	bool Initialized();
	bool Render(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix);

	bool Coordinate_System_Inverted_From_DICOM();

protected:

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
	void ConfigureTransforms(float scale_coordinate_system, bool invert_coordinate_system);

	struct positionsdata
	{
		XMFLOAT3 modelcenter;
		float padding;
		//16 bute boundary
	};
	bool update_positions = true;
	ID3D11Buffer* m_positions;

	bool m_loadingComplete = false;

	struct SpatialParameters
	{
		XMFLOAT3 origin;
		XMFLOAT3 volumedimension;
	};

	XMFLOAT3 modelspace_model_center=XMFLOAT3();
	
	void Define_Modelspace_to_Texturespace_Transform();
	XMMATRIX Modelspace_to_Texturespace_Transform=XMMatrixIdentity();
	XMMATRIX Modelspace_to_Texturespace_Transform_Normal = XMMatrixIdentity();

	bool coordinate_system_inverted_from_DICOM;
	void Define_Texturespace_to_Modelspace_Transform(float scale_coordinate_system, bool invert_coordinate_system);
	XMMATRIX Texturespace_to_Modelspace_Transform = XMMatrixIdentity();
	XMMATRIX Texturespace_to_Modelspace_Transform_Normal = XMMatrixIdentity();

	void Define_Voxelspace_to_Texturespace_Transform();
	XMMATRIX Voxelspace_to_Texturespace_Transform = XMMatrixIdentity();

	void Define_Voxelspace_to_Modelspace_Transform();
	XMMATRIX Voxelspace_to_Modelspace_Transform = XMMatrixIdentity();

	XMMATRIX CreateTransform(XMFLOAT3 from_origin, XMFLOAT3 to_origin,
		XMFLOAT3 from_dimensions, XMFLOAT3 to_dimensions,
		XMFLOAT3 from_to_to_normals[3]);

	XMFLOAT3 realspace_origin();
	XMFLOAT3 realspace_dimensions();
	XMFLOAT3 texturespace_origin();
	XMFLOAT3 texturespace_dimensions();

	bool LoadTexture(ID3D11Device*, ID3D11DeviceContext*, std::string);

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
	void Update(ID3D11Device* device, Transform_Transition::View camera_view, long long currenttime);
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
	bool UpdateRayCastingBuffers(ID3D11Device* device);

protected:
	float democursorsize=20;
	ID3D11SamplerState* CreateSamplerState(ID3D11Device* dev);
	int lastmillis = 0;
	int demosection = 0;
	float sectionfraction = 0.0;
	ID3D11SamplerState* sampler=nullptr;
	textureshader* t_shader;
	colorshader* c_shader;

	//this only needs to be updated when changed
	bool update_transform_buffer = true;
	ID3D11Buffer* m_worldtransformbuffer;
	
#pragma pack 4 //This should help make sure the structure is appropriately aligned for the buffer
	struct DynamicTransforms
	{
		XMMATRIX worldToModel;
		XMMATRIX worldToModel_normal;
		XMMATRIX modelToWorld;
		XMMATRIX modelToWorld_normal;
	};
	static_assert((sizeof(DynamicTransforms) % (sizeof(float) * 4)) == 0, "View/projection constant buffer size must be 16-byte aligned (16 bytes is the length of four floats).");

	DynamicTransforms dtransforms;
	
	XMFLOAT3 GetNextPosition();
	void SetPosition(DirectX::XMFLOAT3 new_position, long long  currenttime, long long  transitiontime);
	void SetTransform(Transform_Transition::TransformParameters new_transform, long long  currenttime, long long  transitiontime);
	void UpdateModelTransform(long long  currenttime);
	Transform_Transition transitioner;
};

