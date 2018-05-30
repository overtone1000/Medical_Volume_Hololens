#pragma once
 
#include "..\..\Common\TRM_utils.h"
#include "Histogram.h"
#include <fstream>
#include <vector>
#include <list>
#include "..\..\Medical_Volume\Data_3D.h"
#include <thread>
#include <mutex>
#include <queue>
//#include <chrono>

class kdtree
{
private:
	struct Leaf
	{
		float min;
		float max;
		unsigned int ID;
	};
	enum NodeType
	{
		Min,
		Max,
		Terminal
	};
	struct LeafFindingArgs
	{
		float Threshold;
		std::ifstream file;
		unsigned int LeafDataStart;
		std::mutex foundleavesmutex;
		std::queue<unsigned int> foundleaves;
		bool continuefindingleaves = false;
	};

	class Node;
	class Node
	{
	public:
		NodeType Type;
		std::string Name;
	private:
		Node* ParentNode;
		Node* BoxesContainingThreshold;
		Node* BoxesNotContainingThreshold;
		unsigned int Generation;
		unsigned int LeafCount;
		unsigned int CurrentWriteLeaf;
		unsigned int Terminal_Node_Read_Start;
		std::vector<Leaf> TerminalLeafList;
		std::vector<unsigned int> WriteBytes;

	public:
		void WriteNodeToFile(std::ofstream* file);
		void ReadNodeFromFile(std::ifstream* file);

		float Threshold;
		float Min = FLT_MAX;
		float Max = -FLT_MAX;

		Node(NodeType type);
		Node(Node* parent, NodeType type);
		Node(Node* parent);

		~Node();

		void CountLeaf(Leaf* newleaf);
		void Map_and_Trim(unsigned int* TotalCount);
		void QueueLeaf_for_writing(Leaf NewLeaf);
		void WriteQueue(std::ofstream* file, unsigned int LeafDataStart); //This was a function that wrote the Node to a binary file
		void FindLeaves(kdtree::LeafFindingArgs* lfa);
		std::vector<Leaf> TerminalLeaves();
		void Sketch(std::vector<Leaf> InitializationLeaves);
		
	};

	const static float TerminalNodeRange;
	const static unsigned int MaxGeneration = 20;
	
	Node* Trunk;

	//Left off here. Get rid of this and replace it with
	//the pointer passed in the Build function
	//std::ofstream ofile;
	
	std::string storagefilename = "temp.kdt";

	//First, use this to chose the split points and build the nodes
	void Sketch_Tree_From_Sample(std::vector<Leaf> InitializationLeaves);
	
	unsigned int LeafDataStart = 0;
	unsigned int TotalLeafCount;

	//Performs sketch and building
	void Create_Tree_Structure(Data_3D<float> * sourcedata);
	//Finally, use this to write the file
	void Write_Leaves_To_File(std::ofstream* file, Data_3D<float> * sourcedata);

	LeafFindingArgs lfa;
	bool queuecomplete = false;
	std::thread leaffindthread;

protected:
	void FindLeavesThread();

	bool initialized = false;

public:

	kdtree();
	~kdtree();
	
	void WriteToFile(std::string filename, Data_3D<float>* sourcedata);
	void ReadFromFile(std::string filename);
	//void Print_Tree(std::vector<Leaf> leafdic);  //This was for a form that visualized the kdtree.
	//void AddChildNodes(Node thisnode, ) //This was for a form that visualized the kdtree.

	void StartLeafFind(float TestThreshold);
	bool LeavesRemain();
	bool TryGetLeaf(unsigned int* passval);
	void StopLeafFind();
};