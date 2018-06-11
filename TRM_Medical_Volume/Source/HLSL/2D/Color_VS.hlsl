// A constant buffer that stores the model transform.
cbuffer Projection : register(b0)
{
	float4x4 image_to_window;
	float4x4 image_to_viewport;
	float4x4 window_to_image;
	float4x4 viewport_to_image;
};

// Per-vertex data used as input to the vertex shader.
struct VertexShaderInput
{
	float4 pos     : POSITION;
	float4 color   : COLOR0;
	uint        instId  : SV_InstanceID;
};

// Per-vertex data passed to the geometry shader.
// Note that the render target array index is set here in the vertex shader.

struct VertexShaderOutput
{
	float4 pos     : SV_POSITION;
	float4 color   : COLOR0;
	uint        rtvId   : TEXCOORD0; // SV_InstanceID % 2
};

// Simple shader to do vertex processing on the GPU.
VertexShaderOutput main(VertexShaderInput input)
{
	VertexShaderOutput output;
	float4 pos = input.pos;
	pos.w = 1.0f;
	//pos.z = 0.5f;

	// Note which view this vertex has been sent to. Used for matrix lookup.
	// Taking the modulo of the instance ID allows geometry instancing to be used
	// along with stereo instanced drawing; in that case, two copies of each 
	// instance would be drawn, one for left and one for right.
	int idx = input.instId % 2;

	// Transform the vertex position into world space.
	pos = mul(pos, image_to_viewport);

	output.pos = pos;

	output.color = input.color;

	// Set the render target array index.
	output.rtvId = idx;

	return output;
}
