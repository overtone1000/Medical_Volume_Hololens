#pragma once

#include "d3d11.h"
#include "..\Common\TRM_utils.h"
#include "ShaderSet_Hololens.h"
#include "ViewProjection.h"
#include "..\Graphics\Spatial\IntersectableObject.h"
#include "Wincodec.h" //For image processing for texture creation
#include "..\Graphics\Common\Renderable.h"
#include "ButtonTypes.h"

using namespace ButtonTypes;

class Button;

class ButtonHandler
{
public:
	virtual void ButtonAction(long long currenttime, Button* button) = 0;
};

class Button : public IntersectableObject, public Renderable
{
public:
	//virtual void Action(long long currenttime)=0;
	void AcquiredFocus(long long currenttime);
	void LostFocus(long long currenttime);
	void Pressed(long long currenttime);
	void Released(long long currenttime);

public:
	struct ButtonParameters
	{
		float width = 0.0f;
		float height = 0.0f;
		bool toggleable = false;
	};

	Button(ID3D11Device * device, ButtonHandler* action_handler, ButtonParameters params, ButtonType type, bool devicesupportsVPRT, ViewProjection * view_projection);
	~Button();

	void SetAnchor(SpatialObject* anchor);
	void ReleaseResources();
	void Update(long long currenttime, XMFLOAT3 button_position, SpatialObject* anchor, PerspectiveTransform* modelview, PerspectiveTransform* pt);
	void UpdateBuffers(ID3D11DeviceContext* deviceContext);
	void Render(ID3D11DeviceContext* deviceContext);
	ButtonType GetButtonType();
	bool ToggledOn();
	void SetToggle(bool toggle);

private:

	bool toggleable = false;
	bool toggled_on = false;

	void UpdateIcon();

	static std::wstring icon_directory;
	//virtual std::wstring IconName()=0;

	ButtonType button_type = Undefined;
	ButtonHandler* action_handler=nullptr;

protected:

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
	ID3D11Texture2D * texture_toggledon_base = nullptr;
	ID3D11ShaderResourceView * texture_toggledon_base_resourceview = nullptr;
	ID3D11Texture2D * texture_toggledon_focused = nullptr;
	ID3D11ShaderResourceView * texture_toggledon_focused_resourceview = nullptr;
	ID3D11Texture2D * texture_toggledon_pressed = nullptr;
	ID3D11ShaderResourceView * texture_toggledon_pressed_resourceview = nullptr;

	static void CreateTexture(ID3D11Device* device, std::wstring filename, ID3D11Texture2D** texture, ID3D11ShaderResourceView** resourceview);
	
	struct VertexType_tex
	{
		XMFLOAT3 position;
		XMFLOAT2 texture;
	};
	
	Mesh<VertexType_tex> mesh_texture;
	void InitializeMesh(ID3D11Device * device, ButtonParameters params);


	//Fade transitions
private:
	struct RenderingParameters
	{
		float alpha;
		XMFLOAT3 buffer;
	};
	RenderingParameters rend_params{ 0.0f, XMFLOAT3(0.0f,0.0f,0.0f) };
	ID3D11Buffer * rend_params_buffer;

public:
	void SetAlpha(float alpha);
};