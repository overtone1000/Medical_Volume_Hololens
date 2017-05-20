Texture3D shaderTexture;
SamplerState SampleType;

static const float maxfloat = 3.402823466e+38F;
static const float onethird = 1.0f/3.0f;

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
	float EmptyBuffer2;
};

cbuffer ColorBuffer : register(b3)
{
	float4 meshcolor;
};

/*
cbuffer LightBuffer : register(b3)
{
	float4 ambientColor;
    float4 diffuseColor[3];
    float3 lightDirection[3];
    //float padding1;
    //float padding2;
    //float padding3;
};
*/

cbuffer TransformsBuffer : register(b4)
{
	float4x4 textureToModel;
	float4x4 modelToTexture;
	uint4 modeldimensions;
};

//The buffer and functions that use it probably need to be replaced
cbuffer MatrixBuffer : register(b5)
{
    matrix texturespace_to_realspace_transformmatrix;
    matrix realspace_to_texturespace_transformmatrix;
};

float3 realspace_to_texturespace(float3 realcoordinates, float normal){
	//If the vector is a normal, pass 0 to normal. If not, pass 1.
	float4 result=mul(float4(realcoordinates,normal), realspace_to_texturespace_transformmatrix);
	return float3(result.x,result.y,result.z);
}

float3 texturespace_to_realspace(float3 texturecoordinates, float normal){
//If the vector is a normal, pass 0 to normal. If not, pass 1.
	float4 result=mul(float4(texturecoordinates,normal), texturespace_to_realspace_transformmatrix);
	return float3(result.x,result.y,result.z);
}

static const float3 halfs_vector = float3(0.5f, 0.5f, 0.5f);
float3 texturespace_to_voxelspace(float3 tex)
{
	/*
	float3 retval;
	for (int i = 0; i < 3; i++)
	{
		retval[i] = tex[i] * float(modeldimensions[i]) - 0.5;
	}
	return retval;
	*/

	return tex*float3(modeldimensions.xyz) - halfs_vector;
}

float3 voxelspace_to_texturespace(uint3 voxel){
	/*
	float3 texcoord;
	texcoord[0] = (float(voxel[0])+0.5)/(float)modeldimensions[0];
	texcoord[1] = (float(voxel[1])+0.5)/ (float)modeldimensions[1];
	texcoord[2] = (float(voxel[2])+0.5)/ (float)modeldimensions[2];
	return texcoord;
	*/
	return (float3(voxel)+halfs_vector) / float3(modeldimensions.xyz);
}

//What's with float coord?
float getvalue_voxelspace(uint3 voxel){
	float3 texcoord = voxelspace_to_texturespace(voxel);
	return shaderTexture.Sample(SampleType, texcoord);
}

struct cubicsolution
{
	bool valid[3]; //up to three solutions, valid flag
	float3 position; //this is the position along the vector Ktex with the origin at Stex
	//float3 normal[3]; //the normals at the positions
	//float4 testcol;
};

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
	float3 world_position;
	float3 world_normal;
};

static const float minfloat = 1.1920929e-7;
static const float texture_perturb = minfloat * 1E2;
static const float error_threshold = 0.01f;
static const float delta_threshold = 0.01f;
static const uint iteration_max = 10;

//////////////
// TYPEDEFS //
//////////////
struct PixelInputType
{
	uint slice_orientation : TEXCOORD0;
	float3 tex3D_position : TEXCOORD1;
	float4 world_position : TEXCOORD2;
	float4 screen_position : SV_POSITION;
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
float4 getcolor(GetColorInputType input)
{
	float3 lightDiffuseColorValue = float3(1.f, 1.f, 1.f);
	float3 objectBaseColorValue = float4(1, 1, 1, 1);// meshcolor;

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

	return float4(surfaceLitColor, meshcolor[3]);
}

float3x3 inverse(float3x3 input, float det)
{
	//float det;
	//det=determinant(input);
	float3x3 result;
		
	//row1
	result._11=((input._22*input._33)-(input._32*input._23))/det;
	result._12=-((input._12*input._33)-(input._32*input._13))/det;
	result._13=((input._12*input._23)-(input._22*input._13))/det;
	
	//row2
	result._21=-((input._21*input._33)-(input._31*input._23))/det;
	result._22=((input._11*input._33)-(input._31*input._13))/det;
	result._23=-((input._11*input._23)-(input._21*input._13))/det;
	
	//row3
	result._31=((input._21*input._32)-(input._31*input._22))/det;
	result._32=-((input._11*input._32)-(input._31*input._12))/det;
	result._33=((input._11*input._22)-(input._21*input._12))/det;
	
	return result;
}

//This is still necessary for finding voxel intersections.
ray_plane_solution ray_plane_intersection(uint slice_orientation, uint slice_index, float3 K_tex, float3 S_tex)
{	
		float3 Kqu;
		float3 Kqw;
		float3 Sq;

		//0s are the first indices so are the near borders of the intersectable planes
		//These are the last indices so are the far borders of the intersectable planes
		uint max_x = modeldimensions[0] - (uint)1;
		uint max_y = modeldimensions[1] - (uint)1;
		uint max_z = modeldimensions[2] - (uint)1;
		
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

float sum_5term(float terms[5]){
	float result=0;	
	int next;
	for(int j=0;j<=4;j++){
		next=0;
		for(int i=0;i<=(4-j);i++){
			if(abs(terms[i])<abs(terms[next])){next=i;}
		}
		result+=terms[next];
		terms[next]=terms[4-j];
	}
	return result;
}

float sum_6term(float terms[6]){
	float result=0;	
	int next;
	for(int j=0;j<=5;j++){
		next=0;
		for(int i=0;i<=(5-j);i++){
			if(abs(terms[i])<abs(terms[next])){next=i;}
		}
		result+=terms[next];
		terms[next]=terms[5-j];
	}
	return result;
}

float sum_9term(float terms[9]){
	float result=0;	
	int next;
	for(int j=0;j<=8;j++){
		next=0;
		for(int i=0;i<=(8-j);i++){
			if(abs(terms[i])<abs(terms[next])){next=i;}
		}
		result+=terms[next];
		terms[next]=terms[8-j];
	}
	return result;
}

float sum_12term(float terms[12]){
	float result=0;	
	int next;
	for(int j=0;j<=11;j++){
		next=0;
		for(int i=0;i<=(11-j);i++){
			if(abs(terms[i])<abs(terms[next])){next=i;}
		}
		result+=terms[next];
		terms[next]=terms[11-j];
	}
	return result;
}

float cubicresult(float4 M, float t){
	float t2 = t*t;
	float t3 = t2*t;
	return M[0]+M[1]*t+M[2]*t2+M[3]*t3;
}

float first_d_cubic(float4 M, float t){
	float t2 = t*t;
	return M[1]+2*M[2]*t+3*M[3]*t2;
}

static const float MaxVal=pow(10,11);
static const float test1 = 27 * pow(abs(MaxVal), onethird);
static const float test2 = 3 * pow(abs(MaxVal), onethird);
static const float test3 = pow(abs(MaxVal), 0.5);

cubicsolution linear_solution(float4 M){
	cubicsolution result=(cubicsolution)0;
	if(!M[1]==0){
		result.valid[0]=true;
		result.position[0]=-M[0]/M[1];
		//result.testcol=float4(0.5,0.5,0.5,1);
	}
	return result;
}

cubicsolution quadratic_solution(float4 M){
	cubicsolution result=(cubicsolution)0;
	
	bool returnlinear=false;
	
	if(abs(M[1]/M[2])>test3){returnlinear=true;}
	if(abs(1/M[2])>test3){returnlinear=true;}
	
	if(returnlinear){
		result=linear_solution(M);
	}
	else{
		float delta=pow(M[1],float(2))-(4*M[2]*M[0]);
			
		if(delta==0){
			result.valid[0]=true;
			result.position[0]=-M[1]/2/M[2];
			//result.testcol=float4(0.75,0.75,0.75,1);
		}
		if(delta>0){
			result.valid[1]=true;
			result.valid[2]=true;
			delta=pow(delta,0.5);
			result.position[1]=(-M[1]-delta)/2/M[2];
			result.position[2]=(-M[1]+delta)/2/M[2];
			//result.testcol=float4(0.75,0.75,0.75,1);
		}
	}
	
	//need to get rid of non-zero solutions...
	
	return result;
}

cubicsolution cubic_solution(float4 startM){
	cubicsolution result=(cubicsolution)0;
	
	float4 M={startM[0]/startM[3],startM[1]/startM[3],startM[2]/startM[3],1};
					
	float u=M[1]-pow(abs(M[2]),2)/3.0f;
	float v=M[0]-M[2]*M[1]/3+2*sign(M[2])*pow(abs(M[2]),3)/27;
	
	if(abs(M[2])<(1/MaxVal) && abs(M[1])<(1/MaxVal))
	{
		result.valid[0]=true;
		result.position[0]=sign(-M[0]/M[3])*pow(abs(-M[0]/M[3]),onethird);
	}
	else
	{
		bool returnquadratic=false;
		
		if(abs(M[2])>test1 || abs(M[1])>MaxVal){returnquadratic=true;} //definitely needed
		if(abs(M[1])>MaxVal){returnquadratic=true;}
		if(abs(u)>test2){returnquadratic=true;} //not more sensitive than v, but keep. Maybe otbher cases...
		if(abs(v)>test3){returnquadratic=true;} //very specific but not 100% sensitive for the shallow angle problem. no sparkle
			
		if(returnquadratic){
			result= quadratic_solution(startM);
		}
		else{
			float j;
			float terms[5] = {
				float(4)/float(27)*sign(M[1])*pow(abs(M[1]),3),
				+(float(1)/float(9)-float(4)/float(27))*pow(abs(M[1]),2)*pow(abs(M[2]),2),
				+pow(abs(M[0]),2),
				-float(2)/float(3)*M[2]*M[1]*M[0],
				+float(4)/float(27)*sign(M[2])*pow(abs(M[2]),3)*M[0],
			};
			j=sum_5term(terms);
			
			if(abs(j)>MaxVal/1000){
				//result.testcol=float4(1,1,0,1);
			}
					
			if(j>0){
				result.valid[0]=true;
				//result.testcol=float4(0.25,0.25,1,1);
				float w=pow(abs(j),0.5);
				if(v<0){
					result.position[0]=pow(abs((w-v)/2),onethird)-(u/3)*pow(abs(2/(w-v)),onethird)-M[2]/3;
					//result.testcol=float4(0,0,1,1);
				}
				else{
					result.position[0]=u/3*pow(abs(2/(w+v)),onethird)-pow(abs((w+v)/2),onethird)-M[2]/3;
					//result.testcol=float4(0,1,0,1);
				}
				//if(abs(M[2])>27*pow(MaxVal,onethird)){result.position[0]=-M[2];result.testcol=float4(1,0,0,1);}
				//if(abs(v)>pow(MaxVal,0.5)){result.position[0]=pow(abs(v),onethird);result.testcol=float4(1,0,0,1);}
				//if(abs(u)>((3/4)*pow(MaxVal,onethird))){result.position[0]=(pow(4,onethird)*u/3);result.testcol=float4(1,0,0,1);}
				//Above three tests are from the source. In tested case, top two never occurred (likely solved quadratic or linear from other test) and third didn't work.
			}
			else{
				//result.testcol=float4(0.5,0.5,1,1);
				float s=pow(abs(u/3),0.5); //positive by definition
				float t=-v/2/s/s/s;
				float k=acos(t)/3;
				
				//result.testcol=float4(1,0,0,1);
				
				result.valid[0]=true;
				result.valid[1]=true;
				result.valid[2]=true;
				result.position[0]=2*s*cos(k)-M[2]/3;
				result.position[1]=s*(-cos(k)+pow(3,0.5)*sin(k))-M[2]/3;
				result.position[2]=s*(-cos(k)-pow(3,0.5)*sin(k))-M[2]/3;
			}
		}
	}
	return result;
}

float optimize(float4 M, float start_t){
	float t_this;
	float t_last=0;
	float result_this;
	float result_last;
	float d;
	
	float stepsize=1;
	
	uint iterationcount=0;
		
	//Initialize last values.
	t_last=start_t;
	//if it's really close to the border, just put it on the border and let optimization work it out
	if(abs(t_last)<0.01){t_last=0;}
	if(abs(t_last-1)<0.01){t_last=1;}
	result_last=cubicresult(M,t_last);
		
	while(abs(result_last)>0){
		d=first_d_cubic(M,t_last);
		//if(d<0.1){d=0.1;}
		t_this=t_last-stepsize*result_last/d;
		result_this=cubicresult(M,t_this);
			
		//Switch the pointer if the step was an improvement good (switch). If not, cut stepsize in half and try again.
		if(abs(result_this)<abs(result_last)){
			t_last=t_this;
			result_last=result_this;
		}
		else{
			stepsize*=0.1;
		}
		
		iterationcount+=1;
		if(iterationcount>=5){break;} //If the last iteration was good, it will have switched to "last"; if not, "this" is no good and you'll want to return the last good one - "last"
	}
		
	return t_last;
}


intersection_result Isosurface_Intersection_Analytical(uint3 cube, float3 S0_tex, float3 S1_tex)//, float t_n, float t_f) //entry and exit are the points in real space where the cube is intersected by the ray
{
	intersection_result retval;
	
	//This is the old initialization. Trying a new way.
	/*
	uint i;
			
	float3 S; float3 K; float3 origincorner;
	origincorner=voxelspace_to_texturespace(cube);
	K=K_tex*(t_f-t_n);
	S=(S_tex+K_tex*t_n)-origincorner;
	
	float3 cubespacevec = { modeldimensions[0],modeldimensions[1],modeldimensions[2] };
	S=S*cubespacevec;
	K=K*cubespacevec;
	*/
	
	//This approach didn't work. S and K must be:
	//-scaled to a single cube (range 0 to 1 for each member)
	//-S is cubespace position of first intersection
	//-K is the second intersection minus S
	//float3 cubespacevec = { modeldimensions[0],modeldimensions[1],modeldimensions[2] };
	//float3 K = K_tex*cubespacevec;// texturespace_to_voxelspace(K_tex);
	//float3 S = texturespace_to_voxelspace(S_tex) - float3(cube);

	float3 S = texturespace_to_voxelspace(S0_tex) - float3(cube);
	float3 S1 = texturespace_to_voxelspace(S1_tex) - float3(cube);
	float3 K = S1-S; //is this correct??

	//if((S.x)>=0 && (S.y)>=0 && (S.z)>=0 && (S.x)<=1 && (S.y)<=1 && (S.z)<=1){retval.valid[0]=true;}
	//if(((S+K).x)>=-0.01 && ((S+K).y)>= -0.01 && ((S+K).z)>= -0.01 && ((S+K).x-1)<0.01 && ((S+K).y-1)<0.01 && ((S+K).z-1)<0.01){retval.valid[0]=true;}
	//return retval;
	//Above works reasonably well. transforms at least fall close to expected range, the difference likely being due to float operation error
			
	float A; float Bp; float Cp; float Dp; float Ep; float Fp; float Gp; float Hp;
	float B; float C; float D; float E; float F; float G; float H;
	static float4 M=(float4)0;
		
	A = shaderTexture.Load(int4(cube+uint3(0,0,0),0)); //A=Ap, so declaring Ap is unnecessary.
	Bp = shaderTexture.Load(int4(cube+uint3(1,0,0), 0));
	Cp = shaderTexture.Load(int4(cube+uint3(0,1,0), 0));
	Dp = shaderTexture.Load(int4(cube+uint3(1,1,0), 0));
	Ep = shaderTexture.Load(int4(cube+uint3(0,0,1), 0));
	Fp = shaderTexture.Load(int4(cube+uint3(1,0,1), 0));
	Gp = shaderTexture.Load(int4(cube+uint3(0,1,1), 0));
	Hp = shaderTexture.Load(int4(cube+uint3(1,1,1), 0));

	if (Hp >= 0.5) { retval.valid = true; return retval; } //I don't remember why this is here
		
	B = -A+Ep;
	C = -A+Cp;
	D = A-Cp-Ep+Gp;
	E = -A+Bp;
	F = A-Bp-Ep+Fp;
	G = A-Bp-Cp+Dp;
	H = -A+Bp+Cp-Dp+Ep-Fp-Gp+Hp;
	
	//Removed for speed testing 5/20. This causes a severe slowdown.
	/*
	bool indsums=true;
	if(indsums){
	float m0terms[9] = {A,E*S.x,C*S.y,B*S.z,G*S.x*S.y,F*S.x*S.z,D*S.y*S.z,H*S.x*S.y*S.z,-isosurface_value};
	M[0] = sum_9term(m0terms); // 9 terms
	float m1terms[12] = {E*K.x,C*K.y,B*K.z,G*(K.x*S.y),G*(K.y*S.x),F*(K.x*S.z),F*(K.z*S.x),D*(K.y*S.z),D*(K.z*S.y),H*(K.x*S.y*S.z),H*(K.y*S.x*S.z),H*(K.z*S.x*S.y)};
	M[1] = sum_12term(m1terms); // 12 terms
	float m2terms[6] = {G*(K.x*K.y),F*(K.x*K.z),D*(K.y*K.z),H*(S.x*K.y*K.z),H*(S.y*K.x*K.z),H*(S.z*K.x*K.y)};
	M[2] = sum_6term(m2terms); // 6 terms
	M[3] = H*K.x*K.y*K.z;
	}
	else{
	*/
	float Sxy = S.x*S.y;
	float Syz = S.y*S.z;
	float Sxz = S.x*S.z;
	float Kxy = K.x*K.y;
	float Kyz = K.y*K.z;
	float Kxz = K.x*K.z;
	M[0] = H*Sxy*S.z+G*Sxy +F*Sxz+D*Syz+E*S.x+C*S.y+B*S.z+A-isosurface_value;
	M[1] = H*((K.x*Syz)+(K.y*Sxz)+(K.z*Sxy))+G*((K.x*S.y)+(K.y*S.x))+F*((K.x*S.z)+(K.z*S.x))+D*((K.y*S.z)+(K.z*S.y))+E*K.x+C*K.y+B*K.z;
	M[2] = H*((S.x*Kyz)+(S.y*Kxz)+(S.z*Kxy))+G*(Kxy)+F*(Kxz)+D*(Kyz);
	M[3] = H*Kxy*K.z;
	//}
	
	cubicsolution c_result=cubic_solution(M);
	
	//Finally, remove any invalid solutions.

	[unroll]for(int i = 0;i <= 2; i++ )
	{  
			
		if(c_result.valid[i])
		{
			//Removed for speed testing 5/2/17
			//remove obviously incorrect solutions before optimizing valid solutions.
			/*
			if(c_result.position[i]<=-MaxVal || c_result.position[i]>=MaxVal)
			{
				c_result.valid[i]=false;
			}
			*/
			
			//c_result.position[i]=optimize(M, c_result.position[i]);
			
			float min = 0; // -0.001; // -1.001;
			float max = 1.0; // 1.001; // 0.001;
			if(c_result.position[i]<=min || c_result.position[i]>=max)
			{
				c_result.valid[i]=false;
			}
			
			//Removed for speed testing 5/2/17
			/*
			else
			{
				
				//remove a solution if it's not less than 0.01.
				if(abs(cubicresult(M, c_result.position[i]))>0.01)
				{
					c_result.valid[i]=false;
				}//retval.testcol=float4(1,0,0,1);}
				

				//float testval2;
				//float testval3;
				//testval2=cubicretval(M,retval.position[i]);
				//testval3=getvalue_voxelspace(uint3(0,0,0), S+K*retval.position[i])-isosurface_value;
				//if(!(abs(testval2-testval3)<0.05)){retval.testcol=float4(1,0,0,1);} //This stays constant with respect to perspective. Looks like the cubic representation is very accurate with respect to the space.
			}
			*/
		}
	}

	float min_len = maxfloat;
	uint nearest_solution = 4;
	for (int n = 0; n < 3; n++)
	{
		if (c_result.valid[n])
		{
			if (c_result.position[n] < min_len)
			{
				nearest_solution = n;
				min_len = c_result.position[n];
			}
		}
	}

	if (nearest_solution == (uint)4)
	{
		retval.valid = false;
		return retval;
	}

	retval.valid = true;

	float3 texture_position;
	texture_position = S + K*c_result.position[nearest_solution];
	texture_position += float3(cube);
	texture_position = voxelspace_to_texturespace(texture_position);

	float3 texture_normal;

	float pre0 = (A - Bp - Cp + Dp);
	float pre1 = (-A + Bp + Cp - Dp + Ep - Fp - Gp + Hp);
	float pre2 = (-A + Bp + Ep - Fp);
	float pre3 = (-A + Cp + Ep - Gp);
	texture_normal.x = texture_position.y*(pre0 + texture_position.z*pre1) - (A - Bp) - texture_position.z*pre2;
	texture_normal.y = texture_position.x*(pre0 + texture_position.z*pre1) - (A - Cp) - texture_position.z*pre3;
	texture_normal.z = (-A + Ep) + texture_position.x*(-pre2) + texture_position.y*(-pre3) + texture_position.x*texture_position.y*pre1;

	float3 K_tex = S1_tex - S0_tex;
	if (dot(texture_normal, K_tex) > 0) { texture_normal *= -1.0; }
	
	//Calculate the world normal
	retval.world_normal = normalize(texture_normal);
	retval.world_normal = mul(retval.world_normal, textureToModel);
	retval.world_normal = mul(retval.world_normal, modelToWorld_normal);
	retval.world_normal = normalize(retval.world_normal);

	//Calculate the world position
	retval.world_position = (float4)(texture_position, 1.0);
	retval.world_position = mul(retval.world_position, textureToModel);
	retval.world_position = mul(retval.world_position, modelToWorld);

	return retval;
}

uint3 cube_from_intersection(uint intersection_orientation, float3 tex3D_intersection, bool rasterizing_positive[3])
{
	//This returns the voxel space coordinates of the top left corner of a cube in the 3D texture
	float3 vox_intersection = texturespace_to_voxelspace(tex3D_intersection);
	uint3 retval;
	for (uint n = 0; n < 3; n++)
	{
		if (n == intersection_orientation)
		{
			retval[n] = (uint)(round(vox_intersection[n]));
			if (!(rasterizing_positive[n]))
			{
				retval[n] -= 1;
			}
		}
		else
		{
			retval[n] = (uint)(floor(vox_intersection[n]));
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
intersection_result Isosurface_Intersection_Numerical(uint3 cube, opt_point near, opt_point far)
{
	intersection_result retval;

	//If the next interpolation doesn't fall between the near and far points, return
	if (near.above_isosurface_value == far.above_isosurface_value)
	{
		retval.valid = false;
		return retval;
	}

	retval.valid = true;

	opt_point mid;
	float along;
	float3 next_position;
	float last_error=maxfloat;
	float this_error;

	for (int iter = 0; iter < iteration_max; iter++)
	{
		along = (isosurface_value - near.texture_value) / (far.texture_value - near.texture_value);
		next_position = lerp(near.texture_position, far.texture_position, along);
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

	//Tried a technique using sampling, but this fails
	/*
	float texturevalue;
	float perterubsign;
	float3 perturbed;
	for (int i = 0; i < 3; i++)
	{
		perturbed = mid.texture_position;
		if (perturbed[i] < 0.5f)
		{
			perterubsign = -1.0;
			perturbed[i] -= texture_perturb;
		}
		else
		{
			perterubsign = 1.0;
			perturbed[i] += texture_perturb;
		}
		texturevalue=shaderTexture.Sample(SampleType, perturbed);
		texturenormal[i] = (texturevalue-mid.texture_value) / texture_perturb*perterubsign;
	}
	*/

	float A = shaderTexture.Load(int4(cube + uint3(0, 0, 0), 0)); //A=Ap, so declaring Ap is unnecessary.
	float Bp = shaderTexture.Load(int4(cube + uint3(1, 0, 0), 0));
	float Cp = shaderTexture.Load(int4(cube + uint3(0, 1, 0), 0));
	float Dp = shaderTexture.Load(int4(cube + uint3(1, 1, 0), 0));
	float Ep = shaderTexture.Load(int4(cube + uint3(0, 0, 1), 0));
	float Fp = shaderTexture.Load(int4(cube + uint3(1, 0, 1), 0));
	float Gp = shaderTexture.Load(int4(cube + uint3(0, 1, 1), 0));
	float Hp = shaderTexture.Load(int4(cube + uint3(1, 1, 1), 0));

	float3 texturenormal;
	float3 diffs;
	
	float pre0 = (A - Bp - Cp + Dp);
	float pre1= (-A + Bp + Cp - Dp + Ep - Fp - Gp + Hp);
	float pre2= (-A + Bp + Ep - Fp);
	float pre3= (-A + Cp + Ep - Gp);
	texturenormal.x = mid.texture_position.y*(pre0 + mid.texture_position.z*pre1) - (A - Bp) - mid.texture_position.z*pre2;
	texturenormal.y = mid.texture_position.x*(pre0 + mid.texture_position.z*pre1) - (A - Cp) - mid.texture_position.z*pre3;
	texturenormal.z = (-A + Ep) + mid.texture_position.x*(-pre2) + mid.texture_position.y*(-pre3) + mid.texture_position.x*mid.texture_position.y*pre1;

	//Calculate the world normal
	retval.world_normal = normalize(texturenormal);
	retval.world_normal = mul(retval.world_normal, textureToModel);
	retval.world_normal = mul(retval.world_normal, modelToWorld_normal);
	retval.world_normal = normalize(retval.world_normal);

	//Calculate the world position
	retval.world_position = (float4)(mid.texture_position, 1.0);
	retval.world_position = mul(retval.world_position, textureToModel);
	retval.world_position = mul(retval.world_position, modelToWorld);

	return retval;
}

ps_out main(PixelInputType input)
{
	ps_out retval;
	retval.depth = input.screen_position[2];
	
	//This is definitely correct
	//retval.color = float4(input.tex3D_position,1.0); //looking good
	//return retval;

	//Fixed in the vertex shader, working now.
	//retval.color = float4(input.ray_direction, 1.0);
	//return retval;

	//This works
	/*
	if (input.slice_orientation == (uint)0) { retval.color = float4(1.0, 0.0, 0.0, 1.0); }
	else if (input.slice_orientation == (uint)1) { retval.color = float4(0.0, 1.0, 0.0, 1.0); }
	else if (input.slice_orientation == (uint)2) { retval.color = float4(0.0, 0.0, 1.0,1.0); }
	else { retval.color = float4(1.0, 1.0, 1.0, 1.0); }
	return retval;
	*/

	//This works
	/*
	switch (input.slice_orientation)
	{
		case (uint)0:retval.color = float4(1.0,0.0,0.0,1.0); break;
		case (uint)1:retval.color = float4(0.0, 1.0, 0.0, 1.0); break;
		case (uint)2:retval.color = float4(0.0, 0.0, 1.0, 1.0); break;
		default:retval.color = float4(1.0, 1.0, 1.0, 1.0); break;
	}
	return retval;
	*/

	//Build a float array of coefficients to make rasterization more efficient
	uint3 rasterization_directions=uint3(0,0,0);
	bool rasterizing_positive[3];
	for (int i = 0; i < 3; i++)
	{
		float3 thispositive=float3(0,0,0);
		thispositive[i] = 1.0f;
		//If the dot product is negative (i.e. rasterizing in negative direction), make bool flase.
		//dot(thispositive, input.ray_direction)
		if (input.ray_direction[i] < 0.0f)
		{
			rasterization_directions[i] = (uint)0; //Rasterizing negative. Don't add a voxel index.
			rasterizing_positive[i] = false;
		}
		else
		{
			rasterization_directions[i] = (uint)1; //Rasterizing positive. Add a voxel index.
			rasterizing_positive[i] = true;
		}
	}

	//This is correct
	//retval.color = float4((float3)rasterization_directions, 1.0);
	//return retval;

	//This is also correct
	/*
	for (int n = 0; n < 3; n++)
	{
		if (rasterizing_positive[n]) { retval.color[n] = 1.0; }
	}
	retval.color[3] = 1.0;
	return retval;
	*/

	//For the 2x2x2 test texture3d, this works
	//retval.color = float4(texturespace_to_voxelspace(input.tex3D_position), 1.0);
	//return retval;

	uint3 current_cube = cube_from_intersection(input.slice_orientation,input.tex3D_position, rasterizing_positive);

	opt_point current_intersection=GetOptPoint(input.tex3D_position); //This is the initial value for current_intersection

	//Looking good! should just be all black for the 2x2x2 test texture3d
	//retval.color = float4((float3)current_cube,1.0);
	//return retval;

	ray_plane_solution next_intersections[3];
	float max_dim = sqrt(3); //this is the size of the texture from corner to corner in texturespace
	
	float min_len = maxfloat; //max float
	uint intersected_dimension = 3;
	for (int i = 0; i < 3; i++)
	{
		//K-tex is the ray direction in texturespace
		//s_tex is the starting position in texturespace

		//It looks like ray_plane_intersection result may not really be a texture3D position
		//(see below what is done with ray_plane_intersection results)

		next_intersections[i] = ray_plane_intersection(i, current_cube[i] + rasterization_directions[i], input.ray_direction, input.tex3D_position);
						
		if (next_intersections[i].exists)
		{
			//float3 delta = next_intersections_tex3D - input.tex3D_position;
			//float d = dot(delta,input.ray_direction);
			if (next_intersections[i].position[0]>0 && next_intersections[i].position[0]<min_len)
			{
				min_len = next_intersections[i].position[0];
				intersected_dimension = i;
			}
		}
	}

	//This is correct!
	opt_point next_intersection = GetOptPoint(input.tex3D_position + input.ray_direction*next_intersections[intersected_dimension].position[0]);
	//retval.color = float4(next_intersection.texture_position, 1.0);
	//retval.color = float4(current_intersection.texture_position, 1.0);
	//return retval;

	//Looks like texture is appropriately populated.
	//retval.color = float4(current_intersection.texture_value, current_intersection.texture_value, current_intersection.texture_value, 1.0f);
	//return retval;

	//This works!
	/*
	float l = length(tex_pos-input.tex3D_position); //for testing only
	float depth_traversed_fraction = l / max_dim;
	retval.color = float4(0, 0, 0, 1.0);
	switch (intersected_dimension)
	{
	case (uint)0:
		retval.color[0] = depth_traversed_fraction;
		break;
	case (uint)1:
		retval.color[1] = depth_traversed_fraction;
		break;
	case (uint)2:
		retval.color[2] = depth_traversed_fraction;
		break;
	}
	*/
	//Try this for now. This will handle most situations fairly well
	
	//Full frame on the emulator, this is about 2 fps
	//Removing "optimization" bumps this to 3-4 fps
	intersection_result isosurfaceint = Isosurface_Intersection_Analytical(current_cube, current_intersection.texture_position, next_intersection.texture_position);

	//Full frame on the emulator, this is about 4-5 fps
	//intersection_result isosurfaceint = Isosurface_Intersection_Numerical(current_cube, current_intersection, next_intersection);

	/*
	bool valid[3];
	float3 position;
	float3 normal[3];
	float4 testcol;
	*/
	
	/*
	if (isosurface_value < 0.0f)
	{
		retval.color = float4(0, 1, 0, 1);
		return retval;
	}
	else if (isosurface_value > 1.0f)
	{
		retval.color = float4(1, 0, 0, 1);
		return retval;
	}
	else if (isosurface_value == 0.5f)
	{
		retval.color = float4(0, 0, 1, 1);
		return retval;
	}
	else if (isosurface_value == 0.0f)
	{
		retval.color = float4(0, 0, 0, 1);
		return retval;
	}
	else if (isosurface_value >= 0.0f && isosurface_value<=1.0)
	{
		retval.color = float4(1, 1, 1, 1);
		return retval;
	}
	*/

	if (!isosurfaceint.valid)
	{
		clip(-1);
	}
	
	//float intensity = isosurfaceint.position[nearest_solution];
	//retval.color = float4(intensity, intensity, intensity, 1.0);
	//retval.depth = isosurfaceint.position[nearest_solution];
	//return retval;

	GetColorInputType colorfunctioninput;
	colorfunctioninput.world_normal = isosurfaceint.world_normal;
	colorfunctioninput.world_position = float4(isosurfaceint.world_position,1.0);
	colorfunctioninput.ray_direction = mul(input.ray_direction,textureToModel);
	colorfunctioninput.ray_direction = mul(input.ray_direction, modelToWorld_normal);

	//Invert the normal if it's not pointing toward the camera, ie the dot product is positive
	if (dot(colorfunctioninput.world_normal, colorfunctioninput.ray_direction) > 0)
	{
		colorfunctioninput.world_normal *= -1.0f;
	}

	//retval.color = normalize(mul(mul(colorfunctioninput.world_normal,worldToModel_normal),modelToTexture));
	//retval.color[3] = 1.0;
	retval.color = getcolor(colorfunctioninput);

	//retval.depth = maxfloat; // (colorfunctioninput.world_position[2] - cameraPositions[input.idx][2]); //this is incorrect...

	return retval;
}