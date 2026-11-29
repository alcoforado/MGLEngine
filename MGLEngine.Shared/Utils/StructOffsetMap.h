#pragma once
#include<string>
#include <vector>
class MapNode {
	int type_id;
	int sizeInBytes;
	int offset;
	std::string name;
	std::vector<MapNode> fields;
};

class StructOffsetMap
{
	MapNode rootNode;



};