#include "pch.h"
#include "Medical_Texture2D.h"

Medical_Texture2D::Medical_Texture2D(ID3D11Device * dev):Medical_Texture_Base(dev)
{
	tex_2D = nullptr;
}

Medical_Texture2D::~Medical_Texture2D()
{
	ReleaseResources();
	ReleaseData();
	Medical_Texture_Base::~Medical_Texture_Base();
}

void Medical_Texture2D::ReleaseData()
{
	imagedata.Release();
}

void Medical_Texture2D::ReleaseResources()
{
	Medical_Texture_Base::ReleaseResources();
	if (tex_2D != nullptr)
	{
		try
		{
			tex_2D->Release();
		}
		catch (int e)
		{
			TRM::Output::debug("Release error." + TRM::Strings::tostring(e));
		}
	}
}




ID3D11Texture2D * Medical_Texture2D::get_texture()
{
	ID3D11Texture2D * retval = tex_2D;
	return retval;
}

bool Medical_Texture2D::CreateTexture()
{
	ReleaseResources();
	
	D3D11_TEXTURE2D_DESC pDesc;
	pDesc.Width = imagedata.width;
	pDesc.Height = imagedata.height;
	pDesc.MipLevels = 1;
	pDesc.ArraySize = 1;
	pDesc.Format = DXGI_FORMAT_R32_FLOAT;
	pDesc.SampleDesc.Count = 1;
	pDesc.SampleDesc.Quality = 0;
	pDesc.Usage = D3D11_USAGE_IMMUTABLE;
	pDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	pDesc.CPUAccessFlags = 0; //0 for no access
	pDesc.MiscFlags = 0; //was 0 in old program

						 /*
						 UINT bytespervoxel = data.pixelsize; //not very elegant, may need to make image_data a class?
						 UINT row_byte_pitch = data.width*bytespervoxel;
						 UINT imagepitch = data.width*data.height*bytespervoxel;
						 */

						 //For immutable resources, pInitialData must be populated.
	D3D11_SUBRESOURCE_DATA pInitialData[1];
	pInitialData[0].SysMemPitch = imagedata.row_byte_pitch();
	pInitialData[0].SysMemSlicePitch = imagedata.slice_byte_pitch();

	//Set the pointer for the D3D11_SUBRESOURCE_DATA to the pixel data
	pInitialData[0].pSysMem = imagedata.data;

	//Create the Texture2D resource
	TRM::Output::debug("Creating Texture2D");
	HRESULT res = dev->CreateTexture2D(&pDesc, pInitialData, &tex_2D);
	if (res != 0)
	{
		TRM::Output::debug("Error: Problem with texture 2D creation");
		return false;
	}

	// Setup the shader resource view description.
	D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
	srvDesc.Format = pDesc.Format;
	srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MostDetailedMip = 0;
	srvDesc.Texture2D.MipLevels = -1;

	// Create the shader resource view for the texture.
	TRM::Output::debug("Creating Texture2D resource view");
	res = dev->CreateShaderResourceView(tex_2D, &srvDesc, &texture_resourceview);
	if (res != 0)
	{
		TRM::Output::debug("Error: Problem with texture 2D resource view creation");
		return false;
	}

	double center;
	double width;
	center = 93;
	width = 251;
	update_windows((float)center, (float)width);

	TRM::Output::debug("Texture2D Creation successful");
	
	return true;
}

void Medical_Texture2D::initialize_to_placeholder()
{
	imagedata.width = 13;
	imagedata.height = 13;

	float H = 100000.0F;
	float L = -100000.0F;
	imagedata.data = new float[13 * 13]{
		H,H,H,H,H,H,H,H,H,H,H,H,H,
		H,L,L,L,L,L,H,H,L,L,L,H,H,
		H,L,H,H,H,L,H,H,L,H,L,H,H,
		H,L,H,L,H,L,H,H,L,L,L,H,H,
		H,L,H,H,H,L,H,H,L,L,H,H,H,
		H,L,L,L,L,L,H,H,L,H,L,H,H,
		H,H,H,H,H,H,H,H,H,H,H,H,H,
		H,H,L,H,H,H,H,H,L,L,L,H,H,
		H,H,L,H,H,H,H,L,H,L,H,L,H,
		H,H,L,H,H,H,H,L,L,H,L,L,H,
		H,H,L,H,H,H,H,L,H,L,H,L,H,
		H,H,L,L,L,L,H,H,L,L,L,H,H,
		H,H,H,H,H,H,H,H,H,H,H,H,H
	};
}

static D3D11_INPUT_ELEMENT_DESC polygonLayout[2];
D3D11_INPUT_ELEMENT_DESC * Medical_Texture2D::inputelementdescription()
{
	polygonLayout[0].SemanticName = "POSITION";
	polygonLayout[0].SemanticIndex = 0;
	polygonLayout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	polygonLayout[0].InputSlot = 0;
	polygonLayout[0].AlignedByteOffset = 0;
	polygonLayout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[0].InstanceDataStepRate = 0;

	polygonLayout[1].SemanticName = "TEXCOORD";
	polygonLayout[1].SemanticIndex = 0;
	polygonLayout[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	polygonLayout[1].InputSlot = 0;
	polygonLayout[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
	polygonLayout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[1].InstanceDataStepRate = 0;

	return polygonLayout;
}