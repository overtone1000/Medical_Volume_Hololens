#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "Medical_Texture2D.h"
#include "Transform_Transition.h"
#include "ShaderSet_Hololens.h"
#include <thread>

using namespace Windows::Graphics::Holographic;
using namespace Windows::UI::Input::Spatial;
using namespace WindowsHolographicCodeSamples;

class ImageStream:RegularGrid_SpatialModel
{
public:
	ImageStream();
	~ImageStream();
	//Primary Functions
	void InitializeAsynchronously(ID3D11Device* device, ID3D11DeviceContext* deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator);
	void Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, bool devicesupportsVPRT, Windows::Perception::Spatial::SpatialLocator^ locator);
	void Render(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);
	void Update(ID3D11Device* device, HolographicFrame^ holographicFrame, SpatialInteractionSourceState^ pointerState);
private:

	void InitializeSpatialModel(ID3D11Device* device);
	//Initialization flag. Render and update should return without action if false.
	bool initialized = false;
	std::thread initialization_thread;
	bool context_initialized = false;

	//Create any static resources that are infrequently updated, including the vertex and index buffers
	struct VertexType_tex
	{
		XMFLOAT3 position;
		XMFLOAT3 texture;
	};
	
	Mesh<VertexType_tex> mesh_image; //= Mesh<VertexType_tex>(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	
	//Default and dynamic buffers
	bool UpdateBuffers(ID3D11DeviceContext* deviceContext, HolographicCameraPose^ cameraPose);

	//Shaders
	ShaderSet_Hololens t_shader_hl;
	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);

	//Texture and sampler
	ID3D11Texture2D* tex = nullptr;
	ID3D11ShaderResourceView** srv = nullptr;

	ID3D11BlendState* g_pBlendState;
	ID3D11SamplerState* GetSamplerState(ID3D11Device* dev);
	ID3D11SamplerState* CreateSamplerState(ID3D11Device* dev);
	ID3D11SamplerState* sampler = nullptr;

	//Gets rid of all created resources
	void ReleaseResources();

//Functions and instances related to spatial position and orientation
public:
	void SetPosition(DirectX::XMFLOAT3 position, long long time);
	void UpdateModelTransform(long long  currenttime);
private:
	//Spatial objects
	D3D11_VIEWPORT m_d3dViewport;
	ViewProjectionConstantBuffer viewProjectionConstantBufferData; //this needs to be updated every frame
	ID3D11Buffer* m_viewProjectionConstantBuffer;	
	Windows::Perception::Spatial::SpatialStationaryFrameOfReference^ m_referenceFrame;
};