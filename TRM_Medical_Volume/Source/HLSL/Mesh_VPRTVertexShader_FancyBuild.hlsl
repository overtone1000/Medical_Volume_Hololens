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

cbuffer TimeBuffer : register(b4)
{
	uint current_millis;
	uint timeconstant1;
	uint timeconstant2;
	uint timeconstant3;
};

cbuffer Positions : register(b5)
{
	float4 modelcenter;
};

// Per-vertex data used as input to the vertex shader.
struct VertexShaderInput
{
	float3 pos     : POSITION;
	float3 norm : NORMAL0;
	float3 cube_center_pos  : TEXCOORD0;
	uint creationtime  : TEXCOORD1;
	uint        instId  : SV_InstanceID;
};

// Per-vertex data passed to the geometry shader.
// Note that the render target array index is set here in the vertex shader.

struct VertexShaderOutput
{
	float4 screenPos   : SV_POSITION;
	float3 worldPos    : POSITION0;
	float3 worldNorm   : NORMAL0;
	float fade_progress : TEXCOORD1;
	uint        idx         : TEXCOORD0;
	uint        rtvId      : SV_RenderTargetArrayIndex;  // SV_InstanceID % 2
};

// Simple shader to do vertex processing on the GPU.
VertexShaderOutput main(VertexShaderInput input)
{
	VertexShaderOutput output;

	//output.fade_progress = (float)(current_millis - input.creationtime) / (float)(timeconstants[0]);
	float cm = (float)(current_millis - input.creationtime);
	float d = (float)(timeconstant1);
	output.fade_progress = cm / d;
	//output.fade_progress = cm / 10000.0;
	output.fade_progress = clamp(output.fade_progress, 0.0, 1.0);

	float4 pos = float4(input.pos, 1.0f);

	float4 cube_center4 = float4(input.cube_center_pos, 1.0f);
	float4 model_center4 = float4(modelcenter.xyz, 1.0f);

	float distance = 0.2;

	float4 pos_delta = normalize(cube_center4 - model_center4);
	float theta = atan2(pos_delta[0], pos_delta[1]);
	theta += 4*3.14*(1.0 - output.fade_progress);

	float2 xycomp = float2(pos_delta[0], pos_delta[1]);
	float len = length(xycomp);
	pos_delta[0] = sin(theta)*len;
	pos_delta[1] = cos(theta)*len;
	
	pos_delta = mul(distance*(1.0 - output.fade_progress), pos_delta);
	pos = pos + pos_delta;

	// Note which view this vertex has been sent to. Used for matrix lookup.
	// Taking the modulo of the instance ID allows geometry instancing to be used
	// along with stereo instanced drawing; in that case, two copies of each
	// instance would be drawn, one for left and one for right.
	int idx = input.instId % 2;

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
