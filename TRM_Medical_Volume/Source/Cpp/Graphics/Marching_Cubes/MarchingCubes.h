#pragma once

//#include <ppltasks.h>    // For create_task
 
#include <vector>
#include <map>
#include <list>
#include "MarchingCube.h"
#include "MarchingCubeDictionary.h"
#include "..\..\Common\TRM_utils.h"
#include "..\..\Medical_Volume\Medical_Texture3D.h"
#include "..\..\Graphics\Common\Mesh.h"
#include "..\..\Medical_Volume\Medical_Volume.h"
#include "MarchingCubeCalculator.h"
#include <thread>
#include "..\..\Graphics\Common\kdtree.h"

class MarchingCubes
{

public:
	struct Vertex_MC
	{
		XMFLOAT3 pos;
		XMFLOAT3 norm;
		//XMFLOAT4 col;
	};
	struct Vertex_MC_Fancy
	{
		XMFLOAT3 pos;
		XMFLOAT3 norm;
		XMFLOAT3 voxel_center;
		unsigned int creation_time;
	};

private:
	Mesh<Vertex_MC> resulting_mesh;
	Mesh<Vertex_MC_Fancy> fancy_mesh;
	unsigned long Convert_MCEdge_To_ID(Data_3D_Reference::Indices3D VoxelIndices, int EdgeIndex);
	void DefineEdgeContributions();

	std::vector<unsigned long> edge_contribution;
	unsigned int Voxels_Per_Row;
	unsigned int Voxels_Per_Slice;

	kdtree kdt;

public:
	MarchingCubes();
	~MarchingCubes();

	MarchingCubeCases::FullCase Build_bruteforce(ID3D11Device* dev, Medical_Volume* mv, float isosurface_value);
	void Build(ID3D11Device* dev, Medical_Volume* mv, float isosurface_value);
	void BuildFancy(ID3D11Device* dev, Medical_Volume* mv, float isosurface_value, unsigned int time_constant);
	//void BuildAsync(ID3D11Device * dev, Medical_Volume * mv, float isosurface_value);
	void Render(ID3D11DeviceContext* devContext, int indexedinstances);
	void RenderFancy(ID3D11DeviceContext* devContext, int indexedinstances);
	void Initialize_mcdict(std::string mcdict_filename);
	void Initialize_kdtree(Medical_Volume* mv, std::string filename);
	bool StillBuilding();

private:
	bool kdtree_initialized = false;
	bool continue_building = false;
	std::thread build_thread;
	//Concurrency::task<void> build_task;
	ID3D11Device* dev; 
	Medical_Volume* mv;  
	float isosurface_value;
	void Build_Background();
	void Build_Background_Fancy(unsigned int time_constant);
	void Join_Thread();
	
	void ProcessCubes_Background();
	std::mutex vertices_vector_mutex;
	std::mutex indices_vector_mutex;
	std::vector<unsigned long> indices;
	std::vector<Vertex_MC> vertices;
	std::map<unsigned int, unsigned int> index_vertex_dictionary; //key is the 

	struct BuildPerformance
	{
		unsigned int cubes_processed;
		unsigned int blank_cubes;
		std::string ToDebugString()
		{
			std::string retval="";
			retval += "Fraction of cubes that are blank=" + TRM_utils::tostring((float)blank_cubes / (float)cubes_processed);
			return retval;
		}
	};
	BuildPerformance bf;
	std::mutex performance_mutex;

	void ProcessCubes_Background_Fancy();
	std::mutex fancyvertices_vector_mutex;
	std::vector<Vertex_MC_Fancy> fancyvertices;
	std::vector<unsigned long> fancyindices;
};