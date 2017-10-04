// Per-vertex data from the vertex shader.
struct GeometryShaderInput
{
	float4 pos     : SV_POSITION;
	float4 color   : COLOR0;
	uint        rtvId   : TEXCOORD0; // SV_InstanceID % 2
};

// Per-vertex data passed to the rasterizer.
struct GeometryShaderOutput
{
	float4 pos     : SV_POSITION;
	float4 color   : COLOR0;
	uint        rtvId  : SV_RenderTargetArrayIndex; // SV_InstanceID % 2
};

// This geometry shader is a pass-through that leaves the geometry unmodified 
// and sets the render target array index.
[maxvertexcount(3)]
void main(triangle GeometryShaderInput input[3], inout TriangleStream<GeometryShaderOutput> outStream)
{
    GeometryShaderOutput output;
    [unroll(3)]
    for (int i = 0; i < 3; ++i)
    {
        output.pos   = input[i].pos;
        output.color = input[i].color;
        output.rtvId = input[i].rtvId;
        outStream.Append(output);
    }
}
