
#include "kdtree.h"
//#include "..\..\HoloLens\TreeMenu.h" //"..\include_hololens\TreeMenu.h" //Where in the hell did this come from??

const float kdtree::TerminalNodeRange = 2.0;

kdtree::Node::Node(NodeType type)
{
	this->ParentNode = nullptr;
	this->Type = type;
	this->Generation = 0;
}

kdtree::Node::Node(Node * parent, NodeType type)
{
	this->ParentNode = parent;
	this->Type = type;
	this->Generation = parent->Generation + 1;

	/*
	this->Name = "Generation " + TRM::Strings::tostring(this->Generation);
	switch (type)
	{
	case NodeType::Min:
		this->Name += ", Minimum";
		break;
	case NodeType::Max:
		this->Name += ", Maximum";
		break;
	case NodeType::Terminal:
		this->Name += ", Terminal";
		break;
	}
	TRM::Output::console("Node created: " + this->Name);
	*/
}

kdtree::Node::Node(Node * parent)
{
	this->ParentNode = parent;
}

void kdtree::Node::WriteNodeToFile(std::ofstream * file)
{
	//Will write to the file stream at the position of the filestream when this function is called

	int filepos = file->tellp();

	file->write((char*)&Type, sizeof(Type));
	file->write((char*)&Generation, sizeof(Generation));
	file->write((char*)&Terminal_Node_Read_Start, sizeof(Terminal_Node_Read_Start));
	file->write((char*)&LeafCount, sizeof(LeafCount));
	file->write((char*)&Threshold, sizeof(Threshold));
	file->write((char*)&Min, sizeof(Min));
	file->write((char*)&Max, sizeof(Max));

	if (LeafCount == 0 && this->Type != NodeType::Terminal)
	{
		TRM::Output::console("Writing erroneous empty generation " + TRM::Strings::tostring(Generation) + " node.");
	}

	std::string debugstring;

	debugstring += "Writing Generation " + TRM::Strings::tostring(Generation) + " node,";
	debugstring += "Type ";
	switch (Type)
	{
	case NodeType::Max:
		debugstring += " Max";
		break;
	case NodeType::Min:
		debugstring += " Min";
		break;
	case NodeType::Terminal:
		debugstring += " Terminal";
		break;
	default:
		debugstring += " Not a real type. Value " + TRM::Strings::tostring(Type);
		break;
	}
	//debugstring += "(" + TRM::Strings::tostring(Threshold);
	//debugstring += "/" + TRM::Strings::tostring(Min);
	//debugstring += "/" + TRM::Strings::tostring(Max) + ") ";

	debugstring += ". " + TRM::Strings::tostring(this->LeafCount) + " leaves.";

	

	if (this->Type != NodeType::Terminal)
	{
		TRM::Output::console(debugstring);
		BoxesContainingThreshold->WriteNodeToFile(file);
		BoxesNotContainingThreshold->WriteNodeToFile(file);
	}

}

void kdtree::Node::ReadNodeFromFile(std::ifstream * file)
{
	int filepos = file->tellg();

	file->read((char*)&Type, sizeof(Type));
	file->read((char*)&Generation, sizeof(Generation));
	file->read((char*)&Terminal_Node_Read_Start, sizeof(Terminal_Node_Read_Start));
	file->read((char*)&LeafCount, sizeof(LeafCount));
	file->read((char*)&Threshold, sizeof(Threshold));
	file->read((char*)&Min, sizeof(Min));
	file->read((char*)&Max, sizeof(Max));

	/*
	file->write((char*)&Type, sizeof(Type));
	file->write((char*)&Generation, sizeof(Generation));
	file->write((char*)&Terminal_Node_Read_Start, sizeof(Terminal_Node_Read_Start));
	file->write((char*)&LeafCount, sizeof(LeafCount));
	file->write((char*)&Threshold, sizeof(Threshold));
	file->write((char*)&Min, sizeof(Min));
	file->write((char*)&Max, sizeof(Max));
	*/

	/*
	std::string debugstring;

	debugstring += "File position = " + TRM::Strings::tostring(filepos);
	debugstring += "\n";
	debugstring += "Reading Generation " + TRM::Strings::tostring(Generation);
	debugstring += ", Type ";
	switch (Type)
	{
	case NodeType::Max:
		debugstring += " Max";
		break;
	case NodeType::Min:
		debugstring += " Min";
		break;
	case NodeType::Terminal:
		debugstring += " Terminal";
		break;
	default:
		debugstring += " Not a real type. Value " + TRM::Strings::tostring(Type);
		break;
	}
	debugstring += "(" + TRM::Strings::tostring(Threshold);
	debugstring += "/" + TRM::Strings::tostring(Min);
	debugstring += "/" + TRM::Strings::tostring(Max) + ")";

	debugstring += TRM::Strings::tostring(this->LeafCount) + " leaves.";
	*/
	//TRM::Output::console(debugstring);

	if (BoxesContainingThreshold != nullptr)
	{
		delete BoxesContainingThreshold;
		BoxesContainingThreshold = nullptr;
	}

	if (BoxesNotContainingThreshold != nullptr)
	{
		delete BoxesNotContainingThreshold;
		BoxesNotContainingThreshold = nullptr;
	}

	if (this->Type != NodeType::Terminal)
	{
		BoxesContainingThreshold = new Node(this);
		BoxesContainingThreshold->ReadNodeFromFile(file);
		BoxesNotContainingThreshold = new Node(this);
		BoxesNotContainingThreshold->ReadNodeFromFile(file);
	}
}

kdtree::Node::~Node()
{
	if (this == nullptr)
	{
		return;
	}
	if (BoxesContainingThreshold != nullptr)
	{
		delete BoxesContainingThreshold;
		BoxesContainingThreshold = nullptr;
	}
	if (BoxesNotContainingThreshold != nullptr)
	{
		delete BoxesNotContainingThreshold;
		BoxesNotContainingThreshold = nullptr;
	}
}

void kdtree::Node::CountLeaf(Leaf * newleaf)
{
	if (newleaf->min < this->Min)
	{
		this->Min = newleaf->min;
	}
	if (newleaf->max > this->Max)
	{
		this->Max = newleaf->max;
	}

	LeafCount += 1;

	switch (this->Type)
	{
	case NodeType::Min:
		//If the leaf minimum is greater than this node's threshold value, the marching
		//cube it represents doesn't contain the threshold so it goes into the "not containing".
		if (newleaf->min < Threshold)
		{
			BoxesContainingThreshold->CountLeaf(newleaf);
		}
		else
		{
			BoxesNotContainingThreshold->CountLeaf(newleaf);
		}
		break;
	case NodeType::Max:
		//If the leaf maximum is less than than this node's threshold value, the marching
		//cube it represents doesn't contain the threshold so it goes into the "not containing".
		if (newleaf->max > Threshold)
		{
			BoxesContainingThreshold->CountLeaf(newleaf);
		}
		else
		{
			BoxesNotContainingThreshold->CountLeaf(newleaf);
		}
		break;
	}
}

void kdtree::Node::Map_and_Trim(unsigned int* TotalCount)
{
	switch (this->Type)
	{
	case NodeType::Terminal:
		Terminal_Node_Read_Start = (*TotalCount) * sizeof(unsigned int);
		*TotalCount += LeafCount;
		break;
	default:
		if (this->LeafCount == 0)
		{
			this->Type = NodeType::Terminal;
			if (BoxesContainingThreshold != nullptr) {
				delete BoxesContainingThreshold;
				BoxesContainingThreshold = nullptr;
			}
			if (BoxesNotContainingThreshold != nullptr) {
				delete BoxesNotContainingThreshold;
				BoxesNotContainingThreshold = nullptr;
			}
		}
		else
		{
			BoxesContainingThreshold->Map_and_Trim(TotalCount);
			BoxesNotContainingThreshold->Map_and_Trim(TotalCount);
		}
		break;
	}
}

void kdtree::Node::QueueLeaf_for_writing(Leaf NewLeaf)
{
	switch (Type)
	{
	case NodeType::Min:
		//If the leaf minimum is greater than this node's threshold value, the marching
		//cube it represents doesn't contain the threshold so it goes into the "not containing".
		if (NewLeaf.min < Threshold)
		{
			BoxesContainingThreshold->QueueLeaf_for_writing(NewLeaf);
		}
		else
		{
			BoxesNotContainingThreshold->QueueLeaf_for_writing(NewLeaf);
		}
		break;
	case NodeType::Max:
		//If the leaf maximum is less than than this node's threshold value, the marching
		//cube it represents doesn't contain the threshold so it goes into the "not containing".
		if (NewLeaf.max > Threshold)
		{
			BoxesContainingThreshold->QueueLeaf_for_writing(NewLeaf);
		}
		else
		{
			BoxesNotContainingThreshold->QueueLeaf_for_writing(NewLeaf);
		}
		break;
	case NodeType::Terminal:
		WriteBytes.push_back(NewLeaf.ID);
		break;
	}
}

void kdtree::Node::WriteQueue(std::ofstream* file, unsigned int LeafDataStart)
{
	if (this->Type == NodeType::Terminal)
	{
		if (WriteBytes.size() > 0)
		{
			file->seekp(LeafDataStart + Terminal_Node_Read_Start + CurrentWriteLeaf * sizeof(unsigned int));
			file->write((const char*)WriteBytes.data(), WriteBytes.size() * sizeof(unsigned int));
			CurrentWriteLeaf += WriteBytes.size();
			WriteBytes.clear();
		}
	}
	else
	{
		BoxesContainingThreshold->WriteQueue(file, LeafDataStart);
		BoxesNotContainingThreshold->WriteQueue(file, LeafDataStart);
	}
}

void kdtree::Node::FindLeaves(LeafFindingArgs* lfa)
{
	if (!lfa->continuefindingleaves) { 
		TRM::Output::debug("Contine finding flag is false. Leaving.");
		return;
	}

	switch (this->Type)
	{
	case NodeType::Min:
		//TRM::Output::debug("Passing through minimum node.");
		//'The "NotContaining" node contains marching cubes whose minimum is greater than the
		//'node threshold; therefore, if the testthreshold is less than or equal to this node's
		//'threshold, the "NotContaining" node does not need to proceed. If this is not the case,
		//'both nodes will need to proceed forward.
		if (lfa->Threshold > Threshold)
		{
			BoxesNotContainingThreshold->FindLeaves(lfa);
		}
		BoxesContainingThreshold->FindLeaves(lfa);
		break;
	case NodeType::Max:
		//TRM::Output::debug("Passing through maximum node.");
		//'The "NotContaining" node contains marching cubes whose maximum is less than the
		//'node threshold; therefore, if the testthreshold is greater than or equal to this node's
		//'threshold, the "NotContaining" node does not need to proceed. If this is not the case,
		//'both nodes will need to proceed forward.
		if (lfa->Threshold < Threshold)
		{
			BoxesNotContainingThreshold->FindLeaves(lfa);
		}
		BoxesContainingThreshold->FindLeaves(lfa);

		break;
	case NodeType::Terminal:
		//TRM::Output::debug("Arrived at terminal node.");
		if (LeafCount > 0) 
		{
			//TRM::Output::debug("Terminal leaf found.");
			//TRM::Output::debug("Leaf data start = " + TRM::Strings::tostring(lfa->LeafDataStart));
			//TRM::Output::debug("Terminal Node Read Start = " + TRM::Strings::tostring(Terminal_Node_Read_Start));
			//TRM::Output::debug("LeafCount = " + TRM::Strings::tostring(LeafCount));
			lfa->file.seekg(lfa->LeafDataStart + Terminal_Node_Read_Start);

			//If LeafCount is too big, a vector this size can't be created.
			int read_size = 10000;
			unsigned int read_count=0;
			std::vector<unsigned int> result(read_size);
			while (read_count < LeafCount)
			{
				//TRM::Output::debug("Clearing results.");
				//result.clear(); //Can't do this. Changes size of vector? It must.
				if (LeafCount - read_count < read_size)
				{
					read_size = LeafCount - read_count;
					if (read_size <= 0) { return; }
					//TRM::Output::debug("Resizing read count to " + TRM::Strings::tostring(read_size));
					result.resize(read_size);
				}
				while (lfa->foundleaves.size() > read_size)
				{
					//TRM::Output::debug("Too many leaves found. Yielding.");
					using namespace std::chrono_literals;
					std::this_thread::sleep_for(200ms);
				}
				//TRM::Output::debug("Reading.");
				if (result.data() == nullptr)
				{
					TRM::Output::debug("Pointer error.");
				}
				if (result.size() != read_size)
				{
					TRM::Output::debug("Size is wrong.");
				}
				try
				{
					lfa->file.read((char *)result.data(), read_size * sizeof(unsigned int));
				}
				catch (int e)
				{
					TRM::Output::debug("Exception thrown by read attempt.");
				}
				lfa->foundleavesmutex.lock();
				//TRM::Output::debug("Pushing leaves.");
				for (auto it = result.begin(); it != result.end(); it++)
				{
					//TRM::Output::debug("Pushing leaf " + TRM::Strings::tostring(*it));
					lfa->foundleaves.push(*it);
				}
				lfa->foundleavesmutex.unlock();
				read_count += read_size;
				//TRM::Output::debug("Loop done.");
			}
		}
		//TRM::Output::debug("Terminal node read finished.");
		break;
	}
}

std::vector<kdtree::Leaf> kdtree::Node::TerminalLeaves()
{
	std::vector<Leaf> retval;
	if (Type != NodeType::Terminal) {
		TRM::Output::console("Non-terminal nodes do not contain terminal leaf lists. kdtree is behaving abnormally.");
		return retval;
	}
	return TerminalLeafList;
}

void kdtree::Node::Sketch(std::vector<Leaf> InitializationLeaves)
{
	float minmin, minmax, maxmin, maxmax;
	minmin = FLT_MAX;
	maxmin = -FLT_MAX;
	minmax = FLT_MAX;
	maxmax = -FLT_MAX;

	for (auto it = InitializationLeaves.begin(); it != InitializationLeaves.end(); it++)
	{
		if (it->min < minmin) { minmin = it->min; }
		if (it->min > maxmin) { maxmin = it->min; }

		if (it->max < minmax) { minmax = it->max; }
		if (it->max > maxmax) { maxmax = it->max; }
	}

	//'Criteria for node type changes
	//'Switch Min/Max if sorting finished in this direction, and to Terminal if sorting finished in both directions

	if (maxmin - minmin <= TerminalNodeRange && maxmax - minmax <= TerminalNodeRange)
	{
		this->Type = NodeType::Terminal;
		TRM::Output::console("Stopped at terminal generation " + TRM::Strings::tostring(this->Generation) + " node with " + TRM::Strings::tostring(InitializationLeaves.size()) + " having hit threshold different target.");
	}
	else
	{
		switch (this->Type)
		{
		case NodeType::Max:
			if (maxmax - minmax <= TerminalNodeRange)
			{
				this->Type = NodeType::Min;
			}
			break;
		case NodeType::Min:
			if (maxmin - minmin <= TerminalNodeRange)
			{
				this->Type = NodeType::Max;
			}
			break;
		}
	}

	//Shouldn't do this. Let the Map_and_Trim function get rid of empty nodes
	//But need another way to define minsplit and maxsplit
	//Should just subdivide the anchor's range into smaller pieces and divide it evenly
	if (InitializationLeaves.size() <= 1) //if there is only one leaf
	{
		this->Type = NodeType::Terminal;
		TRM::Output::console("Stopped at terminal generation " + TRM::Strings::tostring(this->Generation) + " node with " + TRM::Strings::tostring(InitializationLeaves.size()) + " due to lack of leaves.");
	}

	if (this->Generation >= MaxGeneration) //too many generations
	{
		this->Type = NodeType::Terminal;
		TRM::Output::console("Stopped at terminal generation " + TRM::Strings::tostring(this->Generation) + " node with " + TRM::Strings::tostring(InitializationLeaves.size()) + " due to generation limit.");
	}

	float split;
	
	//Only sort non-terminal nodes
	if (this->Type != NodeType::Terminal)
	{
		std::list<float> l;
		Histogram h(100);
		switch (this->Type)
		{
		case NodeType::Max:
			//TRM::Output::console("Sorting on max generation " + TRM::Strings::tostring(this->Generation) + " node using " + TRM::Strings::tostring(InitializationLeaves.size()) + " initialization leaves.");
			for (auto it = InitializationLeaves.begin(); it != InitializationLeaves.end(); it++)
			{
				l.push_back(it->max);
			}
			h.Create(l);
			split = h.Median();
			break;
		case NodeType::Min:
			//TRM::Output::console("Sorting on min generation " + TRM::Strings::tostring(this->Generation) + " node using " + TRM::Strings::tostring(InitializationLeaves.size()) + " initialization leaves.");
			for (auto it = InitializationLeaves.begin(); it != InitializationLeaves.end(); it++)
			{
				l.push_back(it->min);
			}
			h.Create(l);
			split = h.Median();
			break;
			break;
		default:
			break;
		}
	}

	std::vector<Leaf> Containing_Leaves;
	std::vector<Leaf> NotContaining_Leaves;

	switch (this->Type)
	{
	case NodeType::Max:
		this->Threshold = split;
		if (this->BoxesContainingThreshold != nullptr) {
			delete this->BoxesContainingThreshold;
			BoxesContainingThreshold = nullptr;
		}
		this->BoxesContainingThreshold = new Node(this, NodeType::Min);
		if (this->BoxesNotContainingThreshold != nullptr) {
			delete this->BoxesNotContainingThreshold;
			BoxesNotContainingThreshold = nullptr;
		}
		this->BoxesNotContainingThreshold = new Node(this, NodeType::Min);
		for (auto it = InitializationLeaves.begin(); it != InitializationLeaves.end(); it++)
		{
			if (it->max > split)
			{
				Containing_Leaves.push_back(*it);
			}
			else
			{
				NotContaining_Leaves.push_back(*it);
			}
		}
		InitializationLeaves.clear();
		break;
	case NodeType::Min:
		this->Threshold = split;
		if (this->BoxesContainingThreshold != nullptr) {
			delete this->BoxesContainingThreshold;
			BoxesContainingThreshold = nullptr;
		}
		this->BoxesContainingThreshold = new Node(this, NodeType::Max);
		if (this->BoxesNotContainingThreshold != nullptr) {
			delete this->BoxesNotContainingThreshold;
			BoxesNotContainingThreshold = nullptr;
		}
		this->BoxesNotContainingThreshold = new Node(this, NodeType::Max);
		for (auto it = InitializationLeaves.begin(); it != InitializationLeaves.end(); it++)
		{
			if (it->min < split)
			{
				Containing_Leaves.push_back(*it);
			}
			else
			{
				NotContaining_Leaves.push_back(*it);
			}
		}
		InitializationLeaves.clear();
		break;
	case NodeType::Terminal:
		TerminalLeafList = InitializationLeaves;
		break;
	}
	if (this->Type != NodeType::Terminal)
	{
		BoxesContainingThreshold->Sketch(Containing_Leaves);
		BoxesNotContainingThreshold->Sketch(NotContaining_Leaves);
	}
	else
	{
		if (this->BoxesContainingThreshold != nullptr) {
			delete this->BoxesContainingThreshold;
			BoxesContainingThreshold = nullptr;
		}
		if (this->BoxesNotContainingThreshold != nullptr) {
			delete this->BoxesNotContainingThreshold;
			BoxesNotContainingThreshold = nullptr;
		}
	}
}


kdtree::kdtree()
{
}

kdtree::~kdtree()
{
	if (Trunk != nullptr) { delete Trunk; Trunk = nullptr; }
}

void kdtree::Sketch_Tree_From_Sample(std::vector<Leaf> InitializationLeaves)
{
	if (this->Trunk != nullptr) { delete this->Trunk; Trunk = nullptr; }
	this->Trunk = new Node(NodeType::Max);
	this->Trunk->Name = "Trunk";
	Trunk->Sketch(InitializationLeaves);
}

void kdtree::Write_Leaves_To_File(std::ofstream* file, Data_3D<float> * sourcedata)
{
	std::vector<Leaf> LeavesVector;
	const unsigned int bitesize = 10000;
	TRM::Output::console("Building kd_tree: Writing kdtree leaves");
	Leaf newleaf;
	newleaf.ID = 0;

	for (newleaf.ID = 0; newleaf.ID < sourcedata->CubeStudyPitch(); newleaf.ID++)
	{
		Data_3D_Reference::VoxelCube<float> cube = sourcedata->GetCube(newleaf.ID);
		newleaf.max = cube.maximum();
		newleaf.min = cube.minimum();
		LeavesVector.push_back(newleaf);
		if (LeavesVector.size() > bitesize || newleaf.ID == sourcedata->CubeStudyPitch() - 1)
		{
			for (auto it = LeavesVector.begin(); it != LeavesVector.end(); it++)
			{
				Trunk->QueueLeaf_for_writing(*it);
			}
			Trunk->WriteQueue(file, LeafDataStart);
			LeavesVector.clear();
			float progress = (float)(newleaf.ID) / (float)(sourcedata->CubeStudyPitch() - 1)*100.0;
			TRM::Output::console("Writing through " + TRM::Strings::tostring(newleaf.ID) + " of " + TRM::Strings::tostring(sourcedata->CubeStudyPitch() - 1) + ". " + TRM::Strings::tostring(progress) + " percent.");
		}
	}
}

void kdtree::Create_Tree_Structure(Data_3D<float> * sourcedata)
{
	std::vector<Leaf> LeavesVector;

	const unsigned int samples = 10000;
	unsigned int bitesize = sourcedata->CubeStudyPitch() / samples;
	if (bitesize == 0) { bitesize = 1; }
	TRM::Output::console("Building kd_tree: Sketching Tree from Sample");
	Leaf newleaf;
	newleaf.ID = 0;
	for (newleaf.ID = 0; newleaf.ID < sourcedata->CubeStudyPitch(); newleaf.ID += bitesize)
	{
		Data_3D_Reference::VoxelCube<float> cube = sourcedata->GetCube(newleaf.ID);
		newleaf.max = cube.maximum();
		newleaf.min = cube.minimum();
		LeavesVector.push_back(newleaf);
	}
	TRM::Output::console("Building kd_tree: Sketching Tree from Sample, " + TRM::Strings::tostring(LeavesVector.size()) + " samples.");
	Sketch_Tree_From_Sample(LeavesVector);


	TRM::Output::console("Building kd_tree: Counting All Leaves");

	LeavesVector.clear();

	unsigned int counted = 0;
	for (newleaf.ID = 0; newleaf.ID < sourcedata->CubeStudyPitch(); newleaf.ID++)
	{
		Data_3D_Reference::VoxelCube<float> cube = sourcedata->GetCube(newleaf.ID);
		newleaf.max = cube.maximum();
		newleaf.min = cube.minimum();

		Trunk->CountLeaf(&newleaf);
		counted += 1;
		if (counted > samples || newleaf.ID == sourcedata->CubeStudyPitch() - 1)
		{
			float progress = 100.0*(float)newleaf.ID / (float)(sourcedata->CubeStudyPitch() - 1);
			TRM::Output::console("Counting through " + TRM::Strings::tostring(newleaf.ID) + " of " + TRM::Strings::tostring(sourcedata->CubeStudyPitch() - 1) + ". " + TRM::Strings::tostring(progress) + " percent.");
			counted = 0;
		}
	}
	Trunk->Map_and_Trim(&TotalLeafCount); //Counts up the total number of leaves for writing
}

void kdtree::FindLeavesThread()
{
	while (!this->initialized)
	{
		using namespace std::chrono_literals;
		TRM::Output::debug("kdtree not initialized. Waiting.");
		std::chrono::duration<double, std::milli> sleeptime;
		std::this_thread::sleep_for(1s);
	}

	lfa.file.open(storagefilename, std::ios::binary); //Open the file
	TRM::Output::debug("Finding leaves thread starting.");

	Trunk->FindLeaves(&lfa); //Fill the queue
	
	queuecomplete = true;

	lfa.file.close(); //Close the file
}

void kdtree::WriteToFile(std::string filename, Data_3D<float>* sourcedata)
{
	initialized = false;

	storagefilename = filename;

	std::ofstream file;

	//Delete the file if it exists
	if (TRM::FileSystem::fileexists(storagefilename.c_str()))
	{
		std::remove(storagefilename.c_str());
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(storagefilename, std::ios::binary);

	//Need to build the tree first.
	Create_Tree_Structure(sourcedata);

	//Now write the tree, kdtree variables first
	file.write((char*)&TotalLeafCount, sizeof(TotalLeafCount));
	//Now write node structure
	Trunk->WriteNodeToFile(&file); //First write the nodes to file so the tree structure can be rebuilt when the file is read

	LeafDataStart = file.tellp(); //Need to know where leaf data starts in the file for subsequent "FindLeaves" calls

	//Finally write leaves
	Write_Leaves_To_File(&file, sourcedata);

	file.close();
	
	initialized = true;
}

void kdtree::ReadFromFile(std::string filename)
{
	initialized = false;

	storagefilename = filename;

	std::ifstream file;

	if (!TRM::FileSystem::fileexists(storagefilename.c_str()))
	{
		TRM::Output::console("File not found or cannot be accessed.");
		return;
	}

	//Open in binary mode (no character type processing such as newline)
	file.open(storagefilename, std::ios::binary);

	file.read((char*)&TotalLeafCount, sizeof(TotalLeafCount));

	if (Trunk != nullptr)
	{
		delete Trunk;
		Trunk = nullptr;
	}

	Trunk = new Node(NodeType::Max);
	Trunk->ReadNodeFromFile(&file);

	LeafDataStart = file.tellg(); //Need to know where leaf data starts in the file for subsequent "FindLeaves" calls

	file.close();

	initialized = true;
}

void kdtree::StartLeafFind(float TestThreshold)
{
	if (!initialized) {
		TRM::Output::debug("kdtree not initialized.");
		return;
	}

	if (leaffindthread.joinable())
	{
		lfa.continuefindingleaves = false;
		leaffindthread.join();
	}
	//Set thread continue flag to true before beginning the thread
	lfa.continuefindingleaves = true;
	//Set the threshold
	lfa.Threshold = TestThreshold;
	//Empty the queue
	while (!lfa.foundleaves.empty())
	{
		lfa.foundleaves.pop();
	}
	//Pass in leaf data start position
	lfa.LeafDataStart = this->LeafDataStart;

	queuecomplete = false;

	leaffindthread = std::thread(&kdtree::FindLeavesThread,this); //This is how a non-static member function of an instance must be called
}

bool kdtree::LeavesRemain()
{
	//If the queue building is incomplete (!queuecomplete) or the queue isn't empty (!lfa.foundleaves.empty()), return true to continue
	return !queuecomplete || !lfa.foundleaves.empty();
}

bool kdtree::TryGetLeaf(unsigned int* passval)
{
	bool retval = false;

	//Getting exceptions above near when lfa.foundleaves is changed. removing this peek outside the mutex to see if it fixes it.
	//Didn't work.

	if (!lfa.foundleaves.empty()) //Try once without locking the mutex
	{
		lfa.foundleavesmutex.lock();
		if (!lfa.foundleaves.empty()) //Try again with locked mutex
		{
			*passval = lfa.foundleaves.front(); //Get the next element
			lfa.foundleaves.pop(); //Remove the element from the queue
			retval = true;
		}
		lfa.foundleavesmutex.unlock();
	}
	return retval;
}

void kdtree::StopLeafFind()
{
	lfa.continuefindingleaves = false;
}

