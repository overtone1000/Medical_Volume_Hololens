#include "pch.h"
#include "MarchingCubes.h"

unsigned long MarchingCubes::Convert_MCEdge_To_ID(Data_3D_Reference::Indices3D VoxelIndices, int EdgeIndex)
{
	//It's an MCEdge but the edges are indexed by their "Home Voxel"
	//Using the marching cube labeling as in Marching Cube Indices.png,
	//If corner 0 is the home voxel, edges 0, 1, and 2 are associated with that home voxel.
	//So, there are 3 edges per voxel. Get the "VoxelID", multiply by three, and add this edge's index value
	//to get the edgeID

	return (VoxelIndices.indices[2] * Voxels_Per_Slice + VoxelIndices.indices[1] * Voxels_Per_Row + VoxelIndices.indices[0]) * 3 + edge_contribution[EdgeIndex];
}

void MarchingCubes::DefineEdgeContributions()
{
	//It's an MCEdge but the edges are indexed by their "Home Voxel"
	//Using the marching cube labeling as in Marching Cube Indices.png,
	//If corner 0 is the home voxel, edges 0, 1, and 2 are associated with that home voxel.
	//So, there are 3 edges per voxel. Get the "VoxelID", multiply by three, and add this edge's index value
	//to get the edgeID

//Dim ret() As ULong
	//ReDim ret(11)
	//Dim EdgeIndex As Integer, n As Integer
	//For n = 0 To 11

	//Dim ThisCube As New VoxelIndices(0, 0, 0)

	//12 possible edges
	edge_contribution.resize(12);
	int EdgeIndex;
	std::vector<int> ThisCube(3);
	for (int n = 0; n <= 11; n++)
	{
		ThisCube[0] = 0;
		ThisCube[1] = 0;
		ThisCube[2] = 0;
		switch (n)
		{
		case 0:
			EdgeIndex = 0;
			break;
		case 1:
			EdgeIndex = 1;
			break;
		case 2:
			EdgeIndex = 2;
			break;
		case 3:
			EdgeIndex = 1;
			ThisCube[0] = 1;
			break;
		case 4:
			EdgeIndex = 2;
			ThisCube[0] = 1;
			break;
		case 5:
			EdgeIndex = 0;
			ThisCube[1] = 1;
			break;
		case 6:
			EdgeIndex = 2;
			ThisCube[1] = 1;
			break;
		case 7:
			EdgeIndex = 2;
			ThisCube[1] = 1;
			ThisCube[0] = 1;
			break;
		case 8:
			EdgeIndex = 0;
			ThisCube[2] = 1;
			break;
		case 9:
			EdgeIndex = 1;
			ThisCube[2] = 1;
			break;
		case 10:
			EdgeIndex = 1;
			ThisCube[0] = 1;
			ThisCube[2] = 1;
			break;
		case 11:
			EdgeIndex = 0;
			ThisCube[1] = 1;
			ThisCube[2] = 1;
			break;
		}
		edge_contribution[n] = (ThisCube[2] * Voxels_Per_Slice + ThisCube[1] * Voxels_Per_Row + ThisCube[0]) * 3 + EdgeIndex;
	}
}

MarchingCubes::MarchingCubes() :
	resulting_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_BACK),
	fancy_mesh(D3D_PRIMITIVE_TOPOLOGY::D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST, D3D11_CULL_NONE)
{
}

MarchingCubes::~MarchingCubes()
{
	Join_Thread();
	resulting_mesh.Release();
}

MarchingCubeCases::FullCase MarchingCubes::Build_bruteforce(ID3D11Device * dev, Medical_Volume * mv, float isosurface_value)
{
	//Brute force iteration through the whole study
	MarchingCubeCases::FullCase retval;

	//TRM::Output::debug("Building marching cubes.");
	resulting_mesh.Clear();

	//Define these two private variables once for the threads
	Voxels_Per_Row = mv->GetTexture()->volumedata.width; //Don't subtract one here. Have to allow it to skip some indices that aren't real. THIS HAS BEEN CONFIRMED.
	Voxels_Per_Slice = (mv->GetTexture()->volumedata.height)*Voxels_Per_Row; //Don't subtract one here. Have to allow it to skip some indices that aren't real. THIS HAS BEEN CONFIRMED.

	DefineEdgeContributions(); //dependent on study size, so this has to happen after voxels_per_row and voxels_per_slice are defined

	indices.clear();
	vertices.clear();
	index_vertex_dictionary.clear(); //key is the 

	//float percentofcubes_eliminated = 100.0*( 1.0-(float)cubes.size() / (float)(data->CubeStudyPitch()));

	TRM::Time::stopwatch sw_update;
	unsigned int update_interval = 3000;
	sw_update.start();

	unsigned int thiscubeindex;
	Data_3D_Reference::Indices3D i3D;

	MarchingCube thiscube;
	MarchingCubeCalculator mc_calculator;

	for (i3D.indices[2] = 0; i3D.indices[2] < (mv->GetTexture()->volumedata.depth - 1); i3D.indices[2]++)
	{
		//TRM::Output::debug("Z = " + TRM::Strings::tostring(i3D.z()));
		for (i3D.indices[1] = 0; i3D.indices[1] < (mv->GetTexture()->volumedata.height - 1); i3D.indices[1]++)
		{
			//TRM::Output::debug("Y = " + TRM::Strings::tostring(y));
			for (i3D.indices[0] = 0; i3D.indices[0] < (mv->GetTexture()->volumedata.width - 1); i3D.indices[0]++)
			{

				//TRM::Output::debug("X = " + TRM::Strings::tostring(x));
				thiscube.Clear();

				//base_index = z*slice_byte_pitch + y*row_byte_pitch + x;

				mc_calculator.cube_values = mv->GetTexture()->volumedata.GetCube(i3D);

				for (int n = 0; n < 8; n++)
				{
					thiscube.corner_values[n] = mc_calculator.cube_values.corners[n] > isosurface_value;
				}

				MarchingCube dictionary_case_base = MarchingCubeDictionary::dictionary_base[thiscube.PrimaryFlag()];


				//TRM::Output::debug("Base case " + TRM::Strings::tostring(dictionary_case_base.case_base));

				for (int m = 0; m <= 5; m++)
				{
					if (dictionary_case_base.saddles_to_check[m])
					{
						thiscube.saddle_values[m] = mc_calculator.FaceSaddle_IsSolid(m, isosurface_value);
					}
					else
					{
						thiscube.saddle_values[m] = false;
					}
				}

				if (dictionary_case_base.saddles_to_check[6] || dictionary_case_base.saddles_to_check[7])
				{
					thiscube.EncodeInternalSaddle(mc_calculator.InternalSaddle_Bits(isosurface_value));
				}
				else
				{
					thiscube.saddle_values[6] = false;
					thiscube.saddle_values[7] = false;
				}

				//Saddle_values fully populated now. Find out wha tthe full case is.
				MarchingCube dictionary_case_full = MarchingCubeDictionary::dictionary_full[thiscube.TertiaryFlag()];
				std::bitset<12> vert_used = dictionary_case_full.vertices_used();

				TRM::Output::debug("Base case " + MarchingCubeCases::BaseCase_ToString(dictionary_case_full.case_base) +
					", Full case " + MarchingCubeCases::FullCase_ToString(dictionary_case_full.case_full));
				retval = dictionary_case_full.case_full;

				if (!vert_used.none()) //If there are any triangles to render...
				{
					if (dictionary_case_full.case_full == MarchingCubeCases::FullCase::Other_0)
					{
						TRM::Output::debug("Unknown case");
					}

					unsigned long this_vertex_ID;

					//Dim VertUsedFlag As UShort = MC_Dictionary.Full_VerticesUsed(thiscube.TertiaryFlag)//
					//Dim short_index_list(11) As UInteger
					//Dim thisvert As Vertex_Position3_Color4_Normal3, thisvert_ID As ULong
					//Dim this_vertex_key As UInteger

					int short_index_list[12]; //Saves lots of searches through the map to store the vertex_IDs

					for (int m = 0; m < vert_used.size(); m++)
					{
						if (vert_used[m])
						{
							//std::vector<unsigned int> MC_VI = { (unsigned int)x,(unsigned int)y,(unsigned int)z };
							this_vertex_ID = Convert_MCEdge_To_ID(i3D, m);

							auto check = index_vertex_dictionary.find(this_vertex_ID);

							if (check == index_vertex_dictionary.end()) //could this be sped up by using a bitset representing all the vertices in the study?
							{
								TRM::Output::debug("Key " + TRM::Strings::tostring(this_vertex_ID) + " not found.");
								Vertex_MC thisvert;
								//thisvert.col = XMFLOAT4(1, 1, 1, 1);
								thisvert.pos = XMFLOAT3(i3D.x(), i3D.y(), i3D.z());
								thisvert.pos = TRM::DXMathHelper::xmfloat3_component_add(thisvert.pos, mc_calculator.EdgeLocation(m, isosurface_value));
								//thisvert.pos = mv->Voxelspace_to_Modelspace(thisvert.pos);
								thisvert.pos = mv->model->Voxelspace_to_Texturespace(thisvert.pos);
								thisvert.pos = mv->model->Texturespace_to_Modelspace(thisvert.pos);
								thisvert.norm = mv->model->Texturespace_to_Modelspace(mc_calculator.EdgeNormal(m, isosurface_value));



								index_vertex_dictionary[this_vertex_ID] = vertices.size();
								short_index_list[m] = vertices.size();

								vertices.push_back(thisvert);

								//thisvert.col = XMFLOAT4(1, 0, 0, 1);
								vertices.push_back(thisvert); //Add a red "back" vertex

								//TRM::Output::debug("Vertex added: " + TRM::Strings::tostring(thisvert.pos.x) + ", " + TRM::Strings::tostring(thisvert.pos.y) + ", " + TRM::Strings::tostring(thisvert.pos.z) + "; total vertices = " + TRM::Strings::tostring(vertices.size()));
							}
							else
							{
								TRM::Output::debug("Key " + TRM::Strings::tostring(this_vertex_ID) + " found. Using index already saved, which is " + TRM::Strings::tostring(check->second));
								short_index_list[m] = check->second;
							}
						}
					}


					for (auto it = dictionary_case_full.triangles.begin(); it != dictionary_case_full.triangles.end(); it++)
					{
						int i = short_index_list[*it];
						indices.push_back(i);
						//TRM::Output::debug("Index added: " + TRM::Strings::tostring(i));
					}

					TRM::Output::debug("Updating mesh with " + TRM::Strings::tostring(indices.size() / 3) + " triangles:");
					std::string trianglestring = "From indices:";
					for (auto it = indices.begin(); it != indices.end(); it++)
					{
						trianglestring += TRM::Strings::tostring(*it) + ",";
					}
					TRM::Output::debug(trianglestring);
					trianglestring = "From dictionary:";
					for (auto it = dictionary_case_full.triangles.begin(); it != dictionary_case_full.triangles.end(); it++)
					{
						trianglestring += TRM::Strings::tostring(*it) + ",";
					}
					TRM::Output::debug(trianglestring);

					for (auto it = dictionary_case_full.triangles.rbegin(); it != dictionary_case_full.triangles.rend(); it++)
					{
						int i = short_index_list[*it];
						indices.push_back(i + 1); //The red "back" vertices
						//TRM::Output::debug("Index added: " + TRM::Strings::tostring(i));
					}
				}


			}//Closes x loop
		}//closes y loop
	}//Closes z loop

	resulting_mesh.Update(dev, vertices, indices);
	return retval;
}

void MarchingCubes::Build(ID3D11Device* dev, Medical_Volume* mv, float isosurface_value)
{
	//continue_building = false;
	//build_thread.join();
	if (!kdtree_initialized)
	{
		TRM::Output::debug("kdtree not initialized");
		return;
	}

	Join_Thread();

	this->dev = dev;
	this->mv = mv;
	this->isosurface_value = isosurface_value;

	continue_building = true;

	build_thread = std::thread(&MarchingCubes::Build_Background, this);
}

void MarchingCubes::BuildFancy(ID3D11Device * dev, Medical_Volume * mv, float isosurface_value, unsigned int time_constant)
{
	//continue_building = false;
	//build_thread.join();
	if (!kdtree_initialized)
	{
		TRM::Output::debug("kdtree not initialized");
		return;
	}

	Join_Thread();

	this->dev = dev;
	this->mv = mv;
	this->isosurface_value = isosurface_value;

	continue_building = true;

	build_thread = std::thread(&MarchingCubes::Build_Background_Fancy, this, time_constant);
}

/*
void MarchingCubes::BuildAsync(ID3D11Device* dev, Medical_Volume* mv, float isosurface_value)
{
	this->dev = dev;
	this->mv = mv;
	this->isosurface_value = isosurface_value;

	continue_building = false;
	TRM::Output::debug("Starting asynchronous build.");
	build_task = build_task.then([this]()
	{
		TRM::Output::debug("Asynchronous build initiated.");
		continue_building = true;
		Build_Background();
	});

	//build_thread = std::thread(&MarchingCubes::Build_Background, this);
}
*/


void MarchingCubes::Render(ID3D11DeviceContext * devContext, int indexedinstances)
{
	resulting_mesh.Render(devContext, indexedinstances);
}

void MarchingCubes::RenderFancy(ID3D11DeviceContext * devContext, int indexedinstances)
{
	fancy_mesh.Render(devContext, indexedinstances);
}

void MarchingCubes::Initialize_mcdict(std::string mcdict_filename)
{
	TRM::Output::debug("Initializing MarchingCubes instance.");
	if (!MarchingCubeDictionary::Load(mcdict_filename))
	{
		TRM::Output::debug("Marching Cube Dictionary load failed. Building.");
		MarchingCubeDictionary::Build();
		if (MarchingCubeDictionary::Save(mcdict_filename))
		{
			TRM::Output::debug("Marching Cube Dictionary save succeeded.");
		}
		else
		{
			TRM::Output::debug("Marching Cube Dictionary save failed.");
		}
	}
	else
	{
		TRM::Output::debug("Marching Cube Dictionary loaded from file.");
	}
}

void MarchingCubes::Initialize_kdtree(Medical_Volume * mv, std::string filename)
{
	kdt.ReadFromFile(filename);
	kdtree_initialized = true;
}

bool MarchingCubes::StillBuilding()
{
	return continue_building;
}

void MarchingCubes::Build_Background()
{
	/*
	TRM::Output::debug("Building test shape.");

	std::vector<unsigned long> testindices;
	std::vector<Vertex_MC> testvertices;

	Vertex_MC vert;
	vert.col = XMFLOAT4(1, 0, 0, 1);
	vert.norm = XMFLOAT3(1, 0, 0);
	vert.pos = mv->Texturespace_to_Modelspace(XMFLOAT3(0, 0, 0));
	testvertices.push_back(vert);
	vert.pos = mv->Texturespace_to_Modelspace(XMFLOAT3(1, 0, 0));
	testvertices.push_back(vert);
	vert.pos = mv->Texturespace_to_Modelspace(XMFLOAT3(1, 1, 1));
	testvertices.push_back(vert);

	testindices.push_back(0);
	testindices.push_back(1);
	testindices.push_back(2);
	testindices.push_back(0);
	testindices.push_back(2);
	testindices.push_back(1);

	resulting_mesh.Clear();
	resulting_mesh.Update(dev, testvertices, testindices);

	return;
	*/

	TRM::Output::debug("Building marching cubes.");
	resulting_mesh.Clear();

	TRM::Time::stopwatch sw_buildtime;
	sw_buildtime.start();

	//Define these two private variables once for the threads
	Voxels_Per_Row = mv->GetTexture()->volumedata.width; //Don't subtract one here. Have to allow it to skip some indices that aren't real. THIS HAS BEEN CONFIRMED.
	Voxels_Per_Slice = (mv->GetTexture()->volumedata.height)*Voxels_Per_Row; //Don't subtract one here. Have to allow it to skip some indices that aren't real. THIS HAS BEEN CONFIRMED.

	DefineEdgeContributions(); //dependent on study size, so this has to happen after voxels_per_row and voxels_per_slice are defined

	indices.clear();
	vertices.clear();
	index_vertex_dictionary.clear(); //key is the 

	//int mc_count = (data->width - 1)*(data->height - 1)*(data->depth - 1);

	//int base_index = 0;

	//Data_3D_Reference::Indices3D i3D;

	//sw_kdtree.start();
	//std::vector<unsigned int> cubes = kdt.FindLeaves(this->isosurface_value);
	//sw_kdtree.stop();

	kdt.StartLeafFind(this->isosurface_value);

	std::vector<std::thread*> threads;
	for (int n = 0; n < 8; n++)
	{
		threads.push_back(new std::thread(&MarchingCubes::ProcessCubes_Background, this));
	}

	//float percentofcubes_eliminated = 100.0*( 1.0-(float)cubes.size() / (float)(data->CubeStudyPitch()));

	TRM::Time::stopwatch sw_update;
	unsigned int update_interval = 10000;
	sw_update.start();

	unsigned int thiscubeindex;
	while (kdt.LeavesRemain())
	{
		//Exit thread if flag is changed
		if (!continue_building) {
			TRM::Output::debug("Exit flag triggered.");
			kdt.StopLeafFind();
			return;
		}

		if (sw_update.elapsed() > update_interval)
		{
			//sw_bufferupdating.start();
			vertices_vector_mutex.lock();
			indices_vector_mutex.lock();
			resulting_mesh.Update(dev, vertices, indices);
			indices_vector_mutex.unlock();
			vertices_vector_mutex.unlock();
			//sw_bufferupdating.stop();

			std::string debugstring;
			debugstring = "Mesh updated with " + TRM::Strings::tostring(vertices.size()) + " vertices and " + TRM::Strings::tostring(indices.size()) + "indices.";
			/*
			debugstring += "\n" + TRM::Strings::tostring(sw_loading.elapsed()) + " loading time.";
			debugstring += "\n" + TRM::Strings::tostring(sw_baseanalysis.elapsed()) + " base analysis time.";
			debugstring += "\n   " + TRM::Strings::tostring(sw_baseanalysis_dictionarycall.elapsed()) + " base analysis dictionary call.";
			debugstring += "\n   " + TRM::Strings::tostring(sw_baseanalysis_facesaddles.elapsed()) + " base analysis face saddles call.";
			debugstring += "\n   " + TRM::Strings::tostring(sw_baseanalysis_internalsaddles.elapsed()) + " base analysis internal saddles call.";
			debugstring += "\n" + TRM::Strings::tostring(sw_fullanalysis.elapsed()) + " full analysis time.";
			debugstring += "\n   " + TRM::Strings::tostring(sw_fullanalysis_dictionarycall.elapsed()) + " full analysis dictionary call.";
			debugstring += "\n   " + TRM::Strings::tostring(sw_fullanalysis_vertexcalcs.elapsed()) + " full analysis vertex calcs.";
			debugstring += "\n      " + TRM::Strings::tostring(sw_fullanalysis_transforms.elapsed()) + " transforms.";
			debugstring += "\n      " + TRM::Strings::tostring(sw_fullanalysis_indexlookup.elapsed()) + " index lookup.";
			debugstring += "\n      " + TRM::Strings::tostring(sw_fullanalysis_indexinsert.elapsed()) + " index insert.";
			debugstring += "\n" + TRM::Strings::tostring(sw_bufferupdating.elapsed()) + " buffer updating time.";
			*/
			TRM::Output::debug(debugstring);

			sw_update.reset();
		}
		else
		{
			std::this_thread::yield();
		}
	} //close while kdt.LeavesRemain() loop

	for (auto it = threads.begin(); it != threads.end(); it++)
	{
		(*it)->join();
	}

	//Trying to avoid the hanging bad vertices by locking the mutices before the last mesh update.
	vertices_vector_mutex.lock();
	indices_vector_mutex.lock();
	resulting_mesh.Update(dev, vertices, indices);
	indices_vector_mutex.unlock();
	vertices_vector_mutex.unlock();

	for (auto it = threads.begin(); it != threads.end(); it++)
	{
		delete *it;
	}

	sw_buildtime.stop();

	TRM::Output::debug("Mesh building finished in " + TRM::Strings::tostring(((float)sw_buildtime.elapsed()) / 1000.0) + " seconds.");

	continue_building = false;
}

void MarchingCubes::Build_Background_Fancy(unsigned int time_constant)
{
	TRM::Output::debug("Building fancy marching cubes.");
	resulting_mesh.Clear();

	//Define these two private variables once for the threads
	Voxels_Per_Row = mv->GetTexture()->volumedata.width; //Don't subtract one here. Have to allow it to skip some indices that aren't real. THIS HAS BEEN CONFIRMED.
	Voxels_Per_Slice = (mv->GetTexture()->volumedata.height)*Voxels_Per_Row; //Don't subtract one here. Have to allow it to skip some indices that aren't real. THIS HAS BEEN CONFIRMED.

	DefineEdgeContributions(); //dependent on study size, so this has to happen after voxels_per_row and voxels_per_slice are defined

	indices.clear();
	vertices.clear();
	index_vertex_dictionary.clear(); //key is the 

	kdt.StartLeafFind(this->isosurface_value);

	std::vector<std::thread*> threads;
	for (int n = 0; n < 8; n++)
	{
		threads.push_back(new std::thread(&MarchingCubes::ProcessCubes_Background_Fancy, this));
	}

	//float percentofcubes_eliminated = 100.0*( 1.0-(float)cubes.size() / (float)(data->CubeStudyPitch()));

	//TRM::Time::stopwatch sw_dequeue;
	//TRM::Time::stopwatch sw_addfromdequeue;
	//TRM::Time::stopwatch sw_trim;
	//TRM::Time::stopwatch sw_indexupdate;
	TRM::Time::stopwatch sw_bufferupdating;

	TRM::Time::stopwatch sw_update;
	unsigned int update_interval = time_constant/4;
	sw_update.start();

	TRM::Time::stopwatch sw_buildtime;
	sw_buildtime.start();

	unsigned int thiscubeindex;
	while (kdt.LeavesRemain())
	{
		//TRM::Output::debug("1. Clean up mesh in the end with a normal mesh, no fancy");
		//TRM::Output::debug("2. Use a bigger time constant and then decrease update frequency. Half the time was updating the buffers.");
		//TRM::Output::debug("3. Remember to get rid of stopwatches");

		//Exit thread if flag is changed
		if (!continue_building) {
			TRM::Output::debug("Exit flag triggered.");
			kdt.StopLeafFind();
			return;
		}

		if (sw_update.elapsed() > update_interval)
		{
			unsigned int currentmillis = TRM::Time::millis();
		
			//This is less efficient with memory but should be faster...
			sw_bufferupdating.start();
			fancyvertices_vector_mutex.lock();
			indices_vector_mutex.lock();
			//resulting_mesh.Update(dev, vertices, indices);
			std::vector<Vertex_MC_Fancy> tempfancyvertices = std::vector<Vertex_MC_Fancy>(fancyvertices);
			std::vector<unsigned long> tempfancyindices= std::vector<unsigned long>(fancyindices);
			indices_vector_mutex.unlock();
			fancyvertices_vector_mutex.unlock();
			sw_bufferupdating.stop();

			TRM::Output::debug("Updating fancy mesh with "
				+ TRM::Strings::tostring(tempfancyvertices.size()) + "vertices and "
				+ TRM::Strings::tostring(tempfancyindices.size()) + " indices");
			TRM::Output::debug(bf.ToDebugString());
			fancy_mesh.Update(dev, tempfancyvertices, tempfancyindices);

			std::string debugstring;
			debugstring = "Mesh updated with " + TRM::Strings::tostring(vertices.size()) + " vertices and " + TRM::Strings::tostring(indices.size()) + "indices.";
			debugstring += '\n';
			//debugstring += TRM::Strings::tostring(sw_dequeue.elapsed()) + " for dequeue.\n";
			//debugstring += TRM::Strings::tostring(sw_addfromdequeue.elapsed()) + " for add from dequeue.\n";
			//debugstring += TRM::Strings::tostring(sw_trim.elapsed()) + " for trim.\n";
			//debugstring += TRM::Strings::tostring(sw_indexupdate.elapsed()) + " for index update.\n";
			debugstring += TRM::Strings::tostring(sw_bufferupdating.elapsed()) + " for buffer update.\n";

			TRM::Output::debug(debugstring);

			sw_update.reset();
		}
		else
		{
			std::this_thread::yield();
		}
	} //close while kdt.LeavesRemain() loop

	for (auto it = threads.begin(); it != threads.end(); it++)
	{
		(*it)->join();
	}

	//Trying to avoid the hanging bad vertices by locking the mutices before the last mesh update.
	vertices_vector_mutex.lock();
	indices_vector_mutex.lock();
	TRM::Output::debug("Final fancy mesh update.");
	fancy_mesh.Update(dev, fancyvertices, fancyindices);
	while (fancyvertices.rbegin()->creation_time + time_constant > TRM::Time::millis())
	{
		TRM::Output::debug("Waiting for fancy mesh to finish.");
		using namespace std::chrono_literals;
		std::this_thread::sleep_for(1s);
	}
	fancyvertices.clear();
	fancyindices.clear();
	TRM::Output::debug("Normal mesh update.");
	resulting_mesh.Update(dev, vertices, indices);
	fancy_mesh.Clear();
	indices_vector_mutex.unlock();
	vertices_vector_mutex.unlock();

	for (auto it = threads.begin(); it != threads.end(); it++)
	{
		delete *it;
	}

	sw_buildtime.stop();

	TRM::Output::debug("Mesh building finished in " + TRM::Strings::tostring(((float)sw_buildtime.elapsed()) / 1000.0) + " seconds.");

	continue_building = false;
}


void MarchingCubes::Join_Thread()
{
	continue_building = false;
	//build_thread.detach();
	if (build_thread.joinable())
	{
		TRM::Output::debug("Joining thread.");
		build_thread.join();
		TRM::Output::debug("Thread joined.");
	}
	else
	{
		TRM::Output::debug("Thread not joinable.");
	}
}

void MarchingCubes::ProcessCubes_Background()
{
	unsigned int thiscubeindex;
	MarchingCube thiscube;
	MarchingCubeCalculator mc_calculator;

	while (kdt.LeavesRemain())
	{
		//Exit thread if flag is changed
		if (!continue_building) {
			return;
		}

		if (kdt.TryGetLeaf(&thiscubeindex))
		{
			//TRM::Output::debug("Cube index " + TRM::Strings::tostring(thiscubeindex) + " received.");

			//TRM::Output::debug("X = " + TRM::Strings::tostring(x));
			thiscube.Clear();

			//base_index = z*slice_byte_pitch + y*row_byte_pitch + x;

			mc_calculator.cube_values = mv->GetTexture()->volumedata.GetCube(thiscubeindex);

			for (int n = 0; n < 8; n++)
			{
				thiscube.corner_values[n] = mc_calculator.cube_values.corners[n] > isosurface_value;
			}

			auto tempbase = MarchingCubeDictionary::dictionary_base.find(thiscube.PrimaryFlag());
			MarchingCube dictionary_case_base;
			if (tempbase != MarchingCubeDictionary::dictionary_base.end())
			{
				dictionary_case_base = tempbase->second;
			}

			//TRM::Output::debug("Base case " + TRM::Strings::tostring(dictionary_case_base.case_base));

			for (int m = 0; m <= 5; m++)
			{
				if (dictionary_case_base.saddles_to_check[m])
				{
					thiscube.saddle_values[m] = mc_calculator.FaceSaddle_IsSolid(m, isosurface_value);
				}
				else
				{
					thiscube.saddle_values[m] = false;
				}
			}

			if (dictionary_case_base.saddles_to_check[6] || dictionary_case_base.saddles_to_check[7])
			{
				thiscube.EncodeInternalSaddle(mc_calculator.InternalSaddle_Bits(isosurface_value));
			}
			else
			{
				thiscube.saddle_values[6] = false;
				thiscube.saddle_values[7] = false;
			}

			//Saddle_values fully populated now. Find out wha tthe full case is.
			auto tempfull = MarchingCubeDictionary::dictionary_full.find(thiscube.TertiaryFlag());
			MarchingCube dictionary_case_full;
			if (tempfull != MarchingCubeDictionary::dictionary_full.end())
			{
				dictionary_case_full = tempfull->second;
			}
			std::bitset<12> vert_used = dictionary_case_full.vertices_used();

			//TRM::Output::debug("Full case " + TRM::Strings::tostring(dictionary_case_full.case_base));

			if (!vert_used.none()) //If there are any triangles to render...
			{
				if (dictionary_case_full.case_full == MarchingCubeCases::FullCase::Other_0)
				{
					TRM::Output::debug("Unknown case");
				}

				unsigned long this_vertex_ID;

				//Dim VertUsedFlag As UShort = MC_Dictionary.Full_VerticesUsed(thiscube.TertiaryFlag)//
				//Dim short_index_list(11) As UInteger
				//Dim thisvert As Vertex_Position3_Color4_Normal3, thisvert_ID As ULong
				//Dim this_vertex_key As UInteger

				int short_index_list[12]; //Saves lots of searches through the map to store the vertex_IDs

				Data_3D_Reference::Indices3D i3D = mv->GetTexture()->volumedata.CubeIndex1D_to_Indices3D(thiscubeindex);

				Vertex_MC dummyvert;
				//dummyvert.col = XMFLOAT4(0, 0, 0, 0);
				dummyvert.pos = XMFLOAT3(i3D.x(), i3D.y(), i3D.z());
				dummyvert.pos = mv->model->Voxelspace_to_Texturespace(dummyvert.pos);
				dummyvert.pos = mv->model->Texturespace_to_Modelspace(dummyvert.pos);
				dummyvert.norm = XMFLOAT3(0, 0, 1);

				for (int m = 0; m < vert_used.size(); m++)
				{
					if (vert_used[m])
					{
						//std::vector<unsigned int> MC_VI = { (unsigned int)x,(unsigned int)y,(unsigned int)z };
						this_vertex_ID = Convert_MCEdge_To_ID(i3D, m);
						//TRM::Output::debug("This vertex ID = " + TRM::Strings::tostring(this_vertex_ID));
						bool need_to_define_vertex = false;
						vertices_vector_mutex.lock();
						auto check = index_vertex_dictionary.find(this_vertex_ID);
						unsigned int this_vertex_bufferindex = 0;
						if (check == index_vertex_dictionary.end())
						{
							//TRM::Output::debug("Vertex " + TRM::Strings::tostring(this_vertex_bufferindex) + " being created.");
							//TRM::Output::debug("Buffer index = " + TRM::Strings::tostring(this_vertex_bufferindex));
							//if the vertex is not yet defined, this thread will define it. claim the dictionary spot and the vertices spot.							
							need_to_define_vertex = true;
							this_vertex_bufferindex = vertices.size();
							index_vertex_dictionary[this_vertex_ID] = this_vertex_bufferindex; //define it in the dictionary

							vertices.push_back(dummyvert); //Push an empty Vertex_MC into the vector. ReleaseResources the mutex then replace the Vertex_MC later after it's calculated.
						}
						else
						{
							this_vertex_bufferindex = check->second; //if check isn't the end of the iterator, the map contains this key already
							//TRM::Output::debug("Vertex " + TRM::Strings::tostring(this_vertex_bufferindex) + " already defined.");
						}
						vertices_vector_mutex.unlock();

						if (need_to_define_vertex) //could this be sped up by using a bitset representing all the vertices in the study?
						{
							Vertex_MC thisvert;
							//thisvert.col = XMFLOAT4(1, 1, 1, 1);
							thisvert.pos = XMFLOAT3(i3D.x(), i3D.y(), i3D.z());
							thisvert.pos = TRM::DXMathHelper::xmfloat3_component_add(thisvert.pos, mc_calculator.EdgeLocation(m, isosurface_value));
							//thisvert.pos = mv->Voxelspace_to_Modelspace(thisvert.pos);
							thisvert.pos = mv->model->Voxelspace_to_Texturespace(thisvert.pos);
							thisvert.pos = mv->model->Texturespace_to_Modelspace(thisvert.pos);
							thisvert.norm = mv->model->Texturespace_to_Modelspace(mc_calculator.EdgeNormal(m, isosurface_value));

							//Locking the vertices buffer fixes the problem encountered with non-initialized vertices showing up in the buffer
							//But they still show up transiently. How to prevent this?
							//They will also sometimes be left around at the end. Maybe address this by locking the index mutex in the build thread?
							vertices_vector_mutex.lock();
							vertices[this_vertex_bufferindex] = thisvert;
							vertices_vector_mutex.unlock();
							//TRM::Output::debug("Vertex added: " + TRM::Strings::tostring(thisvert.pos.x) + ", " + TRM::Strings::tostring(thisvert.pos.y) + ", " + TRM::Strings::tostring(thisvert.pos.z) + "; total vertices = " + TRM::Strings::tostring(vertices.size()));
						}
						short_index_list[m] = this_vertex_bufferindex;
					}
				}

				indices_vector_mutex.lock();
				for (auto it = dictionary_case_full.triangles.begin(); it != dictionary_case_full.triangles.end(); it++)
				{
					int i = short_index_list[*it];
					indices.push_back(i);
					//TRM::Output::debug("Index added: " + TRM::Strings::tostring(i));
				}
				indices_vector_mutex.unlock();
				
				performance_mutex.lock();
				bf.cubes_processed++;
				performance_mutex.unlock();

			} //close if vert used
			else
			{
				performance_mutex.lock();
				bf.blank_cubes++;
				bf.cubes_processed++;
				performance_mutex.unlock();
			}
		} //close if kdt.TryGetLeaf()
		else
		{
			std::this_thread::yield();
		}
	} //close while kdt.LeavesRemain() loop
}


void MarchingCubes::ProcessCubes_Background_Fancy()
{
	unsigned int thiscubeindex;
	MarchingCube thiscube;
	MarchingCubeCalculator mc_calculator;

	while (kdt.LeavesRemain())
	{
		//Exit thread if flag is changed
		if (!continue_building) {
			return;
		}

		if (kdt.TryGetLeaf(&thiscubeindex))
		{
			//TRM::Output::debug("Cube index " + TRM::Strings::tostring(thiscubeindex) + " received.");

			//TRM::Output::debug("X = " + TRM::Strings::tostring(x));
			thiscube.Clear();

			//base_index = z*slice_byte_pitch + y*row_byte_pitch + x;

			mc_calculator.cube_values = mv->GetTexture()->volumedata.GetCube(thiscubeindex);

			for (int n = 0; n < 8; n++)
			{
				thiscube.corner_values[n] = mc_calculator.cube_values.corners[n] > isosurface_value;
			}

			auto tempbase = MarchingCubeDictionary::dictionary_base.find(thiscube.PrimaryFlag());
			MarchingCube dictionary_case_base;
			if (tempbase != MarchingCubeDictionary::dictionary_base.end())
			{
				dictionary_case_base = tempbase->second;
			}

			//TRM::Output::debug("Base case " + TRM::Strings::tostring(dictionary_case_base.case_base));

			for (int m = 0; m <= 5; m++)
			{
				if (dictionary_case_base.saddles_to_check[m])
				{
					thiscube.saddle_values[m] = mc_calculator.FaceSaddle_IsSolid(m, isosurface_value);
				}
				else
				{
					thiscube.saddle_values[m] = false;
				}
			}

			if (dictionary_case_base.saddles_to_check[6] || dictionary_case_base.saddles_to_check[7])
			{
				thiscube.EncodeInternalSaddle(mc_calculator.InternalSaddle_Bits(isosurface_value));
			}
			else
			{
				thiscube.saddle_values[6] = false;
				thiscube.saddle_values[7] = false;
			}

			//Saddle_values fully populated now. Find out wha tthe full case is.
			auto tempfull = MarchingCubeDictionary::dictionary_full.find(thiscube.TertiaryFlag());
			MarchingCube dictionary_case_full;
			if (tempfull != MarchingCubeDictionary::dictionary_full.end())
			{
				dictionary_case_full = tempfull->second;
			}
			std::bitset<12> vert_used = dictionary_case_full.vertices_used();

			//TRM::Output::debug("Full case " + TRM::Strings::tostring(dictionary_case_full.case_base));

			if (!vert_used.none()) //If there are any triangles to render...
			{
				if (dictionary_case_full.case_full == MarchingCubeCases::FullCase::Other_0)
				{
					TRM::Output::debug("Unknown case");
				}

				unsigned long this_vertex_ID;

				//Dim VertUsedFlag As UShort = MC_Dictionary.Full_VerticesUsed(thiscube.TertiaryFlag)//
				//Dim short_index_list(11) As UInteger
				//Dim thisvert As Vertex_Position3_Color4_Normal3, thisvert_ID As ULong
				//Dim this_vertex_key As UInteger

				int short_index_list[12]; //Saves lots of searches through the map to store the vertex_IDs
				int fancyshort_index_list[12];

				Data_3D_Reference::Indices3D i3D = mv->GetTexture()->volumedata.CubeIndex1D_to_Indices3D(thiscubeindex);

				Vertex_MC dummyvert;
				//dummyvert.col = XMFLOAT4(0, 0, 0, 0);
				dummyvert.pos = XMFLOAT3(i3D.x()+0.5, i3D.y() + 0.5, i3D.z() + 0.5);
				dummyvert.pos = mv->model->Voxelspace_to_Texturespace(dummyvert.pos);
				dummyvert.pos = mv->model->Texturespace_to_Modelspace(dummyvert.pos);
				dummyvert.norm = XMFLOAT3(0, 0, 1);

				unsigned int creation_time = TRM::Time::millis();

				for (int m = 0; m < vert_used.size(); m++)
				{
					if (vert_used[m])
					{
						//std::vector<unsigned int> MC_VI = { (unsigned int)x,(unsigned int)y,(unsigned int)z };
						this_vertex_ID = Convert_MCEdge_To_ID(i3D, m);
						//TRM::Output::debug("This vertex ID = " + TRM::Strings::tostring(this_vertex_ID));
						bool need_to_define_vertex = false;
						vertices_vector_mutex.lock();
						auto check = index_vertex_dictionary.find(this_vertex_ID);
						unsigned int this_vertex_bufferindex = 0;
						if (check == index_vertex_dictionary.end())
						{
							//TRM::Output::debug("Vertex " + TRM::Strings::tostring(this_vertex_bufferindex) + " being created.");
							//TRM::Output::debug("Buffer index = " + TRM::Strings::tostring(this_vertex_bufferindex));
							//if the vertex is not yet defined, this thread will define it. claim the dictionary spot and the vertices spot.							
							need_to_define_vertex = true;
							this_vertex_bufferindex = vertices.size();
							index_vertex_dictionary[this_vertex_ID] = this_vertex_bufferindex; //define it in the dictionary

							vertices.push_back(dummyvert); //Push an empty Vertex_MC into the vector. ReleaseResources the mutex then replace the Vertex_MC later after it's calculated.
						}
						else
						{
							this_vertex_bufferindex = check->second; //if check isn't the end of the iterator, the map contains this key already
																	 //TRM::Output::debug("Vertex " + TRM::Strings::tostring(this_vertex_bufferindex) + " already defined.");
						}
						vertices_vector_mutex.unlock();

						if (need_to_define_vertex) //could this be sped up by using a bitset representing all the vertices in the study?
						{
							Vertex_MC thisvert;
							//thisvert.col = XMFLOAT4(1, 1, 1, 1);
							thisvert.pos = XMFLOAT3(i3D.x(), i3D.y(), i3D.z());
							thisvert.pos = TRM::DXMathHelper::xmfloat3_component_add(thisvert.pos, mc_calculator.EdgeLocation(m, isosurface_value));
							//thisvert.pos = mv->Voxelspace_to_Modelspace(thisvert.pos);
							thisvert.pos = mv->model->Voxelspace_to_Texturespace(thisvert.pos);
							thisvert.pos = mv->model->Texturespace_to_Modelspace(thisvert.pos);
							thisvert.norm = mv->model->Texturespace_to_Modelspace(mc_calculator.EdgeNormal(m, isosurface_value));

							//Locking the vertices buffer fixes the problem encountered with non-initialized vertices showing up in the buffer
							//But they still show up transiently. How to prevent this?
							//They will also sometimes be left around at the end. Maybe address this by locking the index mutex in the build thread?
							vertices_vector_mutex.lock();
							vertices[this_vertex_bufferindex] = thisvert;
							vertices_vector_mutex.unlock();
							//TRM::Output::debug("Vertex added: " + TRM::Strings::tostring(thisvert.pos.x) + ", " + TRM::Strings::tostring(thisvert.pos.y) + ", " + TRM::Strings::tostring(thisvert.pos.z) + "; total vertices = " + TRM::Strings::tostring(vertices.size()));
						}
						short_index_list[m] = this_vertex_bufferindex;

						//Always add the fancyvertex
						Vertex_MC_Fancy thisfancyvert;
						thisfancyvert.pos = vertices[this_vertex_bufferindex].pos;
						thisfancyvert.norm = vertices[this_vertex_bufferindex].norm;
						thisfancyvert.voxel_center = dummyvert.pos;
						thisfancyvert.creation_time = creation_time;
						//fancy_short_index_list[m] = fc.fancy_vertices.size();
						//fc.fancy_vertices.push_back(thisfancyvert);

						fancyvertices_vector_mutex.lock();
						fancyshort_index_list[m] = fancyvertices.size();
						fancyvertices.push_back(thisfancyvert); //Push an empty Vertex_MC into the vector. ReleaseResources the mutex then replace the Vertex_MC later after it's calculated.
						fancyvertices_vector_mutex.unlock();
					}
				}

				indices_vector_mutex.lock();
				for (auto it = dictionary_case_full.triangles.begin(); it != dictionary_case_full.triangles.end(); it++)
				{
					int i = short_index_list[*it];
					indices.push_back(i);
					//TRM::Output::debug("Index added: " + TRM::Strings::tostring(i));
					
					i = fancyshort_index_list[*it];
					fancyindices.push_back(i);
				}
				indices_vector_mutex.unlock();
				performance_mutex.lock();
				bf.cubes_processed++;
				performance_mutex.unlock();

			} //close if vert used
			else
			{
				performance_mutex.lock();
				bf.blank_cubes++;
				bf.cubes_processed++;
				performance_mutex.unlock();
			}
		} //close if kdt.TryGetLeaf()
		else
		{
			std::this_thread::yield();
		}
	} //close while kdt.LeavesRemain() loop
}