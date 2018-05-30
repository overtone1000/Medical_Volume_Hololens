Texture3D shaderTexture : register(t0);
SamplerState SampleType : register(s0);

//Provides the address information to access the two StructuredBuffers below for a given level
struct address
{
	uint volume_minmax_start; //The starting index of this level in the volume_minmax StructuredBuffer
	uint skips_start; //The starting index of this level in the skips StructuredBuffer
	uint3 counts; //Number of cubes along each axis
	uint slice_pitch; //Number of cubes per slice (for quicker indexing)
	uint2 padding;
};
//This buffer contains the means to address the desired portions of the volume_minmax and skips buffers
StructuredBuffer<address> addresses : register(t1);

struct minmax
{
	float min;
	float max;
	float2 padding;
};
//This buffer contains the minimum and maximum texture values for a given cube in a given level
StructuredBuffer<minmax> volume_minmax : register(t2);
//This buffer contains the information needed to convert from the cube space of a given level to the cube space of the level below
//Each level starts at address.skips_start and contains:
//(0 to x_count) uint values that will range from 0 to the x_count of the level below
//(0 to y_count) uint values that will range from 0 to the y_count of the level below
//(0 to z_count) uint values that will range from 0 to the z_count of the level below
//The 0 index of each of the above arrays will be zero, but this inefficient memory use will probably be worth avoiding the if statement required to handle returing 0
struct skip
{
	uint relative;
	uint absolute;
	uint2 padding;
};
StructuredBuffer<skip> skips : register(t3);

//General
static const float maxfloat = 3.402823466e+38F;
static const float minfloat = 1.1920929e-7;

//Small function constants
static const float onethird = 1.0f/3.0f;
static const float3 halfs_vector = float3(0.5f, 0.5f, 0.5f);

//Iteration parameters
static const float error_threshold = 0.01f;
static const float delta_threshold = 0.01f;
static const uint iterationlimit_isosurface = 10;
static const uint iterationlimit_volume = 10000;
static const uint interationlimit_basecube = 64; //heirarchical enumeration lowest level can contain no more than 4 x 4 x 4 cubes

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

cbuffer ColorBuffer : register(b3)
{
	float4 meshcolor;
};

cbuffer TransformsBuffer : register(b4)
{
	float4x4 textureToModel;
	float4x4 textureToModel_normal;
	float4x4 modelToTexture;
	float4x4 modelToTexture_normal;
	uint4 modeldimensions;
};

float3 texturespace_to_voxelspace(float3 tex)
{
	return tex*float3(modeldimensions.xyz) - halfs_vector;
}

float3 voxelspace_to_texturespace(uint3 voxel)
{
	return (float3(voxel)+halfs_vector) / float3(modeldimensions.xyz);
}

struct ps_out
{
	float4 color : SV_TARGET;
	float depth : SV_Depth;
};



struct PixelInputType
{
	uint slice_orientation : TEXCOORD0;
	float3 tex3D_position : TEXCOORD1;
	float4 model_position : TEXCOORD2;
	float4 world_position : TEXCOORD3;
	float4 screen_position : SV_POSITION;
	float4 clip_position : TEXCOORD4;
	float3 tex3D_ray_direction : NORMAL0;
	float3 model_ray_direction : NORMAL1;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};

// This provides the final color for a given point (the standard PixelShader code).
struct GetColorInputType
{
	float4 world_position;
	float3 world_ray_direction;
	float3 world_normal;
};
float4 getcolor(GetColorInputType input, float4 basecolor)
{
	float3 lightDiffuseColorValue = float3(1.f, 1.f, 1.f);
	float3 objectBaseColorValue = basecolor.xyz; //float4(1, 1, 1, 1);//

	// N is the surface normal, which points directly away from the surface.
	float3 N = normalize(input.world_normal);

	// L is the light incident vector, which is a normal that points from the surface to the light.
	float3 lightIncidentVectorNotNormalized = float3(lightPosition.xyz - input.world_position.xyz);
	float  distanceFromSurfaceToLight = length(lightIncidentVectorNotNormalized);
	float  oneOverDistanceFromSurfaceToLight = float(1.f) / distanceFromSurfaceToLight;
	float3 L = normalize(lightIncidentVectorNotNormalized);

	// V is the camera incident vector, which is a normal that points from the surface to the camera.
	float3 V = normalize(input.world_ray_direction);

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

	return float4(surfaceLitColor, basecolor[3]);
}

float3x3 inverse(float3x3 input, float det)
{
	//float det;
	//det=determinant(input);
	float3x3 result;

	//row1
	result._11 = ((input._22*input._33) - (input._32*input._23)) / det;
	result._12 = -((input._12*input._33) - (input._32*input._13)) / det;
	result._13 = ((input._12*input._23) - (input._22*input._13)) / det;

	//row2
	result._21 = -((input._21*input._33) - (input._31*input._23)) / det;
	result._22 = ((input._11*input._33) - (input._31*input._13)) / det;
	result._23 = -((input._11*input._23) - (input._21*input._13)) / det;

	//row3
	result._31 = ((input._21*input._32) - (input._31*input._22)) / det;
	result._32 = -((input._11*input._32) - (input._31*input._12)) / det;
	result._33 = ((input._11*input._22) - (input._21*input._12)) / det;

	return result;
}

//Plane intersection finding
struct ray_plane_solution
{
	float3 rayplanespace_position;
	float3 cartesianspace_position; //input.tex3D_position + input.ray_direction*next_intersections[intersected_dimension].position[0]
	bool exists;
};

ray_plane_solution ray_plane_intersection_analytical(uint slice_orientation, uint slice_index, float3 K_tex, float3 S_tex)
{
	//ray_plane_solution is not in a cartesian space; rayplane_solution.rayplanespace_position[0] is the lerp quantity starting at S_tex with a spatial derivative of K_tex
	//in other words, the position is S_tex + position[0]*K_tex

	float3 Kqu=float3(0,0,0);
	float3 Kqw = float3(0, 0, 0);
	float3 Sq = float3(0, 0, 0);

	//0s are the first indices so are the near borders of the intersectable planes
	//These are the last indices so are the far borders of the intersectable planes

	uint max_x = modeldimensions[0] - (uint)1;
	uint max_y = modeldimensions[1] - (uint)1;
	uint max_z = modeldimensions[2] - (uint)1;

	max_x = 1;
	max_y = 1;
	max_z = 1;

	ray_plane_solution result;

	if (slice_orientation == 0) { //Width. X-constant planes, Kqu is y, Kqw is z //used to be 2
		if (K_tex.x == 0) { result.exists = false; result.rayplanespace_position = float3(0, 0, 0); return result; }
		Sq = (voxelspace_to_texturespace(uint3(slice_index, 0, 0)));
		Kqu = (voxelspace_to_texturespace(uint3(slice_index, max_y, 0)));
		Kqw = (voxelspace_to_texturespace(uint3(slice_index, 0, max_z)));
	}
	if (slice_orientation == 1) { //Height. Y-constant planes, Kqu is x, Kqw is z //used to be 3
		if (K_tex.y == 0) { result.exists = false; result.rayplanespace_position = float3(0, 0, 0); return result; }
		Sq = (voxelspace_to_texturespace(uint3(0, slice_index, 0)));
		Kqu = (voxelspace_to_texturespace(uint3(max_x, slice_index, 0)));
		Kqw = (voxelspace_to_texturespace(uint3(0, slice_index, max_z)));
	}
	if (slice_orientation == 2) { //Depth. Z-constant planes, Kqu is x, Kqw is y //used to be 1
		if (K_tex.z == 0) { result.exists = false; result.rayplanespace_position = float3(0, 0, 0); return result; }
		Sq = (voxelspace_to_texturespace(uint3(0, 0, slice_index)));
		Kqu = (voxelspace_to_texturespace(uint3(max_x, 0, slice_index)));
		Kqw = (voxelspace_to_texturespace(uint3(0, max_y, slice_index)));
	}

	matrix <float, 3, 3> A = { -K_tex.x, Kqu.x - Sq.x, Kqw.x - Sq.x, // row 1
		-K_tex.y, Kqu.y - Sq.y, Kqw.y - Sq.y, // row 2
		-K_tex.z, Kqu.z - Sq.z, Kqw.z - Sq.z };

	matrix <float, 3, 1> B = { S_tex.x - Sq.x, S_tex.y - Sq.y, S_tex.z - Sq.z };

	float det = determinant(A);

	if (det != 0)
	{
		result.exists = true;
		result.rayplanespace_position = mul(inverse(A, det), B);
		result.cartesianspace_position = S_tex + K_tex*result.rayplanespace_position[0];
	}
	else
	{
		result.exists = false;
	}

	return result;
}

struct plane_intersections
{
	bool exists;
	ray_plane_solution solutions[2];
};

struct rasterization
{
	//Rasterization parameters
	uint3 rasterization_directions_int;
	uint3 rasterization_directions_cube;
	bool rasterizing_positive[3];
	plane_intersections rasterization_pi[3];
};

ray_plane_solution ray_plane_intersection_interpolation(uint slice_orientation, float along, rasterization rp)
{
	ray_plane_solution retval;
	plane_intersections pi = rp.rasterization_pi[slice_orientation];
	if (!pi.exists)
	{
		retval.exists = false;
		retval.rayplanespace_position = float3(0, 0, 0);
		retval.cartesianspace_position = float3(0, 0, 0);
		return retval;
	}
	retval.exists = true;
	retval.rayplanespace_position = lerp(pi.solutions[0].rayplanespace_position, pi.solutions[1].rayplanespace_position, along);
	retval.cartesianspace_position = lerp(pi.solutions[0].cartesianspace_position, pi.solutions[1].cartesianspace_position, along);
	return retval;
}

rasterization initialize_rasterization(PixelInputType input)
{
	rasterization retval;

	[unroll]for (uint i = 0; i < (uint)3; i++) //[unroll]
	{
		float3 thispositive = float3(0, 0, 0);
		thispositive[i] = 1.0f;
		//If the dot product is negative (i.e. rasterizing in negative direction), make bool flase.
		//dot(thispositive, input.ray_direction)
		if (input.tex3D_ray_direction[i] < 0.0f)
		{
			retval.rasterization_directions_int[i] = (uint)0; //Rasterizing negative. Don't add a voxel index.
			retval.rasterization_directions_cube[i] = (uint) (-1);
			retval.rasterizing_positive[i] = false;
		}
		else
		{
			retval.rasterization_directions_int[i] = (uint)1; //Rasterizing positive. Add a voxel index.
			retval.rasterization_directions_cube[i] = (uint)1;
			retval.rasterizing_positive[i] = true;
		}
	}

	//Fill plane intersections, which will be interpolated to find subsequent intersections
	[unroll]for (uint i2 = 0; i2 < (uint)3; i2++) //[unroll]
	{
		retval.rasterization_pi[i2].solutions[0] = ray_plane_intersection_analytical(i2, 0, input.tex3D_ray_direction, input.tex3D_position);
		retval.rasterization_pi[i2].solutions[1] = ray_plane_intersection_analytical(i2, modeldimensions[i2] - 1, input.tex3D_ray_direction, input.tex3D_position);
		retval.rasterization_pi[i2].exists = (retval.rasterization_pi[i2].solutions[0].exists && retval.rasterization_pi[i2].solutions[1].exists);
	}

	return retval;
}

//Point and value structure and finding function
struct opt_point
{
	bool above_isosurface_value;
	float3 texture_position;
	float texture_value;
};
opt_point GetOptPoint(float3 texture_position)
{
	opt_point retval;
	retval.texture_position = texture_position;
	retval.texture_value = shaderTexture.Sample(SampleType, texture_position).x;
	retval.above_isosurface_value = retval.texture_value > isosurface_value;
	return retval;
}

//Isosurface intersection finding
struct intersection_result
{
	bool valid;
	float3 texture_position;
	float3 world_position;
	float3 world_normal;
};
static const uint initialsectioncount_isosurface = 4;
intersection_result Isosurface_Intersection_Numerical(uint3 cube, opt_point near_init, opt_point far_init)
{
	intersection_result retval;

	opt_point near = near_init;
	opt_point far = far_init;
	opt_point mid;

	float along;
	float3 next_position;

	for (uint iter = 1; iter < initialsectioncount_isosurface; iter++) //Only iterate until iter=initialsectioncount_isosurface-1 to avoid recalculating far_init
	{
		along = float(iter) / float(initialsectioncount_isosurface);
		next_position = lerp(near_init.texture_position, far_init.texture_position, along);
		mid = GetOptPoint(next_position);
		if (mid.above_isosurface_value == near.above_isosurface_value)
		{
			//Haven't crossed threshold. Advance near a step and repeat.
			near = mid;
		}
		else
		{
			//Threshold crossed. Keep the current near, set the next far, and advance to optimization.
			far = mid;
			break;
		}
	}

	//If the above finishes without ever crossing a threshold, this will return with .valid=false.
	if (near.above_isosurface_value == far.above_isosurface_value)
	{
		retval.valid = false;
		return retval;
	}	

	retval.valid = true;
	
	float last_error=maxfloat;
	float this_error;
	
	for (uint iter2 = 0; iter2 < iterationlimit_isosurface; iter2++)
	{
		along = (isosurface_value - near.texture_value) / (far.texture_value - near.texture_value);

		next_position = lerp(near.texture_position, far.texture_position, along);
		//next_position = ((1.0f - along)*near.texture_position) + (along*far.texture_position); //I think lerp works okay...
		mid = GetOptPoint(next_position);

		//Close the bounded area
		if (far.above_isosurface_value == mid.above_isosurface_value)
		{
			far = mid;
		}
		else
		{
			near = mid;
		}

		//Exit iteration if thresholds reached
		this_error = abs(mid.texture_value - isosurface_value);
		if (this_error<error_threshold)
		{
			break;
		}
		else if (abs(last_error - this_error) < delta_threshold)
		{
			break;
		}
		last_error = this_error;
	}

	float3 texturenormal;

	//Sampling solution
	[unroll]for (int i = 0; i < 3; i++)
	{
		float3 d = float3(0, 0, 0);
		d[i] = 0.25/modeldimensions[i];
		texturenormal[i] = shaderTexture.Sample(SampleType, mid.texture_position + d).x - shaderTexture.Sample(SampleType, mid.texture_position - d).x;
	}
	texturenormal = normalize(texturenormal);

	//Analytical solution
	/*
	float3 cubespace_position = texturespace_to_voxelspace(mid.texture_position)-float3(cube);
	//This must not be right....
	//But feeding in the texture coordinates below doesn't seem right either. It was probably a missed mistake from previously using a 2x2x2 texture3D

	float3 cubenormal;
	
	//Initial testing shows the explicit solution for the normal is about as fast as the three samples required for numerical calculation of the normal. Just leave it explicit
	//float test1 = shaderTexture.Sample(SampleType, float3(0.5,0.6,0.7));
	//float test2 = shaderTexture.Sample(SampleType, float3(0.5, 0.7, 0.7));
	//float test3 = shaderTexture.Sample(SampleType, float3(0.5, 0.6, 0.6));
	//texturenormal = float3(test1, test2, test3);
	
	float A = shaderTexture.Load(int4(cube + uint3(0, 0, 0), 0)); //A=Ap, so declaring Ap is unnecessary.
	float Bp = shaderTexture.Load(int4(cube + uint3(1, 0, 0), 0));
	float Cp = shaderTexture.Load(int4(cube + uint3(0, 1, 0), 0));
	float Dp = shaderTexture.Load(int4(cube + uint3(1, 1, 0), 0));
	float Ep = shaderTexture.Load(int4(cube + uint3(0, 0, 1), 0));
	float Fp = shaderTexture.Load(int4(cube + uint3(1, 0, 1), 0));
	float Gp = shaderTexture.Load(int4(cube + uint3(0, 1, 1), 0));
	float Hp = shaderTexture.Load(int4(cube + uint3(1, 1, 1), 0));
	
	float pre0 = (A - Bp - Cp + Dp);
	float pre1= (-A + Bp + Cp - Dp + Ep - Fp - Gp + Hp);
	float pre2= (-A + Bp + Ep - Fp);
	float pre3= (-A + Cp + Ep - Gp);
	cubenormal.x = cubespace_position.y*(pre0 + cubespace_position.z*pre1) - (A - Bp) - cubespace_position.z*pre2;
	cubenormal.y = cubespace_position.x*(pre0 + cubespace_position.z*pre1) - (A - Cp) - cubespace_position.z*pre3;
	cubenormal.z = (-A + Ep) + cubespace_position.x*(-pre2) + cubespace_position.y*(-pre3) + cubespace_position.x*cubespace_position.y*pre1;

	//texturenormal = voxelspace_to_texturespace(texturenormal); //This probably isn't right because of the translation
	texturenormal = cubenormal/float3(modeldimensions.xyz);
	*/

	//Calculate the world normal
	float4 fix = float4(texturenormal, 1.0);//This fixes the previous problem
	fix = mul(fix, textureToModel_normal);
	fix = mul(fix, modelToWorld_normal);
	//Normal comes inverted. If the normal is pointing along the same direction is the view direction, invert it again.
	if (dot(texturenormal, far_init.texture_position - near_init.texture_position) > 0.0)
	{
		fix *=float4(-1.0f,-1.0f,-1.0f,1.0f);
	}
	retval.world_normal = normalize(fix).xyz;

	
	//DEBUGGING

	//All of these have the problem
	//mid.texture_position = lerp(near_init.texture_position, far_init.texture_position, 0.5);
	//mid.texture_position = far_init.texture_position;

	//This WORKS just like using input.world_position, because this is what the value is, which validates the transforms.
	//mid.texture_position = near_init.texture_position;
	//There MUST be some problem with the far_init that's fed in. 
	//However, the resulting texture_position is confirmed correct visually!
	
	//Store the texture position, mostly for debugging
	retval.texture_position = mid.texture_position;

	//Calculate the world position
	fix = float4(mid.texture_position, 1.0);
	fix = mul(fix, textureToModel);
	fix = mul(fix, modelToWorld);
	retval.world_position = float3(fix.xyz);

	//For testing
	//This looks good.
	//retval.world_normal = mid.texture_position;
	//This looks great!
	//retval.world_normal = cubespace_position;

	//retval.world_normal = cubenormal; //This looks okay
	//retval.world_normal = texturenormal; //This looks really good

	return retval;
}

bool validcube(uint3 cube)
{
	for (int n = 0; n < 3; n++)
	{
		if (cube[n] < 0)
		{
			return false;
		}
		if (cube[n] > (modeldimensions[n] - uint(2))) //there are modeldimensions[n]-2 cubes along the n-th dimension
		{
			return false;
		}
	}
	return true;
}

struct level_status
{
	bool outside_parent;
	uint level;
	uint3 mmcube;
	uint last_intersected_dimension;
	ray_plane_solution last_intersection;
	uint next_intersected_dimension;
	ray_plane_solution next_intersections[3];
	uint3 daughter_exit_indices;
};

struct basecube_status
{
	bool outside_parent;
	uint3 cube;
	ray_plane_solution last_intersection;
	ray_plane_solution next_intersections[3];
	uint next_intersected_dimension;
};

//This is loop safe.
struct flankingskips
{
	skip low;
	skip high;
};
flankingskips get_flanking_skips(uint level, uint dimension, uint index)
{
	flankingskips retval;

	address a = addresses[level];
	uint skips_index = a.skips_start;
	switch (dimension)
	{
	case 0: skips_index += index; break;
	case 1: skips_index += index + a.counts[0] + 1; break;
	case 2: skips_index += index + a.counts[0] + 1 + a.counts[1] + 1; break;
	default: skips_index = 0; break;
	} 
	retval.low=skips[skips_index];
	retval.high = skips[skips_index + 1];
	return retval;
}

skip get_far_skip(level_status l, uint dimension, rasterization rp)
{
	address a = addresses[l.level];
	uint skips_index = a.skips_start;
	switch (dimension)
	{
		case 0: skips_index += l.mmcube[0] + rp.rasterization_directions_int[0]; break;
		case 1: skips_index += l.mmcube[1] + rp.rasterization_directions_int[1] + a.counts[0] + 1; break;
		case 2: skips_index += l.mmcube[2] + rp.rasterization_directions_int[2] + a.counts[0] + 1 + a.counts[1] + 1; break;
		default: skips_index = 0; break;
	}
	return skips[skips_index];
}

//This is loop safe
//Advance to the next intersected mmcube within the level if still in the parent mmcube. If not, return false.
level_status advance_within_level(level_status parent, level_status s, rasterization rp)
{
	uint index;
	uint askip;
	float along;
	
	[unroll]for (uint n = 0; n < (uint)3; n++)
	{
		if (n == s.next_intersected_dimension)
		{
			if (rp.rasterizing_positive[n])
			{
				s.mmcube[n]++;
				if (s.mmcube[n] >= parent.daughter_exit_indices[n]) { //This probably needs to be >= since to skips.high.relative equals the first invalid cube index
					s.outside_parent = true;
					return s;
				}
			}
			else
			{
				if (s.mmcube[n] == 0)
				{
					s.outside_parent = true;
					return s;
				}
				else
				{
					s.mmcube[n]--;
					if (s.mmcube[n] < parent.daughter_exit_indices[n]) { //This probably needs to be < since to skips.low.relative equals at the first valid cube index
						s.outside_parent = true;
						return s;
					}
				}
			}

			s.last_intersection = s.next_intersections[s.next_intersected_dimension];
			s.last_intersected_dimension = s.next_intersected_dimension;

			askip = get_far_skip(s, n, rp).absolute;
			along = (float)(askip) / (float)(modeldimensions[n] - 1);
			s.next_intersections[n] = ray_plane_intersection_interpolation(n, along, rp);
			break;
		}
	}
	
	float min_len = maxfloat;
	[unroll]for (uint n = 0; n < (uint)3; n++) //[unroll]
	{
		skip thisskip = get_far_skip(s, n, rp);
		s.daughter_exit_indices[n] = thisskip.relative;

		if (s.next_intersections[n].exists)
		{
			if (s.next_intersections[n].rayplanespace_position[0] > 0 && s.next_intersections[n].rayplanespace_position[0] < min_len)
			{
				min_len = s.next_intersections[n].rayplanespace_position[0];
				s.next_intersected_dimension = n;
				uint3 daughter_exit_indices;
			}
		}
	}	

	return s;
}

//This is loop safe
//Find base level cube from intersection
uint3 cube_from_intersection(uint intersection_orientation, float3 tex3D_intersection, bool rasterizing_positive[3])
{
	//This returns the voxel space coordinates of the top left corner of a cube in the 3D texture
	float3 vox_intersection = texturespace_to_voxelspace(tex3D_intersection);
	uint3 retval;
	[unroll]for (uint n = 0; n < uint(3); n++) //[unroll]
	{
		if (n == intersection_orientation)
		{
			retval[n] = uint(round(vox_intersection[n]));
			if (!(rasterizing_positive[n]))
			{
				retval[n] -= uint(1);
			}
		}
		else
		{
			retval[n] = uint(floor(vox_intersection[n]));
		}
	}
	return retval;
}

//This is loop safe
basecube_status initialize_basecube(level_status parent, rasterization rp)
{
	/*
	bool outside_parent;
	uint3 cube;
	ray_plane_solution last_intersection;
	ray_plane_solution next_intersections[3];
	uint next_intersected_dimension;
	*/
	basecube_status retval;
	retval.cube = cube_from_intersection(parent.last_intersected_dimension, parent.last_intersection.cartesianspace_position, rp.rasterizing_positive);
	
	retval.last_intersection = parent.last_intersection;
	//retval.next_intersections[0] = retval.last_intersection;
	//retval.next_intersections[1] = retval.last_intersection;
	//retval.next_intersections[2] = retval.last_intersection;
	retval.outside_parent = false;
	float min_len = maxfloat; //max float
	retval.next_intersected_dimension = 3;
	[unroll]for (uint i = 0; i < (uint)3; i++) //[unroll]
	{
		float along = (float)(retval.cube[i] + rp.rasterization_directions_int[i]) / (float)(modeldimensions[i] - 1);
		retval.next_intersections[i] = ray_plane_intersection_interpolation(i, along, rp);

		if (retval.next_intersections[i].exists)
		{
			if (retval.next_intersections[i].rayplanespace_position[0] > 0 && retval.next_intersections[i].rayplanespace_position[0] < min_len)
			{
				min_len = retval.next_intersections[i].rayplanespace_position[0];
				retval.next_intersected_dimension = i;
			}
		}
	}

	return retval;
}

//This is loop safe. Have to keep loops unrolled.
basecube_status advance_basecube(level_status parent, basecube_status bc, rasterization rp)
{
	basecube_status retval=bc;

	//This fixes this function. Must be something called in the loop below.
	/*
	retval = bc;
	return retval;
	*/

	[unroll]for (uint int_dim = 0; int_dim < uint(3); int_dim++) //[unroll]
	{
		if (int_dim == retval.next_intersected_dimension)
		{
			if (rp.rasterizing_positive[int_dim])
			{
				retval.cube[int_dim]++;
				//Daughter_exit_indices relative and absolute are identical for the base level HE tree, so this should be fine.
				if (retval.cube[int_dim] >= parent.daughter_exit_indices[int_dim]) { //This probably needs to be >= since to skips.high.relative equals the first invalid cube index
					retval.outside_parent = true;
					return retval;
				}
			}
			else
			{
				//Handles zero case to avoid problems with --. Using a signed integer type would be a better way to do this...
				if (retval.cube[int_dim] == uint(0))
				{
					retval.outside_parent = true;
					return retval;
				}
				else
				{
					retval.cube[int_dim]--;
					//Daughter_exit_indices relative and absolute are identical for the base level HE tree, so this should be fine.
					if (retval.cube[int_dim] < parent.daughter_exit_indices[int_dim]) { //This probably needs to be < since to skips.low.relative equals at the first valid cube index
						retval.outside_parent = true;
						return retval;
					}
				}
			}


			retval.last_intersection = retval.next_intersections[int_dim];

			float along = (float)(retval.cube[int_dim] + rp.rasterization_directions_int[int_dim]) / (float)(modeldimensions[int_dim] - 1);
			retval.next_intersections[int_dim] = ray_plane_intersection_interpolation(int_dim, along, rp);

			float min_len = maxfloat; //max float
			retval.next_intersected_dimension = 3;
			[unroll]for (uint i = 0; i < (uint)3; i++) //[unroll]
			{
				if (retval.next_intersections[i].exists)
				{
					if (retval.next_intersections[i].rayplanespace_position[0] > 0 && retval.next_intersections[i].rayplanespace_position[0] < min_len)
					{
						min_len = retval.next_intersections[i].rayplanespace_position[0];
						retval.next_intersected_dimension = i;
					}
				}
			}
			break;
		}
	}
	retval.outside_parent = false;
	return retval;
}

//This is loop safe
//Initialize the next_intersections of a level
level_status initialize_level(level_status s, rasterization rp)
{
	float min_len = maxfloat;
	[unroll]for (uint n = 0; n < (uint)3; n++) //[unroll]
	{
		skip thisskip = get_far_skip(s,n,rp);
		uint askip = thisskip.absolute;
		s.daughter_exit_indices[n] = thisskip.relative;
		float along = (float)(askip) / (float)(modeldimensions[n] - 1);

		s.next_intersections[n] = ray_plane_intersection_interpolation(n, along, rp);
		if (s.next_intersections[n].exists)
		{
			if (s.next_intersections[n].rayplanespace_position[0] > 0 && s.next_intersections[n].rayplanespace_position[0] < min_len)
			{
				min_len = s.next_intersections[n].rayplanespace_position[0];
				s.next_intersected_dimension = n;
			}
		}
	}
	return s;
}

//Get the right daughter level mmcube and then initialize its next_intersections
level_status get_daughter_level_status(level_status s, rasterization rp)
{
	level_status retval=s;
	retval.mmcube = uint3(0, 0, 0);
	retval.level = s.level - 1;
	retval.last_intersection = s.last_intersection;
	retval.last_intersected_dimension = s.last_intersected_dimension;

	//address parent_address = addresses[s.level];
	address child_address = addresses[retval.level];

	float3 vox_intersection = texturespace_to_voxelspace(s.last_intersection.cartesianspace_position);
		
	[unroll]for (uint n = 0; n < (uint)3; n++)
	{
		if (n == s.last_intersected_dimension)
		{
			//For the dimension intersecting, just reference the parent level skips relative value to get the mmcubecoordinate for this dimension
			flankingskips entry_skips = get_flanking_skips(s.level, n, s.mmcube[n]);
			if (rp.rasterizing_positive[n])
			{
				retval.mmcube[n] = entry_skips.low.relative;
			}
			else
			{
				retval.mmcube[n] = entry_skips.high.relative-1;
			}
		}
		else
		{
			//Try a simpler approach
			uint difference = child_address.counts[n] % 2; //This will be 1 if the number of child_address.count[n] is odd.
			//This is correct. It scales to the daughter level's indices and handles odd numbers. This is dependent on the last index being packaged with a single cube of the number in the daughter level is odd
			retval.mmcube[n] = uint(vox_intersection[n]/float(modeldimensions[n]-1)*float(child_address.counts[n]*2.0f-difference)/2.0f);

			/*

			//Get the parent skips to use their relatives to determine the range along this dimension in the child level
			flankingskips parent_skips = get_flanking_skips(s.level, n, s.mmcube[n]);
			
			//use vox_intersection from above to determine the right mmcube in the child level
			flankingskips child_skips;
			
			[loop]for (uint testindex = parent_skips.low.relative; testindex < parent_skips.high.relative; testindex++) //also tried unroll[8]
			{
				//This code is reached.
				//retval.mmcube = uint3(1, 1, 1);
				//return retval;
		
				child_skips = get_flanking_skips(retval.level, n, testindex);

				//if (child_skips.high.absolute == uint(2))
				//{
					//retval.mmcube = uint3(0,0,0);
					//retval.mmcube[n] = 1;
					//return retval;
				//}

				if ((float)vox_intersection[n] >= (float)child_skips.low.absolute && (float)vox_intersection[n] <= (float)child_skips.high.absolute)
				{
					retval.mmcube[n] = testindex;
					break;
				}
			}
			*/
		}
	}

	
	//This compiles..
	retval=initialize_level(retval, rp);
	return retval;
}

//This is loop safe
bool mmcube_contains_threshold(level_status s)
{
	address a = addresses[s.level];
	uint mm_index = s.mmcube[0] + s.mmcube[1] * a.counts[0] + s.mmcube[2] * a.slice_pitch;
	minmax mm = volume_minmax[mm_index];
	return mm.min<isosurface_value && mm.max>isosurface_value;
}

static const uint maximum_levels = 20; //20 levels could handle over 1E6 voxels along a given direction. More than enough.

//This is loop safe
ps_out getfinalcolor(intersection_result isosurfaceint, PixelInputType input)
{
	ps_out retval;

	//float4 world_position = float4(isosurfaceint.world_position, 1.0);

	float4 world_position = float4(isosurfaceint.texture_position, 1.0);
	world_position = mul(world_position, textureToModel);
	world_position = mul(world_position, modelToWorld);

	float4 screen_position = mul(world_position, viewProjection[input.rtvId]);

	GetColorInputType colorfunctioninput;
	colorfunctioninput.world_normal = isosurfaceint.world_normal;
	colorfunctioninput.world_position = world_position;
	//colorfunctioninput.ray_direction = float3((isosurfaceint.world_position - cameraPositions[input.rtvId]).xyz);
	colorfunctioninput.world_ray_direction = float3((input.world_position - cameraPositions[input.rtvId]).xyz);

	//This is slower, the above is faster, but it looks right
	//float4 fix = float4(input.ray_direction, 1.0);
	//fix = mul(fix, textureToModel_normal);
	//colorfunctioninput.ray_direction = mul(fix, modelToWorld_normal);



	//This looks good
	//retval.color = float4(colorfunctioninput.world_normal, 1.0);

	//This looks good
	//retval.color = float4(colorfunctioninput.ray_direction,1.0);

	//This looks right.
	//retval.color = float4(isosurfaceint.texture_position,1.0);
	//retval.color = float4(isosurfaceint.world_normal, 1.0);

	//This seems okay. XZ confirmed quantitatively. Y is good qualitatively.
	//retval.color = world_position;

	//This is right
	//retval.color = screen_position;

	//For testing
	//retval.color = getcolor(colorfunctioninput, retval.color);

	retval.color = getcolor(colorfunctioninput, meshcolor);

	//Debug statement
	//This correctly calculates depth. This is evidence that colorfunctioninput.world_position is still incorrect.
	//screen_position = mul(input.world_position, viewProjection[input.rtvId]);

	//This works.
	//float4 test = float4(input.tex3D_position, 1.0);
	//This DOES NOT appear to work...
	//float4 test = float4(input.tex3D_position, 1.0);
	//screen_position = mul(mul(mul(test, textureToModel),modelToWorld),viewProjection[input.rtvId]);

	//This works, and so do other transforms. Suggests no transform is incorrect good.
	//float4 test2 = mul(mul(mul(mul(float4(isosurfaceint.texture_position,1.0f), textureToModel),modelToWorld),worldToModel), modelToTexture);
	//retval.color = test2;

	//This depth isn't right. World_Position must be wrong; at least depth is
	//retval.depth = screen_position.z / input.clip_position.w; //This still doesn't work well

	retval.depth = screen_position.z / screen_position.w;
	
	return retval;
}

float4 debug_level_mmcube(level_status l)
{
	address a = addresses[l.level];
	float4 retval;
	retval[3] = 1.0f;
	[unroll]for (int n = 0; n < 3; n++)
	{
		retval[n] = float(l.mmcube[n]) / float(a.counts[n]-1);
	}
	return retval;
}

ps_out main(PixelInputType input)
{
	ps_out retval;
	retval.depth = input.screen_position.z;

	rasterization rp = initialize_rasterization(input);


	level_status level_statuses[maximum_levels];
	uint current_level = maxmin_level_count - uint(1); //This is the top level. 0 is the base level.
	level_statuses[current_level].level = current_level;
	level_statuses[current_level].mmcube = uint3(0, 0, 0);
	level_statuses[current_level].last_intersection.cartesianspace_position = input.tex3D_position;
	level_statuses[current_level].last_intersected_dimension = input.slice_orientation;

	//current_level = 1;
	//level_statuses[current_level] = get_daughter_level_status(level_statuses[current_level - 1], rp);

	//This initialization is fine, but need to define the best way to determine what the mmcube is for sublevels. Probably use relative skips...

	level_statuses[current_level] = initialize_level(level_statuses[current_level], rp);
	uint iterations = iterationlimit_volume - 40;
	//uint iterations = 0;

	bool in_basecubes = false;
	bool escaping_levels = false;
	basecube_status bc;

	[loop]while (iterations < iterationlimit_volume)
	{
		if (in_basecubes)
		{
			//This shows that the first entered cube works great.
			//
			//return retval;

			if (bc.outside_parent)
			{
				in_basecubes = false;
				level_statuses[current_level] = advance_within_level(level_statuses[current_level + uint(1)], level_statuses[current_level], rp); //need to advance_within_level here
				escaping_levels = level_statuses[current_level].outside_parent;
			}
			else
			{
				//retval.color = float4(bc.cube, 1.0);

				//This loop will traverse all the basecubes in this heirarchical enumation level
				opt_point current_optpoint = GetOptPoint(bc.last_intersection.cartesianspace_position);
				opt_point next_optpoint = GetOptPoint(bc.next_intersections[bc.next_intersected_dimension].cartesianspace_position);
				intersection_result isosurfaceint = Isosurface_Intersection_Numerical(bc.cube, current_optpoint, next_optpoint); //Full frame on the emulator, this is about 4-5 fps; much faster

				if (isosurfaceint.valid)
				{
					return getfinalcolor(isosurfaceint, input);
					//retval.color = float4(isosurfaceint.texture_position, 1.0);
					//return retval;
				}

				bc = advance_basecube(level_statuses[current_level], bc, rp);
			}
		}

		else if (escaping_levels)
		{
			//If the level_status at the current level is outside the parent, move up a level
			if (current_level >= maxmin_level_count - uint(1))
			{
				//If current_level gets back to the top level without returning a value, need to exit. Could probably clip here.

				retval.color = float4(0, 1, 1, 1);
				return retval;

				clip(-1);
				break;
			}
			current_level++;
			escaping_levels = level_statuses[current_level].outside_parent;
		}

		else if (mmcube_contains_threshold(level_statuses[current_level]))
		{
			//This shows advance_within_level is working well
			/*
			if (current_level == maxmin_level_count - uint(2))
			{
				level_statuses[current_level] = advance_within_level(level_statuses[current_level + uint(1)], level_statuses[current_level], rp);
				retval.color = float4(level_statuses[current_level].mmcube, 1.0);
				return retval;
			}
			*/

			if (current_level <= 0)
			{
				//Test shows function does get here.

				bc = initialize_basecube(level_statuses[current_level], rp); //This compiles fine.
				in_basecubes = true;

				//retval.color = float4(bc.cube, 1.0); return retval; //this looks great
				//retval.color = float4(bc.last_intersection.rayplanespace_position, 1.0); return retval; //this looks great
				//retval.color = float4(bc.next_intersections[bc.next_intersected_dimension].cartesianspace_position, 1.0); return retval; //fixed inappropriate use of rayplanespace, this works now
			}

			else
			{
				current_level--;
				level_statuses[current_level] = get_daughter_level_status(level_statuses[current_level + uint(1)], rp); //Getdaughterlevelstatus not returning the right thing?

				/*
				if (current_level == maxmin_level_count - uint(4)) //maxmin_level_count - uint(1) is the top level
				{
					retval.color = debug_level_mmcube(level_statuses[current_level]);
					return retval;
				}
				*/
			}
		}

		//The default move is to advance within that level
		else
		{
			level_statuses[current_level] = advance_within_level(level_statuses[current_level + uint(1)], level_statuses[current_level], rp);
			escaping_levels = level_statuses[current_level].outside_parent;
		}

		iterations++;
	}

	//retval.color = float4(level_statuses[current_level].last_intersection.cartesianspace_position, 1.0);
	if (escaping_levels) { retval.color = float4(0, 1, 0, 1); }
	else if (in_basecubes) { retval.color = float4(1, 0, 0, 1); }
	else if (iterations >= iterationlimit_volume) { retval.color = float4(1, 1, 0, 1); }
	else { retval.color = float4(1, 1, 1, 1); }
	return retval;

	clip(-1);
	return retval;
}