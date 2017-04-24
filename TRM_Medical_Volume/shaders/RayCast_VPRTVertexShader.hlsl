// A constant buffer that stores per-mesh data.
cbuffer ModelConstantBuffer : register(b0)
{
	float4x4 modelToWorld; //Translates from model space to world space, accounting for rotation and translation
	float4x4 normalToWorld; //Translates from model space to world space, accounting for rotation only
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
	matrix textureToModel;
	matrix modelToTexture;
	uint4 modeldimensions;
};

// Structs
struct VertexInputType
{
    float3 tex3D_position : POSITION;
	uint   instId  : SV_InstanceID;
};

struct PixelInputType
{
	float3 tex3D_position : TEXCOORD0;
	float4 world_position : TEXCOORD1;
	float4 screen_position : SV_POSITION;
	float3 ray_direction : NORMAL0;
	uint   idx         : TEXCOORD2;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};


// Main
PixelInputType main(VertexInputType input)
{
    PixelInputType output;

	output.idx = input.instId % 2; //correct projection is viewProjection[idx]
	output.rtvId = output.idx; //VPRT only
	
	//Pass texture position through
	output.tex3D_position = input.tex3D_position;
	
	//Calculate model space position
	float4 model_position = float4(output.tex3D_position,1.0);
	model_position= mul(model_position, textureToModel);
	
	//Calculate world space position
	output.world_position = mul(model_position, modelToWorld);

	//Calculate screen position
	output.screen_position= mul(output.world_position, viewProjection[output.idx]);
	     
    return output;
}