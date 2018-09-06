cbuffer Color : register(b0)
{
	float4 color;
};

struct PixelShaderInput
{
    float4 pos   : SV_POSITION;
};

// The pixel shader passes through the color data. The color data from 
// is interpolated and assigned to a pixel at the rasterization step.
float4 main(PixelShaderInput input) : SV_TARGET
{
	return float4(1,0,0,1);
    //return color;
}
