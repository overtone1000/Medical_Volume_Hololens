#include "HLC_ImageStream.h"

HLC_ImageStream::HLC_ImageStream():
	tri_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_MODE::D3D11_CULL_NONE)
{
	
}

HLC_ImageStream::~HLC_ImageStream()
{
	ReleaseResources();
}

void HLC_ImageStream::ReleaseResources()
{

}

bool HLC_ImageStream::Initialize(ID3D11Device* device)
{

	std::wstring dir = TRM::FileSystem::Exe_Dir();
	std::wstring ps_filename = dir+L"Color_PS.cso";
	std::wstring vs_filename = dir+L"Color_VS.cso";

	D3D11_INPUT_ELEMENT_DESC vertex_input_description;
	vertex_input_description.SemanticName = "POSITION";
	vertex_input_description.SemanticIndex = 0;
	vertex_input_description.Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertex_input_description.InputSlot = 0;
	vertex_input_description.AlignedByteOffset = 0;
	vertex_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	vertex_input_description.InstanceDataStepRate = 0;

	D3D11_INPUT_ELEMENT_DESC color_input_description;
	color_input_description.SemanticName = "COLOR";
	color_input_description.SemanticIndex = 0;
	color_input_description.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	color_input_description.InputSlot = 0;
	color_input_description.AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	color_input_description.InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	color_input_description.InstanceDataStepRate = 0;

	std::vector<D3D11_INPUT_ELEMENT_DESC> colorinputelements =
	{
		vertex_input_description,
		color_input_description
	};

	if (!color_shader.Initialize(device, colorinputelements, ps_filename, vs_filename))
	{
		return false;
	}

	return true;
}

void HLC_ImageStream::Update(ID3D11Device* device)
{
	if (image_resized_flag)
	{
		float half_x;
		float half_y;
		float image_ratio = (float)image_width / (float)image_height;
		float window_ratio = (float)window_width / (float)window_height;
		if (image_ratio>window_ratio)
		{
			half_x = (float)(window_width) / 2.0f;
			half_y = half_x/image_ratio;
		}
		else
		{
			half_y = (float)(window_height) / 2.0f;
			half_x = half_y*image_ratio;
		}

		tri_mesh.Clear();

		std::vector<VertexType_col> vertices;
		std::vector<unsigned long> indices;

		VertexType_col vert;

		vert.color = XMFLOAT4(1, 0, 0, 1);
		vert.position = XMFLOAT3(-half_x, -half_y, 0);
		vertices.push_back(vert);

		vert.color = XMFLOAT4(0, 1, 0, 1);
		vert.position = XMFLOAT3(half_x, -half_y, 0);
		vertices.push_back(vert);

		vert.color = XMFLOAT4(0, 0, 1, 1);
		vert.position = XMFLOAT3(-half_x, half_y, 0);
		vertices.push_back(vert);

		vert.color = XMFLOAT4(1, 1, 1, 1);
		vert.position = XMFLOAT3(half_x, half_y, 0);
		vertices.push_back(vert);

		indices.push_back(0);
		indices.push_back(1);
		indices.push_back(2);
		indices.push_back(2);
		indices.push_back(1);
		indices.push_back(3);

		tri_mesh.Update(device, vertices, indices);

		image_resized_flag = false;
	}
}

void HLC_ImageStream::Render(ID3D11DeviceContext* context, ID3D11Buffer* projection_matrices)
{
	color_shader.PushToContext(context);

	context->VSSetConstantBuffers(0, 1, &projection_matrices);
	context->PSSetConstantBuffers(0, 1, &projection_matrices);

	tri_mesh.Render(context, 1);
}

void HLC_ImageStream::Window_Resized(int width, int height)
{
	window_width = width;
	window_height = height;
	CalculateMatrices();
	window_resized_flag = true;
}

void HLC_ImageStream::Image_Resized(int width, int height)
{
	image_width = width;
	image_height = height;
	CalculateMatrices();
	image_resized_flag = true;
}

ID3D11Buffer * HLC_ImageStream::GetMatrices()
{
	return buffer_matrices;
}

bool HLC_ImageStream::CalculateMatrices()
{
	float x_coef;
	float y_coef;
	float image_ratio = (float)image_width / (float)image_height;
	float window_ratio = (float)window_width / (float)window_height;
	if (image_ratio>window_ratio)
	{
		x_coef = (float)(window_width);
		y_coef = x_coef / image_ratio;
	}
	else
	{
		y_coef = (float)(window_height);
		x_coef = y_coef*image_ratio;
	}

	matrices_for_D3D.window_to_image.r[0] = XMVECTOR(1,0,0,1);
}
