Texture2D shaderTexture : register(t0);
SamplerState SampleType;

struct PixelShaderInput
{
    float4 pos   : SV_POSITION;
    float2 tex : TEXCOORD0;
};


float4 main(PixelShaderInput input) : SV_TARGET
{
	float4 retval = shaderTexture.Sample(SampleType, input.tex);
	retval.w = 1.0f;
	return retval;
}
