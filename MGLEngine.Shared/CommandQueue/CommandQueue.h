#pragma once
#include <vector>
#include <functional>
#include <variant>

using  LambdaWriter = std::function<void(void* mapped_dst)>;
using  VectorBytes = Pool<std::vector<std::byte> >::Handle;
class SsboSetDynamicArrayCommand {
public:
	LambdaWriter writer;
	size_t elemIndex;
	
};

class UboWriteCommand {

public:
	std::variant<VectorBytes, SsboSetDynamicArrayCommand> data;
	GLID glId;
};




class CommandQueue {
public:
	std::vector<UboWriteCommand> uboCommands;
};
