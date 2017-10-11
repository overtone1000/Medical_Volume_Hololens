// Per-vertex data from the vertex shader.
struct GeometryShaderInput
{
	uint slice_orientation : TEXCOORD0;
	float3 tex3D_position : TEXCOORD1;
	float4 model_position : TEXCOORD2;
	float4 world_position : TEXCOORD3;
	float4 screen_position : SV_POSITION;
	float4 clip_position : TEXCOORD4;
	float3 tex3D_ray_direction : NORMAL0;
	float3 model_ray_direction : NORMAL1;
	//uint   idx         : TEXCOORD3;
	uint   rtvId      : TEXCOORD5;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};

// Per-vertex data passed to the rasterizer.
struct GeometryShaderOutput
{
	uint slice_orientation : TEXCOORD0;
	float3 tex3D_position : TEXCOORD1;
	float4 model_position : TEXCOORD2;
	float4 world_position : TEXCOORD3;
	float4 screen_position : SV_POSITION;
	float4 clip_position : TEXCOORD4;
	float3 tex3D_ray_direction : NORMAL0;
	float3 model_ray_direction : NORMAL1;
	//uint   idx         : TEXCOORD3;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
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
		output.slice_orientation = input[i].slice_orientation;
		output.tex3D_position = input[i].tex3D_position;
		output.model_position = input[i].model_position;
		output.world_position = input[i].world_position;
		output.screen_position = input[i].screen_position;
		output.clip_position = input[i].clip_position;
		output.tex3D_ray_direction = input[i].tex3D_ray_direction;
		output.model_ray_direction = input[i].model_ray_direction;
		//output.idx = input[i].idx;
		output.rtvId = input[i].rtvId;
		outStream.Append(output);
	}
}
