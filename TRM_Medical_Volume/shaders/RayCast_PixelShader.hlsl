Texture3D shaderTexture : register(t0);
SamplerState SampleType : register(s0);

//Provides the address information to access the two StructuredBuffers below for a given level
struct address
{
	uint volume_minmax_start; //The starting index of this level in the volume_minmax StructuredBuffer
	uint skips_start; //The starting index of this level in the skips StructuredBuffer
	uint x_count; //Number of cubes along x
	uint y_count; //Number of cubes along y
	uint z_count; //Number of cubes along z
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

struct opt_point
{
	bool above_isosurface_value;
	float3 texture_position;
	float texture_value;
};

struct intersection_result
{
	bool valid;
	float3 texture_position;
	float3 world_position;
	float3 world_normal;
};

struct PixelInputType
{
	uint slice_orientation : TEXCOORD0;
	float3 tex3D_position : TEXCOORD1;
	float4 world_position : TEXCOORD2;
	float4 screen_position : SV_POSITION;
	float4 clip_position : TEXCOORD4;
	float3 ray_direction : NORMAL0;
	uint   idx         : TEXCOORD3;
	uint   rtvId      : SV_RenderTargetArrayIndex;  // VPRT only, this should always be set equal to SV_InstanceID % 2
};

struct ray_plane_solution
{
	float3 position;
	bool exists;
};

struct GetColorInputType
{
	float4 world_position;
	float3 ray_direction;
	float3 world_normal;
};

// This provides the final color for a given point (the standard PixelShader code).
float4 getcolor(GetColorInputType input, float4 basecolor)
{
	float3 lightDiffuseColorValue = float3(1.f, 1.f, 1.f);
	float3 objectBaseColorValue = basecolor; //float4(1, 1, 1, 1);//

	// N is the surface normal, which points directly away from the surface.
	float3 N = normalize(input.world_normal);

	// L is the light incident vector, which is a normal that points from the surface to the light.
	float3 lightIncidentVectorNotNormalized = float3(lightPosition.xyz - input.world_position);
	float  distanceFromSurfaceToLight = length(lightIncidentVectorNotNormalized);
	float  oneOverDistanceFromSurfaceToLight = float(1.f) / distanceFromSurfaceToLight;
	float3 L = normalize(lightIncidentVectorNotNormalized);

	// V is the camera incident vector, which is a normal that points from the surface to the camera.
	float3 V = normalize(input.ray_direction);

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

ray_plane_solution ray_plane_intersection_analytical(uint slice_orientation, uint slice_index, float3 K_tex, float3 S_tex)
{	
	//ray_plane_solution is not in a cartesian space; rayplane_solution.position[0] is the lerp quantity starting at S_tex with a spatial derivative of K_tex
	//in other words, the position is S_tex + position[0]*K_tex

		float3 Kqu;
		float3 Kqw;
		float3 Sq;

		//0s are the first indices so are the near borders of the intersectable planes
		//These are the last indices so are the far borders of the intersectable planes

		uint max_x = modeldimensions[0] - (uint)1;
		uint max_y = modeldimensions[1] - (uint)1;
		uint max_z = modeldimensions[2] - (uint)1;

		max_x = 1;
		max_y = 1;
		max_z = 1;
		
		ray_plane_solution result;
				
		if(slice_orientation==0){ //Width. X-constant planes, Kqu is y, Kqw is z //used to be 2
			if(K_tex.x==0){result.exists=false;result.position =float3(0,0,0);return result;}
			Sq=(voxelspace_to_texturespace(uint3(slice_index,0,0)));
			Kqu=(voxelspace_to_texturespace(uint3(slice_index, max_y,0)));
			Kqw=(voxelspace_to_texturespace(uint3(slice_index,0, max_z)));
		}
		if(slice_orientation==1){ //Height. Y-constant planes, Kqu is x, Kqw is z //used to be 3
			if(K_tex.y==0){result.exists=false;result.position =float3(0,0,0);return result;}
			Sq=(voxelspace_to_texturespace(uint3(0,slice_index,0)));
			Kqu=(voxelspace_to_texturespace(uint3(max_x,slice_index,0)));
			Kqw=(voxelspace_to_texturespace(uint3(0,slice_index, max_z)));
		}
		if (slice_orientation == 2) { //Depth. Z-constant planes, Kqu is x, Kqw is y //used to be 1
			if (K_tex.z == 0) { result.exists = false; result.position = float3(0, 0, 0); return result; }
			Sq = (voxelspace_to_texturespace(uint3(0, 0, slice_index)));
			Kqu = (voxelspace_to_texturespace(uint3(max_x, 0, slice_index)));
			Kqw = (voxelspace_to_texturespace(uint3(0, max_y, slice_index)));
		}
				
		matrix <float, 3, 3> A = { -K_tex.x, Kqu.x-Sq.x, Kqw.x-Sq.x, // row 1
                                   -K_tex.y, Kqu.y-Sq.y, Kqw.y-Sq.y, // row 2
                                   -K_tex.z, Kqu.z-Sq.z, Kqw.z-Sq.z};
                                   
		matrix <float, 3, 1> B = { S_tex.x-Sq.x, S_tex.y-Sq.y, S_tex.z-Sq.z };
		
		float det=determinant(A);
				
		if( det != 0 )
		{
			result.exists = true;
			result.position =mul(inverse(A,det),B);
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
	ray_plane_solution near;
	ray_plane_solution far;
};

ray_plane_solution ray_plane_intersection_interpolation(uint slice_orientation, float along, plane_intersections pi)
{
	ray_plane_solution retval;
	if (!pi.exists)
	{
		retval.exists = false;
		return retval;
	}
	retval.exists = true;
	retval.position = lerp(pi.near.position, pi.far.position, along);
	return retval;
}

uint3 cube_from_intersection(uint intersection_orientation, float3 tex3D_intersection, bool rasterizing_positive[3])
{
	//This returns the voxel space coordinates of the top left corner of a cube in the 3D texture
	float3 vox_intersection = texturespace_to_voxelspace(tex3D_intersection);
	uint3 retval;
	for (uint n = 0; n < uint(3); n++)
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

opt_point GetOptPoint(float3 texture_position)
{
	opt_point retval;
	retval.texture_position = texture_position;
	retval.texture_value = shaderTexture.Sample(SampleType, texture_position);
	retval.above_isosurface_value = retval.texture_value > isosurface_value;
	return retval;
}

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
	
	for (uint iter = 0; iter < iterationlimit_isosurface; iter++)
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
	for (int i = 0; i < 3; i++)
	{
		float3 d = float3(0, 0, 0);
		d[i] = 0.25/modeldimensions[i];
		texturenormal[i] = shaderTexture.Sample(SampleType, mid.texture_position + d) - shaderTexture.Sample(SampleType, mid.texture_position - d);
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
	retval.world_normal = normalize(fix);

	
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


ps_out main(PixelInputType input)
{
	ps_out retval;
	retval.depth = input.screen_position.z;

	//Rasterization parameters
	uint3 rasterization_directions_int;
	uint3 rasterization_directions_cube;
	plane_intersections rasterization_pi[3];

	bool rasterizing_positive[3];
	for (uint i = 0; i < (uint)3; i++)
	{
		float3 thispositive = float3(0, 0, 0);
		thispositive[i] = 1.0f;
		//If the dot product is negative (i.e. rasterizing in negative direction), make bool flase.
		//dot(thispositive, input.ray_direction)
		if (input.ray_direction[i] < 0.0f)
		{
			rasterization_directions_int[i] = (uint)0; //Rasterizing negative. Don't add a voxel index.
			rasterization_directions_cube[i] = (uint) (-1);
			rasterizing_positive[i] = false;
		}
		else
		{
			rasterization_directions_int[i] = (uint)1; //Rasterizing positive. Add a voxel index.
			rasterization_directions_cube[i] = (uint)1;
			rasterizing_positive[i] = true;
		}
	}

	//Fill plane intersections, which will be interpolated to find subsequent intersections
	for (uint i = 0; i < (uint)3; i++)
	{
		rasterization_pi[i].near = ray_plane_intersection_analytical(i, 0, input.ray_direction, input.tex3D_position);
		rasterization_pi[i].far = ray_plane_intersection_analytical(i, modeldimensions[i]-1, input.ray_direction, input.tex3D_position);
		rasterization_pi[i].exists = (rasterization_pi[i].near.exists && rasterization_pi[i].far.exists);
	}

	uint3 current_cube = cube_from_intersection(input.slice_orientation, input.tex3D_position, rasterizing_positive); //Initialize current_cube from the PixelShader input

	//opt_point current_optpoint = GetOptPoint(input.tex3D_position); //Initialize current_optpoint as well
	float3 near_intersection = input.tex3D_position;

	//Looks right for 3x3x3 texture3D, so cube_from_intersection is working
	//float3 color = float3(current_cube) / (float3(2, 2, 2));
	//retval.color = float4(color,1.0);
	//return retval;

	ray_plane_solution next_intersections[3];
	float min_len;
	uint intersected_dimension;
	uint last_intersected_dimension;
	//opt_point next_optpoint;
	float3 far_intersection;
	intersection_result isosurfaceint;
	isosurfaceint.valid = false;

	min_len = maxfloat; //max float
	intersected_dimension = 3;
	for (uint i = 0; i < (uint)3; i++)
	{
		float along = (float)(current_cube[i] + rasterization_directions_int[i]) / (float)(modeldimensions[i] - 1);
		next_intersections[i] = ray_plane_intersection_interpolation(i, along, rasterization_pi[i]);

		if (next_intersections[i].exists)
		{
			if (next_intersections[i].position[0] > 0 && next_intersections[i].position[0] < min_len)
			{
				min_len = next_intersections[i].position[0];
				intersected_dimension = i;
			}
		}
	}

	uint iterations = 0;
	uint change;

	[loop]while (validcube(current_cube) && iterations < iterationlimit_volume)
	{
		far_intersection = input.tex3D_position + input.ray_direction*next_intersections[intersected_dimension].position[0];
		//next_optpoint = GetOptPoint(input.tex3D_position + input.ray_direction*next_intersections[intersected_dimension].position[0]);

		//for testing to start, use the optimization buffers to try to leave this function early; only the one-to-one level volume_minmax is loaded right now for this test
		//This is how the top layer should be accessed later...
		//address thisaddress = addresses[maxmin_level_count-1];
		address thisaddress = addresses[0];
		minmax thisminmax = volume_minmax[thisaddress.volume_minmax_start + current_cube.z*thisaddress.slice_pitch + current_cube.y*thisaddress.y_count + current_cube.x];

		if (thisminmax.min<isosurface_value && thisminmax.max>isosurface_value)
		{
			opt_point current_optpoint = GetOptPoint(near_intersection);
			opt_point next_optpoint = GetOptPoint(far_intersection);
			isosurfaceint = Isosurface_Intersection_Numerical(current_cube, current_optpoint, next_optpoint); //Full frame on the emulator, this is about 4-5 fps; much faster

			if (isosurfaceint.valid) {
				break;
			}
		}

		//Move to the next cube
		//Have to do it this dumb way becase the iteration loop is forced to unroll by the compiler otherwise
		for (uint i = 0; i < (uint)3; i++)
		{
			if (i == intersected_dimension)
			{
				current_cube[i] += rasterization_directions_cube[i];
				break;
			}
		}

		//Solve for the next intersection along the dimension that was just handled
		float along = (float)(current_cube[intersected_dimension] + rasterization_directions_int[intersected_dimension]) / (float)(modeldimensions[intersected_dimension] - 1);
		next_intersections[intersected_dimension] = ray_plane_intersection_interpolation(intersected_dimension, along ,rasterization_pi[intersected_dimension]);

		//Select the next intersected_dimension
		//Could probably sort a little more efficiently
		min_len = maxfloat; //max float
		[loop]for (uint i = 0; i < (uint)3; i++)
		{
			if (next_intersections[i].exists)
			{
				if (next_intersections[i].position[0] > 0 && next_intersections[i].position[0] < min_len)
				{
					min_len = next_intersections[i].position[0];
					intersected_dimension = i;
				}
			}
		}

		//current_optpoint = next_optpoint; //Shift the next_optpoint into the current_optpoint spot	
		near_intersection = far_intersection;

		iterations++;
	}

	//For testing
	//return retval;

	if (isosurfaceint.valid)
	{
		//float4 world_position = float4(isosurfaceint.world_position, 1.0);

		float4 world_position = float4(isosurfaceint.texture_position, 1.0);
		world_position = mul(world_position, textureToModel);
		world_position = mul(world_position, modelToWorld);

		float4 screen_position = mul(world_position, viewProjection[input.idx]);

		GetColorInputType colorfunctioninput;
		colorfunctioninput.world_normal = isosurfaceint.world_normal;
		colorfunctioninput.world_position = world_position;
		//colorfunctioninput.ray_direction = float3((isosurfaceint.world_position - cameraPositions[input.idx]).xyz);
		colorfunctioninput.ray_direction = float3((input.world_position - cameraPositions[input.idx]).xyz);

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

		retval.color = getcolor(colorfunctioninput,meshcolor);
	
		//Debug statement
		//This correctly calculates depth. This is evidence that colorfunctioninput.world_position is still incorrect.
		//screen_position = mul(input.world_position, viewProjection[input.idx]);

		//This works.
		//float4 test = float4(input.tex3D_position, 1.0);
		//This DOES NOT appear to work...
		//float4 test = float4(input.tex3D_position, 1.0);
		//screen_position = mul(mul(mul(test, textureToModel),modelToWorld),viewProjection[input.idx]);

		//This works, and so do other transforms. Suggests no transform is incorrect good.
		//float4 test2 = mul(mul(mul(mul(float4(isosurfaceint.texture_position,1.0f), textureToModel),modelToWorld),worldToModel), modelToTexture);
		//retval.color = test2;

		//This depth isn't right. World_Position must be wrong; at least depth is
		//retval.depth = screen_position.z / input.clip_position.w; //This still doesn't work well

		retval.depth = screen_position.z / screen_position.w;

	}
	else
	{
		clip(-1); //If the shader reaches this point, no intersections were found. Clip it.
	}
	return retval;
}