Texture2D shaderTexture : register(t0);
SamplerState SampleType : register(s0);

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

struct PixelInputType
{
	float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
};

float4 main(PixelInputType input) : SV_TARGET
{
	//float color = shaderTexture.Sample(SampleType, input.tex);
	//color = 1.0; //This works...
	//float4 textureColor = float4(color, color, color, 1.0f);

	float3 color = shaderTexture.Sample(SampleType, input.tex);
	float4 textureColor = float4(color, 1.0f);
	return textureColor;
}