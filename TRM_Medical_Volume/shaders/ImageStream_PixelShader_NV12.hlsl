Texture2D shaderTexture_luma : register(t0);
Texture2D shaderTexture_chroma : register(t1);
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

float3 YUVToRGB(float3 YUV)
{
	float C = (YUV.r * 256) - 16;
	float D = (YUV.g * 256) - 128;
	float E = (YUV.b * 256) - 128;

	//float C = YUV.x - 16;
	//float D = YUV.y - 128;
	//float E = YUV.z - 128;

	float R = clamp((298 * C + 409 * E + 128) / 256, 0, 256);
	float G = clamp((298 * C - 100 * D - 208 * E + 128) / 256, 0, 256);
	float B = clamp((298 * C + 516 * D + 128) / 256, 0, 256);

	return float3(R / 256, G / 256, B / 256);
}

float4 main(PixelInputType input) : SV_TARGET
{
	float Y = shaderTexture_luma.Sample(SampleType, input.tex).x;
	float2 UV = shaderTexture_chroma.Sample(SampleType, input.tex).xy;
	float3 YUV = float3(Y, UV);
	
	//return float4(Y, Y, Y, 1.0f); //looks great!
	//Y = 1.0; //this didn't seem to change much.
	float3 RGB=YUVToRGB(YUV);
	return float4(RGB, 1.0f);
}