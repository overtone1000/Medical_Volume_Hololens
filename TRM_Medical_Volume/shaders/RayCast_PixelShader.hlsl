////////////////////////////////////////////////////////////////////////////////
// Filename: texture.ps
////////////////////////////////////////////////////////////////////////////////

/////////////
// GLOBALS //
/////////////
#pragma pack_matrix( row_major )
//#pragma warning(disable:4000)

Texture3D shaderTexture0 : register(t0);
Texture3D shaderTexture1 : register(t1);
Texture3D shaderTexture2 : register(t2);
Texture3D shaderTexture3 : register(t3);
Texture3D shaderTexture4 : register(t4);
Texture3D shaderTexture5 : register(t5);
Texture3D shaderTexture6 : register(t6);
Texture3D shaderTexture7 : register(t7);

SamplerState SampleType;

// Don't forget get cbuffers of floats have to come in multiples of 4.
cbuffer ImageConstants : register(b0) 
{
	float WindowCenter;
	float WindowWidth;
	float isosurface_value;
	float EmptyBuffer2;
};

cbuffer TextureDepthArray : register(b1) 
{
	//float TextureDeepestIndex[16];
	float TextureDeepestIndex[8];
};

cbuffer TextureParameters : register(b2) 
{
	uint LastTextureIndex;
	uint Width;
	uint Height;
	uint Depth;
};

cbuffer LightBuffer : register(b3)
{
	float4 ambientColor;
    float4 diffuseColor[3];
    float3 lightDirection[3];
    //float padding1;
    //float padding2;
    //float padding3;
};

cbuffer MatrixBuffer : register(b4)
{
    matrix texture_to_real_transformmatrix;
    matrix real_to_texture_transformmatrix;
};

float SampleMultiTexture(float3 texcoord)
{
	
	int TextureIndex;
	float Slice;
	
	//Slice=texcoord[2]*TextureDeepestIndex[LastTextureIndex];
	
	//Slice (which is actually the index of the slice) now ranges from
	//0.5 to (LastTextureIndex)+0.5 so that the padded part of the first and last textures 
	//is accessible. So, slice = slice index + 0.5
	Slice=texcoord[2]*(1+TextureDeepestIndex[LastTextureIndex])-0.5;
	
			
	TextureIndex=-1;
	do
	{
	  TextureIndex+=1;
	} while( Slice > TextureDeepestIndex[TextureIndex] && TextureIndex<int(LastTextureIndex) );
			
	[call] switch(TextureIndex)
	{
		//The +0.5 in numerator and +1 in denominator correctly accounts for the
		//effective "padded" half voxel at each end of the array.
		case 0 : texcoord[2]=(Slice+0.5)/(TextureDeepestIndex[TextureIndex]+1);
		break;
		default : texcoord[2]=(Slice-TextureDeepestIndex[int(TextureIndex-1)]+0.5)/(TextureDeepestIndex[TextureIndex]-TextureDeepestIndex[int(TextureIndex-1)]+1);
		break;
	}

    //[call] switch( TextureIndex ) 
    switch( TextureIndex ) 
    {
	  case 0 : { return shaderTexture0.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 1 : { return shaderTexture1.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 2 : { return shaderTexture2.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 3 : { return shaderTexture3.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 4 : { return shaderTexture4.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 5 : { return shaderTexture5.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 6 : { return shaderTexture6.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  case 7 : { return shaderTexture7.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	  //case 8 : { return shaderTexture8.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 9 : { return shaderTexture9.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 10 : { return shaderTexture10.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 11 : { return shaderTexture11.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 12 : { return shaderTexture12.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 13 : { return shaderTexture13.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 14 : { return shaderTexture14.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  //case 15 : { return shaderTexture15.SampleLevel(SampleType, texcoord,0).x; }
	  //break;
	  default : { return shaderTexture0.SampleLevel(SampleType, texcoord,0).x; }
	  break;
	}
}

float3 real_to_texture(float3 realcoordinates, float normal){
	//If the vector is a normal, pass 0 to normal. If not, pass 1.
	float4 result=mul(float4(realcoordinates,normal), real_to_texture_transformmatrix);
	return float3(result.x,result.y,result.z);
}

float3 texture_to_real(float3 texturecoordinates, float normal){
//If the vector is a normal, pass 0 to normal. If not, pass 1.
	float4 result=mul(float4(texturecoordinates,normal), texture_to_real_transformmatrix);
	return float3(result.x,result.y,result.z);
}

float3 voxel_to_texture(uint3 voxel){
	float3 texcoord;
	texcoord[0] = (float(voxel[0])+0.5)/Width;
	texcoord[1] = (float(voxel[1])+0.5)/Height;
	texcoord[2] = (float(voxel[2])+0.5)/Depth;
	return texcoord;
}

float voxel_to_value(uint3 voxel, float3 coord){
	float3 texcoord;
	texcoord[0] = (float(voxel[0])+0.5+coord[0])/Width;
	texcoord[1] = (float(voxel[1])+0.5+coord[1])/Height;
	texcoord[2] = (float(voxel[2])+0.5+coord[2])/Depth;
	return SampleMultiTexture(texcoord);
}

float VoxelValue(uint3 voxel)
{
	float3 texcoord=voxel_to_texture(voxel);
	return SampleMultiTexture(texcoord);
}

struct cubicsolution
{
	bool valid[3];
	float3 solution;
	float3 normal[3];
	float4 testcol;
};

struct ps_out
{
	float4 color : SV_TARGET;
	float depth : SV_Depth;
};

//////////////
// TYPEDEFS //
//////////////
struct PixelInputType
{
    float4 sv_position : SV_POSITION; //for raytracing, don't use SV_POSITION as this transforms to pixel space.
    float4 position : POSITION;
	float4 color : COLOR;
	float3 normal : NORMAL;
};

struct ray_plane_solution
{
	float3 solution;
	bool exists;
};

// This provides the final color for a given point (the standard PixelShader code).
float4 getcolor(PixelInputType input, float3 K)
{
	float3 lightDir;
    float lightIntensity;
    float4 color_from_diffuse=float4(0,0,0,1);
    float4 color_from_specular=float4(0,0,0,1);
	
	float Shininess = 8;
	float4 SpecularColor=float4(1,1,1,1);
	float SpecularIntensity=0.5;
	
		
	// Set the default output color to the ambient light value for all pixels.
       
	for( uint i = 0;i <= 2; i++ ){  
	
		lightDir = normalize(lightDirection[i]);
		lightIntensity = saturate(dot(input.normal, -lightDir));
		color_from_diffuse += (diffuseColor[i] * lightIntensity);
	    
	    //method1	    
		//float3 r = normalize(2*dot(lightDir,input.normal)*input.normal-lightDir);
		//method2
		//float3 r = normalize(lightDir-input.normal);
		//float3 v = normalize(K);
		//method3
		float3 r=normalize(2*dot(input.normal,-lightDir)*input.normal+lightDir);
		color_from_specular+=SpecularIntensity*SpecularColor*pow(saturate(dot(r,normalize(K))),Shininess);
	}
	float4 finalcol=saturate(input.color*(ambientColor+color_from_diffuse+color_from_specular));
	finalcol[3]=input.color[3];//preserve alpha
	return finalcol;
}

float3x3 inverse(float3x3 input)
{
	float det;
	//det = input._11*(input._33*input._22-input._32*input._23)-input._21*(input._33*input._12-input._32*input._13)
	//	+input._31*(input._23*input._12-input._22*input._13);
	det=determinant(input);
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

		uint max_x = Width - (uint)1;
		uint max_y = Height - (uint)1;
		uint max_z = Depth - (uint)1;
		
		ray_plane_solution result;
				
		if(slice_orientation==1){ //Depth. Z-constant planes, Kqu is x, Kqw is y
			if(K_tex.z==0){result.exists=false;result.solution=float3(0,0,0);return result;}
			Sq=(voxel_to_texture(uint3(0,0,slice_index)));
			Kqu=(voxel_to_texture(uint3(max_x,0,slice_index)));
			Kqw=(voxel_to_texture(uint3(0, max_y,slice_index)));
		}
		if(slice_orientation==2){ //Width. X-constant planes, Kqu is y, Kqw is z
			if(K_tex.x==0){result.exists=false;result.solution=float3(0,0,0);return result;}
			Sq=(voxel_to_texture(uint3(slice_index,0,0)));
			Kqu=(voxel_to_texture(uint3(slice_index, max_y,0)));
			Kqw=(voxel_to_texture(uint3(slice_index,0, max_z)));
		}
		if(slice_orientation==3){ //Height. Y-constant planes, Kqu is x, Kqw is z
			if(K_tex.y==0){result.exists=false;result.solution=float3(0,0,0);return result;}
			Sq=(voxel_to_texture(uint3(0,slice_index,0)));
			Kqu=(voxel_to_texture(uint3(max_x,slice_index,0)));
			Kqw=(voxel_to_texture(uint3(0,slice_index, max_z)));
		}
				
		matrix <float, 3, 3> A = { -K_tex.x, Kqu.x-Sq.x, Kqw.x-Sq.x, // row 1
                                   -K_tex.y, Kqu.y-Sq.y, Kqw.y-Sq.y, // row 2
                                   -K_tex.z, Kqu.z-Sq.z, Kqw.z-Sq.z};
                                   
		matrix <float, 3, 1> B = { S_tex.x-Sq.x, S_tex.y-Sq.y, S_tex.z-Sq.z };
		
		float det=determinant(A);
				
		if( det != 0 )
		{
			result.exists = true;
			result.solution=mul(inverse(A),B);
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
	return M[0]+M[1]*t+M[2]*t*t+M[3]*t*t*t;
}

float first_d_cubic(float4 M, float t){
	return M[1]+2*M[2]*t+3*M[3]*t*t;
}

static float MaxVal=pow(10,11);

cubicsolution linear_solution(float4 M){
	cubicsolution result=(cubicsolution)0;
	if(!M[1]==0){
		result.valid[0]=true;
		result.solution[0]=-M[0]/M[1];
		result.testcol=float4(0.5,0.5,0.5,1);
	}
	return result;
}

cubicsolution quadratic_solution(float4 M){
	cubicsolution result=(cubicsolution)0;
	
	bool returnlinear=false;
	
	if(abs(M[1]/M[2])>pow(abs(MaxVal),0.5)){returnlinear=true;}
	if(abs(1/M[2])>pow(abs(MaxVal),0.5)){returnlinear=true;}
	
	if(returnlinear){
		result=linear_solution(M);
	}
	else{
		float delta=pow(M[1],float(2))-(4*M[2]*M[0]);
			
		if(delta==0){
			result.valid[0]=true;
			result.solution[0]=-M[1]/2/M[2];
			result.testcol=float4(0.75,0.75,0.75,1);
		}
		if(delta>0){
			result.valid[1]=true;
			result.valid[2]=true;
			delta=pow(delta,0.5);
			result.solution[1]=(-M[1]-delta)/2/M[2];
			result.solution[2]=(-M[1]+delta)/2/M[2];
			result.testcol=float4(0.75,0.75,0.75,1);
		}
	}
	
	//need to get rid of non-zero solutions...
	
	return result;
}

cubicsolution cubic_solution(float4 startM){
	cubicsolution result=(cubicsolution)0;
	
	float4 M={startM[0]/startM[3],startM[1]/startM[3],startM[2]/startM[3],1};
					
	float u=M[1]-pow(abs(M[2]),2)/3;
	float v=M[0]-M[2]*M[1]/3+2*sign(M[2])*pow(abs(M[2]),3)/27;
		
	float onethird=float(1)/float(3);
	
	if(abs(M[2])<(1/MaxVal) && abs(M[1])<(1/MaxVal)){
		result.valid[0]=true;
		result.solution[0]=sign(-M[0]/M[3])*pow(abs(-M[0]/M[3]),onethird);
	}
	else{
		bool returnquadratic=false;
		
		if(abs(M[2])>27*pow(abs(MaxVal),onethird) || abs(M[1])>MaxVal){returnquadratic=true;} //definitely needed
		if(abs(M[1])>MaxVal){returnquadratic=true;}
		if(abs(u)>3*pow(abs(MaxVal),onethird)){returnquadratic=true;} //not more sensitive than v, but keep. Maybe otbher cases...
		if(abs(v)>pow(abs(MaxVal),0.5)){returnquadratic=true;} //very specific but not 100% sensitive for the shallow angle problem. no sparkle
			
		
		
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
				result.testcol=float4(1,1,0,1);
			}
					
			if(j>0){
				result.valid[0]=true;
				result.testcol=float4(0.25,0.25,1,1);
				float w=pow(abs(j),0.5);
				if(v<0){
					result.solution[0]=pow(abs((w-v)/2),onethird)-(u/3)*pow(abs(2/(w-v)),onethird)-M[2]/3;
					//result.testcol=float4(0,0,1,1);
				}
				else{
					result.solution[0]=u/3*pow(abs(2/(w+v)),onethird)-pow(abs((w+v)/2),onethird)-M[2]/3;
					//result.testcol=float4(0,1,0,1);
				}
				//if(abs(M[2])>27*pow(MaxVal,onethird)){result.solution[0]=-M[2];result.testcol=float4(1,0,0,1);}
				//if(abs(v)>pow(MaxVal,0.5)){result.solution[0]=pow(abs(v),onethird);result.testcol=float4(1,0,0,1);}
				//if(abs(u)>((3/4)*pow(MaxVal,onethird))){result.solution[0]=(pow(4,onethird)*u/3);result.testcol=float4(1,0,0,1);}
				//Above three tests are from the source. In tested case, top two never occurred (likely solved quadratic or linear from other test) and third didn't work.
			}
			else{
				result.testcol=float4(0.5,0.5,1,1);
				float s=pow(abs(u/3),0.5); //positive by definition
				float t=-v/2/s/s/s;
				float k=acos(t)/3;
				
				//result.testcol=float4(1,0,0,1);
				
				result.valid[0]=true;
				result.valid[1]=true;
				result.valid[2]=true;
				result.solution[0]=2*s*cos(k)-M[2]/3;
				result.solution[1]=s*(-cos(k)+pow(3,0.5)*sin(k))-M[2]/3;
				result.solution[2]=s*(-cos(k)-pow(3,0.5)*sin(k))-M[2]/3;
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


cubicsolution Isosurface_Intersection(uint3 cube, float isosurface_value, float3 S_tex, float3 K_tex, float t_n, float t_f) //entry and exit are the points in real space where the cube is intersected by the ray
{
	cubicsolution result=(cubicsolution)0;	
	
	uint i;
			
	float3 S; float3 K; float3 origincorner;
	origincorner=voxel_to_texture(cube);
	K=K_tex*(t_f-t_n);
	S=(S_tex+K_tex*t_n)-origincorner;
	
	float3 cubespacevec={Width,Height,Depth};
	S=S*cubespacevec;
	K=K*cubespacevec;
			
	//if((S.x)>=0 && (S.y)>=0 && (S.z)>=0 && (S.x)<=1 && (S.y)<=1 && (S.z)<=1){result.valid[0]=true;}
	//if(((S+K).x)>=0 && ((S+K).y)>=0 && ((S+K).z)>=0 && ((S+K).x-1)<0 && ((S+K).y-1)<0 && ((S+K).z-1)<0){result.valid[2]=true;}
	//return result;
	
	//if((S.x)>=-0 && (S.y)>=-0 && (S.z)>=-0 && (S.x)<=1 && (S.y)<=1 && (S.z)<=1){result.valid[0]=true;}
	//if(((S+K).x)>=-0 && ((S+K).y)>=-0 && ((S+K).z)>=-0 && ((S+K).x)<=1 && ((S+K).y)<=1 && ((S+K).z)<=1){result.valid[2]=true;}
	//return result;
	//Above works. transforms at least fall in expected ranges.
			
	float A; float Bp; float Cp; float Dp; float Ep; float Fp; float Gp; float Hp;
	float B; float C; float D; float E; float F; float G; float H;
	static float4 M=(float4)0;
		
	A = VoxelValue(cube+uint3(0,0,0)); //A=Ap, so declaring Ap is unnecessary.
	Bp = VoxelValue(cube+uint3(1,0,0));
	Cp = VoxelValue(cube+uint3(0,1,0));
	Dp = VoxelValue(cube+uint3(1,1,0));
	Ep = VoxelValue(cube+uint3(0,0,1));
	Fp = VoxelValue(cube+uint3(1,0,1));
	Gp = VoxelValue(cube+uint3(0,1,1));
	Hp = VoxelValue(cube+uint3(1,1,1));
		
	B = -A+Ep;
	C = -A+Cp;
	D = A-Cp-Ep+Gp;
	E = -A+Bp;
	F = A-Bp-Ep+Fp;
	G = A-Bp-Cp+Dp;
	H = -A+Bp+Cp-Dp+Ep-Fp-Gp+Hp;
	
	bool indsums=false;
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
	M[0] = H*S.x*S.y*S.z+G*S.x*S.y+F*S.x*S.z+D*S.y*S.z+E*S.x+C*S.y+B*S.z+A-isosurface_value;
	M[1] = H*((K.x*S.y*S.z)+(K.y*S.x*S.z)+(K.z*S.x*S.y))+G*((K.x*S.y)+(K.y*S.x))+F*((K.x*S.z)+(K.z*S.x))+D*((K.y*S.z)+(K.z*S.y))+E*K.x+C*K.y+B*K.z;
	M[2] = H*((S.x*K.y*K.z)+(S.y*K.x*K.z)+(S.z*K.x*K.y))+G*(K.x*K.y)+F*(K.x*K.z)+D*(K.y*K.z);
	M[3] = H*K.x*K.y*K.z;
	}
	
	result=cubic_solution(M);
	
	//Finally, remove any invalid solutions.

		[unroll]for(i = 0;i <= 2; i++ )
		{  
			
			if(result.valid[i]){
			if(!(result.solution[i]>=-MaxVal && result.solution[i]<=MaxVal)){result.valid[i]=false;} //remove obviously incorrect solutions before optimizing valid solutions.
			
			result.solution[i]=optimize(M,result.solution[i]);
						
			if(!(result.solution[i]>=0 && result.solution[i]<=1)){result.valid[i]=false;}
				else{
				//go ahead and remove a solution if it's not less than 0.01.
				if(!(abs(cubicresult(M,result.solution[i]))<0.01)){result.valid[i]=false;}//result.testcol=float4(1,0,0,1);}
				
				
				//float testval2;
				//float testval3;
				//testval2=cubicresult(M,result.solution[i]);
				//testval3=voxel_to_value(uint3(0,0,0), S+K*result.solution[i])-isosurface_value;
				//if(!(abs(testval2-testval3)<0.05)){result.testcol=float4(1,0,0,1);} //This stays constant with respect to perspective. Looks like the cubic representation is very accurate with respect to the space.
				}
			}
			
			//If the result remains valid, it's most convenient to get the normal here as well.
			if(result.valid[i]){
				float3 sol;
				sol=S+K*result.solution[i];
				float3 diffs;
				float dx_dz;
				float dy_dz;
				diffs.x=sol.y*((A-Bp-Cp+Dp)+sol.z*(-A+Bp+Cp-Dp+Ep-Fp-Gp+Hp))-(A-Bp)-sol.z*(-A+Bp+Ep-Fp);
				diffs.y=sol.x*((A-Bp-Cp+Dp)+sol.z*(-A+Bp+Cp-Dp+Ep-Fp-Gp+Hp))-(A-Cp)-sol.z*(-A+Cp+Ep-Gp);
				diffs.z=(-A+Ep)+sol.x*(A-Bp-Ep+Fp)+sol.y*(A-Cp-Ep+Gp)+sol.x*sol.y*(-A+Bp+Cp-Dp+Ep-Fp-Gp+Hp);
				
				result.normal[i]=diffs;			
				//dx_dz=diffs.x/diffs.z;
				//dy_dz=diffs.x/diffs.z;
				//result.normal[i]=cross(float3(dx_dz,0,1),float3(0,dy_dz,1));
				
				if(dot(result.normal[i],K_tex)>0){result.normal[i]*=-1;}
				result.normal[i]=normalize(texture_to_real(result.normal[i],0));
			}
		}

	return result;
}

////////////////////////////////////////////////////////////////////////////////
// Pixel Shader
////////////////////////////////////////////////////////////////////////////////

ps_out main(PixelInputType input)
{	
	ps_out returnval=(ps_out)0;
	returnval.depth=0;
	
	float3 S;
	float3 K;
	
	float3 S_tex=(float3)0;
	float3 K_tex=(float3)0;
	
	K=input.normal;
	S=input.position.xyz;
	
	K_tex=real_to_texture(K,0);
	S_tex=real_to_texture(S,1);
	
	//real_to_texture and texture_to_real aren't translating appropriately
	
	//bool3 comp=(real_to_texture(S,1)==S);
	//if(comp[0] || comp[1] || comp[2]){return float4(1,0,0,1);}
	
	//float3 test={0,0,0};
	//float3 expected={0,0,0};
	//float4 result=float4(abs(real_to_texture(test,1)-expected),1);
	//return result;
	
    //remember that the final result is a float4, a color; the ray has to be traced first though
    	
	//will have to fill pixel input values to send to the function
	PixelInputType colorfunctioninput;
		
	//Pertaining to struct TexturePlaneConstants and the StructuredBuffer<TexturePlaneConstants> surfaces_transverse
	// Get the top three from the ray tracing algebra document.
	// "Slice" should be of the form (a,b) where a is the orientation (1=xy, 2=xz, 3=yz) and b is the slice index (base 0)
	// The calculated u and w that results from the solution for the intersection between the slice and the ray
	// plus the dot product of the ray and the slice's normal vector (get from cross product of <Kqu-Sq> and <Kqw-Sq>)
	// can be used to determine on which side of the plane the next voxel of interest will be.
	//If Sq is centered at voxel (0,0,0) and Kqu and Kqw are scaled to the dimensions of the voxels, the resulting u and w
	//Should be the remaining two voxel indices (the third being derived from the plane of interest as above)
	
	//Pertaining to thereafter...
	//Once the voxel of interest is known, the above can be discarded. 
	
	//Determine order of intersections of the slices.
	float4 intersectionsolution[2]; //t,u,w from Ray Tracing algebra; arbitrarily ranged at 1000 because arrays can't be changed dynamically
	
	//uint sliceindex;
	//sliceindex = 0;
	
	ray_plane_solution solution;
	float4 oldintersectionsolution;
	int buffer_index;
	int oldbufferindex;
		
	colorfunctioninput.color=float4(1,1,1,0);
	
	//solution=ray_plane_intersection(1,0,K,S);
	//if(solution.exists)
	//{
	//	if (solution.solution[1]>=0 && solution.solution[1]<=1 && solution.solution[2] >=0 && solution.solution[2] <= 1)
	//	{
	//		colorfunctioninput.color=input.color;
	//	}			
	//}
	
	ray_plane_solution solutions[6]={(ray_plane_solution)0,(ray_plane_solution)0,(ray_plane_solution)0,(ray_plane_solution)0,(ray_plane_solution)0,(ray_plane_solution)0};
	solutions[0]=ray_plane_intersection(1,0,K_tex,S_tex);
	solutions[1]=ray_plane_intersection(1,Depth-1,K_tex,S_tex);
	solutions[2]=ray_plane_intersection(2,0,K_tex,S_tex);
	solutions[3]=ray_plane_intersection(2,Width-1,K_tex,S_tex);
	solutions[4]=ray_plane_intersection(3,0,K_tex,S_tex);
	solutions[5]=ray_plane_intersection(3,Height-1,K_tex,S_tex);
	
	int nearsolution=-1;
	int farsolution=-1;
	
	for( uint i = 0;i <= 5; i++ )
	{  
		if(solutions[i].exists)
		{
			if (solutions[i].solution[1]>=0 && solutions[i].solution[1]<=1 && solutions[i].solution[2] >=0 && solutions[i].solution[2] <= 1)
			{
				if(nearsolution==-1){nearsolution=i; farsolution=i;}
				else
				{
					if(solutions[i].solution[0]<solutions[nearsolution].solution[0])
					{nearsolution=i;}
					else
					{farsolution=i;}
				}
			}
		}	
	}
		
	if(nearsolution==-1){returnval.color=float4(0,0,0,0);returnval.depth=1;return returnval;} //Discard anything that never intersected with a cube.
	
	//if(solutions[nearsolution].solution[0]<solutions[farsolution].solution[0]){return float4(1,0,0,1);}
	//return float4(0,1,0,1);
	//Works to here, checked with above
	
	//float4 testcolors[6];
	//testcolors[0] = float4(0.5,0,0,0.5);
	//testcolors[2] = float4(0,0.5,0,0.5);
	//testcolors[4] = float4(0,0,0.5,0.5);
	//testcolors[1] = float4(0.5,0,0,0.5);
	//testcolors[3] = float4(0,0.5,0,0.5);
	//testcolors[5] = float4(0,0,0.5,0.5);
	//float4 retcol=testcolors[nearsolution]+testcolors[farsolution];
	//return retcol;
	//retcol=float4(1,1,1,0);
	//retcol[3]=length(solutions[farsolution].solution[0]-solutions[nearsolution].solution[0])/pow(3*pow(0.5,2),0.5);
	//return retcol;
	//Works to here, checked with above
	
	cubicsolution isosurfaceint=(cubicsolution)0;
	uint3 cube;
		
	cube[0]=0;
	cube[1]=0;
	cube[2]=0;
		
	float4 testretcol=float4(0,0,0,0);
	//testretcol=float4(real_to_texture(solutions[farsolution].solution_real,1),0.5); //This works fine with both nearsolution and farsolution.

	//if(SampleMultiTexture(solutions[nearsolution].solution_texture)>=isosurface_value){testretcol+=float4(0,1,0,0.5);}
	//if(SampleMultiTexture(solutions[farsolution].solution_texture)>=isosurface_value){testretcol+=float4(0,0,1,0.5);}
	//return testretcol;
	//this works great!
	
	isosurfaceint = Isosurface_Intersection(cube, isosurface_value, S_tex, K_tex, solutions[nearsolution].solution[0],  solutions[farsolution].solution[0]); 
		
	colorfunctioninput.color=float4(0,0,0,1);
	
	float distance;
	distance=999999999;
	returnval.depth=0;
	uint bestsoln=-1;
	for(i = 0;i <= 2; i++ )
	{
		if(isosurfaceint.valid[i] && isosurfaceint.solution[i]<distance){
			distance=isosurfaceint.solution[i];
			bestsoln=i;
		}
		
	}
	if(bestsoln==-1){returnval.color=float4(0,0,0,0);returnval.depth=1;return returnval;}
	else{
	colorfunctioninput.color=input.color;
	colorfunctioninput.normal=isosurfaceint.normal[bestsoln];
	colorfunctioninput.position=input.position;
	returnval.color=getcolor(colorfunctioninput, K);
	returnval.depth=(1-distance)*solutions[nearsolution].solution[0]+distance*solutions[farsolution].solution[0]; //this gives the length along K_tex. This is in texture space, but K_tex should be scaled to be equal to camera-space unit vector in the z direction
	
	//return isosurfaceint.testcol;
	//return float4(colorfunctioninput.normal,1);
	//return float4(K,1);
	
    return returnval;
    }
}