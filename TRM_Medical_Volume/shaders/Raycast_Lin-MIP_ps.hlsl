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
	//uint   idx         : TEXCOORD3;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};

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
	ray_plane_solution result;
	result.exists = false;
	result.rayplanespace_position = float3(0, 0, 0);
	result.cartesianspace_position = float3(0, 0, 0);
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
	retval.exists = false;
	retval.rayplanespace_position = float3(0,0,0);
	retval.cartesianspace_position = float3(0, 0, 0);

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

	retval.rasterization_directions_int = uint3(0, 0, 0);
	retval.rasterization_directions_cube = uint3(0, 0, 0);
	retval.rasterizing_positive[0] = false;
	retval.rasterizing_positive[1] = false;
	retval.rasterizing_positive[2] = false;
	retval.rasterization_pi[0].exists = false;
	retval.rasterization_pi[0].solutions[0].exists = false;
	retval.rasterization_pi[0].solutions[0].rayplanespace_position = float3(0,0,0);
	retval.rasterization_pi[0].solutions[0].cartesianspace_position = float3(0, 0, 0);
	retval.rasterization_pi[0].solutions[1].exists = false;
	retval.rasterization_pi[0].solutions[1].rayplanespace_position = float3(0, 0, 0);
	retval.rasterization_pi[0].solutions[1].cartesianspace_position = float3(0, 0, 0);
	retval.rasterization_pi[1].exists = false;
	retval.rasterization_pi[1].solutions[0].exists = false;
	retval.rasterization_pi[1].solutions[0].rayplanespace_position = float3(0, 0, 0);
	retval.rasterization_pi[1].solutions[0].cartesianspace_position = float3(0, 0, 0);
	retval.rasterization_pi[1].solutions[1].exists = false;
	retval.rasterization_pi[1].solutions[1].rayplanespace_position = float3(0, 0, 0);
	retval.rasterization_pi[1].solutions[1].cartesianspace_position = float3(0, 0, 0);
	retval.rasterization_pi[2].exists = false;
	retval.rasterization_pi[2].solutions[0].exists = false;
	retval.rasterization_pi[2].solutions[0].rayplanespace_position = float3(0, 0, 0);
	retval.rasterization_pi[2].solutions[0].cartesianspace_position = float3(0, 0, 0);
	retval.rasterization_pi[2].solutions[1].exists = false;
	retval.rasterization_pi[2].solutions[1].rayplanespace_position = float3(0, 0, 0);
	retval.rasterization_pi[2].solutions[1].cartesianspace_position = float3(0, 0, 0);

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


float get_MIP(float3 tex3D_initial_position, float3 tex3D_normalized_ray_direction, float normalized_cast_distance, uint iteration_limit)
{
	uint iteration_count = 0;

	float final_value = -maxfloat;

	float3 voxels_traversed = tex3D_normalized_ray_direction*normalized_cast_distance*((float3)(addresses[0].counts)); //This should result in a vector containing the number of voxels traversed along each axis.
	
	uint iterations = floor(length(voxels_traversed)); //The geometric mean of the voxels_traversed vector is a good estimate of the number of iterations.
	//iterations = 100;
	if (iterations > iteration_limit) { iterations = iteration_limit; }
	if (iterations < 1) { iterations = 1; } //minimum one iteration
	float3 tex_pos_step = tex3D_normalized_ray_direction*normalized_cast_distance / (float)iterations;
	
	float3 tex_pos = tex3D_initial_position;
	float thisval = -maxfloat;
	[loop]for (uint n = 0; n <= iterations;n++) //Go from 0 to iterations inclusive so that the front and back are sampled
	{
		tex_pos = tex3D_initial_position+tex_pos_step*(float)n;
		thisval = shaderTexture.Sample(SampleType,  tex_pos);
		
		if (thisval>final_value)
		{
			final_value = thisval;
		}
	}
	
	return final_value;
}

ps_out main(PixelInputType input)
{
	ps_out retval;
	retval.depth = input.screen_position.z;
	retval.color = float4(0, 0, 0, 0);
	//rasterization
	//uint3 rasterization_directions_int;
	//uint3 rasterization_directions_cube;
	//bool rasterizing_positive[3];
	//plane_intersections rasterization_pi[3];


	rasterization rp = initialize_rasterization(input);

	/*
	struct plane_intersections
	{
		bool exists;
		ray_plane_solution near;
		ray_plane_solution far;
	};

	struct ray_plane_solution
	{
	float3 rayplanespace_position;
	float3 cartesianspace_position; //input.tex3D_position + input.ray_direction*next_intersections[intersected_dimension].position[0]
	bool exists;
	};
	*/

	float cast_distance=-maxfloat;
	
	[unroll]for (int n = 0; n < 3; n++)
	{
		[unroll]for (int m = 0; m < 2; m++)
		{
			if (rp.rasterization_pi[n].solutions[m].rayplanespace_position[0] > cast_distance &&
				rp.rasterization_pi[n].solutions[m].cartesianspace_position[0] >= 0.0f &&
				rp.rasterization_pi[n].solutions[m].cartesianspace_position[0] <= 1.0f &&
				rp.rasterization_pi[n].solutions[m].cartesianspace_position[1] >= 0.0f &&
				rp.rasterization_pi[n].solutions[m].cartesianspace_position[1] <= 1.0f &&
				rp.rasterization_pi[n].solutions[m].cartesianspace_position[2] >= 0.0f &&
				rp.rasterization_pi[n].solutions[m].cartesianspace_position[2] <= 1.0f)
			{
				cast_distance = rp.rasterization_pi[n].solutions[m].rayplanespace_position[0];
			}
		}
	}

	/*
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
	//uint   idx         : TEXCOORD3;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};
*/
	//float3 tex3D_initial_position, float3 tex3D_normalized_ray_direction, float normalized_cast_distance, int iteration_limit)
	float final_value = -maxfloat;
	final_value = get_MIP(input.tex3D_position, input.tex3D_ray_direction, cast_distance, 1000);
	
	/*
		float4 color : SV_TARGET;
	float depth : SV_Depth;
	*/

	float intensity = (final_value - WindowCenter) / WindowWidth + 0.5;
	retval.color = float4(intensity, intensity, intensity, 1.0);

	return retval;
}