#pragma once

#include "d3d11.h"
#include "TRM_utils.h"
#include "ShaderSet_Hololens.h"
#include "ViewProjection.h"
#include "IntersectableObject.h"
#include "Wincodec.h" //For image processing for texture creation


class Button : public IntersectableObject
{
public:
	virtual void Action(long long currenttime)=0;
	void AcquiredFocus(long long currenttime);
	void LostFocus(long long currenttime);
	void Pressed(long long currenttime);
	void Released(long long currenttime);

public:
	Button();
	~Button();

	struct ButtonParameters
	{
		float width;
		float height;
	};
	void InitializeButton(ID3D11Device * device, ButtonParameters params, bool devicesupportsVPRT, ViewProjection * view_projection, std::wstring base_texture_file, std::wstring focused_texture_file, std::wstring pressed_texture_file);
	void SetAnchor(SpatialObject* anchor);
	void ReleaseResources();
	void Update(long long currenttime, XMFLOAT3 button_position, PerspectiveTransform* modelview, PerspectiveTransform* pt);
	void Render(ID3D11DeviceContext* deviceContext);

	

protected:
	bool rendering_enabled = true;
	bool initialized = false;

	void InitializeShaders(ID3D11Device * device, bool devicesupportsVPRT);

	ID3D11SamplerState * CreateSamplerState(ID3D11Device * dev);

	SpatialObject* anchor;


private:
	
	ID3D11BlendState* g_pBlendState = nullptr; //This should probably be a shared object.
	ShaderSet_Hololens t_shader; //These should also probably be shared eventually...
	ID3D11SamplerState* sampler = nullptr; //This should probably be shared.

	ViewProjection* view_projection;

	//ID3D11Texture2D * texture = nullptr;
	ID3D11ShaderResourceView * texture_resourceview = nullptr;

	ID3D11Texture2D * texture_base=nullptr;
	ID3D11ShaderResourceView * texture_base_resourceview = nullptr;
	ID3D11Texture2D * texture_focused = nullptr;
	ID3D11ShaderResourceView * texture_focused_resourceview = nullptr;
	ID3D11Texture2D * texture_pressed = nullptr;
	ID3D11ShaderResourceView * texture_pressed_resourceview = nullptr;

	static void CreateTexture(ID3D11Device* device, std::wstring filename, ID3D11Texture2D** texture, ID3D11ShaderResourceView** resourceview);
	
	struct VertexType_tex
	{
		XMFLOAT3 position;
		XMFLOAT2 texture;
	};
	Mesh<VertexType_tex> mesh_texture;
	void InitializeMesh(ID3D11Device * device, ButtonParameters params);

	//PerspectiveTransform model_pt;
};