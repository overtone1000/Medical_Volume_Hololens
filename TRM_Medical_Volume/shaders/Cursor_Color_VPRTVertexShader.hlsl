// A constant buffer that stores the model transform.
cbuffer HUD_Constant_Buffer : register(b0)
{
	float3 head_position;
	float packing1;

	float3 gaze_direction;
	float packing2;

	float3 head_up_direction;
	float packing3;

	float pos_lerp;
	float col_lerp;
	float distance;
	float alpha;
};

// A constant buffer that stores each set of view and projection matrices in column-major format.
// A constant buffer that stores each set of view and projection matrices in column-major format.
cbuffer ViewProjectionConstantBuffer : register(b1)
{
	float4   cameraPositions[2];
	float4   lightPosition;
	float4x4 viewProjection[2];
};

// Per-vertex data used as input to the vertex shader.
struct VertexShaderInput
{
	float2 pos_1     : POSITION0;
	float2 pos_2     : POSITION1;
	float4 color_1   : COLOR0;
	float4 color_2   : COLOR1;
	uint        instId  : SV_InstanceID;
};

// Per-vertex data passed to the geometry shader.
// Note that the render target array index is set here in the vertex shader.

struct VertexShaderOutput
{
	float4 pos     : SV_POSITION;
	float4 color   : COLOR0;
	uint        rtvId   : SV_RenderTargetArrayIndex; // SV_InstanceID % 2
};

// Simple shader to do vertex processing on the GPU.
VertexShaderOutput main(VertexShaderInput input)
{
	VertexShaderOutput output;

	// Note which view this vertex has been sent to. Used for matrix lookup.
	// Taking the modulo of the instance ID allows geometry instancing to be used
	// along with stereo instanced drawing; in that case, two copies of each 
	// instance would be drawn, one for left and one for right.
	int idx = input.instId % 2;
	output.rtvId = idx;

	output.pos.xyz = head_position + normalize(gaze_direction)*distance;
	output.pos.w = 1.0f;

	float2 inputposition = lerp(input.pos_1, input.pos_2, pos_lerp);
	output.pos.xyz += inputposition.y*normalize(head_up_direction);
	output.pos.xyz += inputposition.x*normalize(cross(head_up_direction, gaze_direction));
	output.pos.w = 1.0f;

	output.pos = mul(output.pos, viewProjection[idx]);
	output.pos.z = 0.0; //Force it to render

	output.color = lerp(input.color_1, input.color_2, col_lerp);
	output.color[3] *= alpha;

	return output;
}
