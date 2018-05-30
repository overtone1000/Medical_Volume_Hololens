#pragma once
 
#include "..\..\Common\TRM_utils.h"
#include <vector>
#include <list>
class Histogram
{
public:
	Histogram(unsigned int divisions);
	void Create(std::list<float> values);
	float Median();
private:
	float min;
	float max;
	unsigned int divisions;
	unsigned int total;
	std::vector<unsigned int> counts;
};