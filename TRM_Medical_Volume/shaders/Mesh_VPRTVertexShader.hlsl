// A constant buffer that stores the model transform.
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

// Per-vertex data used as input to the vertex shader.
struct VertexShaderInput
{
	float3 pos     : POSITION;
	float3 norm : NORMAL0;
	//float4 color   : COLOR0;
	uint        instId  : SV_InstanceID;
};

// Per-vertex data passed to the geometry shader.
// Note that the render target array index is set here in the vertex shader.

struct VertexShaderOutput
{
	float4 screenPos   : SV_POSITION;
	float3 worldPos    : POSITION0;
	float3 worldNorm   : NORMAL0;
	//float3 color       : COLOR0;
	uint        idx         : TEXCOORD0;
	uint        rtvId      : SV_RenderTargetArrayIndex;  // SV_InstanceID % 2
};

// Simple shader to do vertex processing on the GPU.
VertexShaderOutput main(VertexShaderInput input)
{
	VertexShaderOutput output;
	float4 pos = float4(input.pos, 1.0f);

	// Note which view this vertex has been sent to. Used for matrix lookup.
	// Taking the modulo of the instance ID allows geometry instancing to be used
	// along with stereo instanced drawing; in that case, two copies of each
	// instance would be drawn, one for left and one for right.
	int idx = input.instId % 2; //correct projection is viewProjection[idx]

	// Transform the vertex position into world space.
	pos = mul(pos, modelToWorld);

	// Store the world position.
	output.worldPos = (min16float3)pos;

	// Correct for perspective and project the vertex position onto the screen.
	pos = mul(pos, viewProjection[idx]);
	output.screenPos = (min16float4)pos;

	// Pass a color.
	//output.color = input.color;

	// Set the instance ID. The pass-through geometry shader will set the
	// render target array index to whatever value is set here.
	output.rtvId = idx;
	output.idx = idx;

	// Compute the normal.
	min16float4 normalVector = min16float4(input.norm, min16float(0.f));
	output.worldNorm = normalize((min16float3)mul(normalVector, modelToWorld_normal));

	return output;
}
