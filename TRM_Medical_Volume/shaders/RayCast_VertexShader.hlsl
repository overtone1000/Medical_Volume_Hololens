#pragma pack_matrix( row_major ) //this is default, right?

// A constant buffer that stores per-mesh data.
cbuffer ModelConstantBuffer : register(b0)
{
	float4x4 modelToWorld; //Translates from model space to world space, accounting for rotation and translation
	float4x4 normalToWorld; //Translates from model space to world space, accounting for rotation only
	float4x4 textureToModel;
	float4x4 modelToTexture;
};

// A constant buffer that stores each set of view and projection matrices in column-major format.
cbuffer ViewProjectionConstantBuffer : register(b1)
{
	float4   cameraPositions[2];
	float4   lightPosition;
	float4x4 viewProjection[2];
};

// Structs
struct VertexInputType
{
	float4 position : POSITION;
};

struct PixelInputType
{
	float4 sv_position : SV_POSITION;
	float4 ray_direction : TEXTURE0;
};


// Main
PixelInputType main(VertexInputType input)
{
	PixelInputType output;

	// Calculate the position of the vertex against the world, view, and projection matrices.

	output.sv_position = input.position;

	//For this ray tracer, the sv_position is left unchanged to draw to the entire image surface.
	//The position is transformed using the inverses and in the opposite order since it is being transformed
	//from image space to real space.

	/*
	output.normal = normalize(input.normal); //normalize this so that in depth testing, just use the resulting solution from the ray tracer for the depth.
	output.normal = mul(output.normal, (float3x3)projectionMatrix);
	output.normal = mul(output.normal, (float3x3)viewMatrix);
	output.normal = mul(output.normal, (float3x3)worldMatrix);
	output.normal = output.normal;

	output.position = input.position;
	output.position.z = 0;
	output.position = mul(output.position, projectionMatrix);
	output.position = mul(output.position, viewMatrix);
	output.position = mul(output.position, worldMatrix);

	output.color = input.color;
	*/

	return output;
}