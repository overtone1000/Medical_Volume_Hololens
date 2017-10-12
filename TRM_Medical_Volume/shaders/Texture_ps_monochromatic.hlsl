Texture3D shaderTexture;
SamplerState SampleType;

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

cbuffer ImageConstants : register(b2)
{
	float WindowCenter;
	float WindowWidth;
	float isosurface_value;
	uint maxmin_level_count;
	float min_value;
	float max_value;
	float padding[2];
};

cbuffer Overlay : register(b3)
{
	float4 OverlayColor;
	float OverlayThreshold;
	bool OverlayEnabled;
}

struct PixelInputType
{
	float4 position : SV_POSITION;
	float3 tex : TEXCOORD0;
};

float4 main(PixelInputType input) : SV_TARGET
{
	float HU = shaderTexture.Sample(SampleType, input.tex);

	float intensity = (HU - WindowCenter) / WindowWidth + 0.5;

	float4 textureColor;
	// Sample the pixel color from the texture using the sampler at this texture coordinate location.
	textureColor[0] = intensity;
	textureColor[1] = intensity;
	textureColor[2] = intensity;
	
	[branch]if (OverlayEnabled)
	{
		[branch]if (HU>=OverlayThreshold)
		{
			//textureColor = mul(intensity, OverlayColor); //Shades it. This is nice but not good for setting the threshold.
			textureColor = OverlayColor;
		}
	}

	textureColor[3] = 1.0F;

	return textureColor;
}