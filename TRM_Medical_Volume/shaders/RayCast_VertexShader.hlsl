// A constant buffer that stores per-mesh data.
cbuffer ModelConstantBuffer : register(b0)
{
	float4x4 modelToWorld; //Translates from model space to world space, accounting for rotation and translation
	float4x4 modelToWorld_normal; //Translates from model space to world space, accounting for rotation only
	float4x4 worldToModel;
	float4x4 worldToModel_normal;
};

// A constant buffer that stores each set of view and projection matrices in column-major format.
cbuffer ViewProjectionConstantBuffer : register(b1)
{
	float4   cameraPositions[2];
	float4   lightPosition;
	float4x4 viewProjection[2];
};

cbuffer TransformsBuffer : register(b2)
{
	float4x4 textureToModel;
	float4x4 textureToModel_normal;
	float4x4 modelToTexture;
	float4x4 modelToTexture_normal;
	uint4 modeldimensions;
};

// Structs
struct VertexInputType
{
	float4 tex3D_position : POSITION;
	uint   instId  : SV_InstanceID; //VPRT only
};

struct PixelInputType
{
	uint slice_orientation : TEXCOORD3;
	float3 tex3D_position : TEXCOORD0;
	float4 world_position : TEXCOORD1;
	float4 screen_position : SV_POSITION;
	float4 ray_direction : NORMAL0;
	uint   idx         : TEXCOORD2;
	//uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};


// Main
PixelInputType main(VertexInputType input)
{
	PixelInputType output;
	output.tex3D_position = float3(0, 0, 0);
	output.world_position = float4(0, 0, 0, 0);
	output.screen_position = float4(0, 0, 0, 0);
	output.ray_direction = float4(0, 0, 0, 0);
	
	

	output.idx = input.instId % 2; //correct projection is viewProjection[idx]
	//output.rtvId = idx; //VPRT only

	return output;

	output.tex3D_position = input.tex3D_position;
	float4 model_position = mul(output.tex3D_position, textureToModel);
	output.world_position = mul(model_position, modelToWorld);
	output.screen_position = mul(output.world_position, viewProjection[output.idx]);
	//float4 worldPos = (min16float3)pos;
	//pos = mul(pos, viewProjection[idx]);
	//float4 screenPos = (min16float4)pos;



	return output;
}