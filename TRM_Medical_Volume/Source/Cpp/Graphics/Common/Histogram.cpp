#include "pch.h"
#include "Histogram.h"

Histogram::Histogram(unsigned int divisions)
{
	this->divisions = divisions;
	counts.resize(divisions);
}

void Histogram::Create(std::list<float> values)
{
	total = values.size();
	min = *(values.begin());
	max = min;
	for (auto it = values.begin(); it != values.end(); it++)
	{
		if (*it < min){ min = *it; }
		if (*it > max) { max = *it; }
	}
	counts.clear();
	counts.resize(divisions);
	for (auto it = values.begin(); it != values.end(); it++)
	{
		float fraction = (*it - min) / (max - min);
		unsigned int index = floor(fraction*divisions);
		if (index >= (divisions - 1)) { index = divisions-1; } //This makes the range inclusive at the top. Naturally inclusive at the bottom.
		counts[index]++;
	}
}

float Histogram::Median()
{
	unsigned int agg = 0;
	for (int n = 0; n < divisions; n++)
	{
		agg += counts[n];
		if ((float)agg / (float)total>=0.5)
		{
			return min + (max - min)*((float)n+0.5) / (float)divisions;
		}
	}
	TRM_utils::debug("Histogram median error.");
	return (max + min) / 2.0;
}
