// A constant buffer that stores per-mesh data.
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

cbuffer ColorBuffer : register(b3)
{
	float4 meshcolor;
};

// Per-pixel data.
struct PixelShaderInput
{
	float4 screenPos   : SV_POSITION;
	float3 worldPos    : POSITION0;
	float3 worldNorm   : NORMAL0;
	//float3 color       : COLOR0;
	float fade_progress : TEXCOORD1;
	uint        idx         : SV_RenderTargetArrayIndex;
};

// The pixel shader applies simplified Blinn-Phong BRDF lighting.
float4 main(PixelShaderInput input) : SV_TARGET
{	
	float3 lightDiffuseColorValue = float3(1.f, 1.f, 1.f);
	float3 objectBaseColorValue = meshcolor;

	// N is the surface normal, which points directly away from the surface.
	float3 N = normalize(input.worldNorm);

	// L is the light incident vector, which is a normal that points from the surface to the light.
	float3 lightIncidentVectorNotNormalized = float3(lightPosition.xyz - input.worldPos);
	float  distanceFromSurfaceToLight = length(lightIncidentVectorNotNormalized);
	float  oneOverDistanceFromSurfaceToLight = float(1.f) / distanceFromSurfaceToLight;
	float3 L = normalize(lightIncidentVectorNotNormalized);

	// V is the camera incident vector, which is a normal that points from the surface to the camera.
	float3 V = normalize(float3(cameraPositions[input.idx].xyz - input.worldPos));

	// H is a normalized vector that is halfway between L and V.
	float3 H = normalize(L + V);

	// We take the dot products of N with L and H.
	float nDotL = dot(N, L);
	float nDotH = dot(N, H);

	// The dot products should be clamped to 0 as a lower bound.
	float clampedNDotL = max(float(0.f), nDotL);
	float clampedNDotH = max(float(0.f), nDotH);

	// We can then use dot(N, L) to determine the diffuse lighting contribution.
	float3 diffuseColor = lightDiffuseColorValue * objectBaseColorValue * clampedNDotL;

	// The specular contribution is based on dot(N, H).
	const float  specularExponent = float(4.f);
	const float3 specularColorValue = float3(1.f, 1.f, 0.9f);
	const float3 specularColor = specularColorValue * pow(clampedNDotH, specularExponent) * oneOverDistanceFromSurfaceToLight;

	// Now, we can sum the ambient, diffuse, and specular contributions to determine the lighting value for the pixel.
	const float3 surfaceLitColor = objectBaseColorValue * float(0.2f) + diffuseColor * float(0.6f) + specularColor * float(0.2f);

	// In this example, new surfaces are treated differently by highlighting them in a different
	// color. This allows you to observe changes in the spatial map that are due to new meshes,
	// as opposed to mesh updates.
	
	//const float3 oneMinusColorFadeFactor = float3(1.f, 1.f, 1.f) - (float3)colorFadeFactor;
	//const float3 fadedColor = (surfaceLitColor * oneMinusColorFadeFactor) + (float3(0.75f, 0.1f, 0.1f) * (float3)colorFadeFactor);

	return float4(surfaceLitColor, meshcolor[3]*input.fade_progress);
	//return float4(input.fade_progress, input.fade_progress, 1.0, 1.0);
}
