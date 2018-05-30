// Per-pixel color data passed through the pixel shader.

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

struct PixelShaderInput
{
    float4 pos   : SV_POSITION;
    float3 color : COLOR0;
};

// The pixel shader passes through the color data. The color data from 
// is interpolated and assigned to a pixel at the rasterization step.
float4 main(PixelShaderInput input) : SV_TARGET
{
    return float4(input.color, 1.0f);
}
