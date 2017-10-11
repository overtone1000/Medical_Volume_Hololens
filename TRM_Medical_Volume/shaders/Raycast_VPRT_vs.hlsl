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
    float3 tex3D_position : POSITION;
	uint slice_orientation : TEXCOORD1;
	uint   instId  : SV_InstanceID;
};

struct PixelInputType
{
	uint slice_orientation : TEXCOORD0;
	float3 tex3D_position : TEXCOORD1;
	float4 model_position : TEXCOORD2;
	float4 world_position : TEXCOORD3;
	float4 screen_position : SV_POSITION;
	float4 clip_position : TEXCOORD4;
	float3 tex3D_ray_direction : NORMAL0;
	float3 model_ray_direction : NORMAL1;
	uint   idx         : TEXCOORD5;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};


// Main
PixelInputType main(VertexInputType input)
{
	PixelInputType output;

	output.idx = input.instId % 2; //correct projection is viewProjection[idx]
	output.rtvId = output.idx; //VPRT only

	//Pass slice_orientation through
	output.slice_orientation = input.slice_orientation;

	//Pass texture position through
	output.tex3D_position = input.tex3D_position;

	//Calculate model space position
	output.model_position = float4(output.tex3D_position, 1.0);
	output.model_position = mul(output.model_position, textureToModel);

	//Calculate world space position
	output.world_position = mul(output.model_position, modelToWorld);

	//Calculate screen position
	output.screen_position = mul(output.world_position, viewProjection[output.idx]);
	output.clip_position = output.screen_position;

	float4 camera_position_worldspace = cameraPositions[output.idx];
	camera_position_worldspace[3] = 1.0;
	float4 camera_position_modelspace = mul(camera_position_worldspace, worldToModel);
	float4 camera_position_texturespace = mul(camera_position_modelspace, modelToTexture);

	output.tex3D_ray_direction = normalize(output.tex3D_position - (float3)camera_position_texturespace);
	output.model_ray_direction = normalize(output.model_position - (float3)camera_position_modelspace);

    return output;
}