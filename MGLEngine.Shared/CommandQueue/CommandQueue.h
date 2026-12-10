#pragma once
#include <vector>
#include <functional>
#include <variant>

using  LambdaWriter = std::function<void(void* mapped_dst)>;
using  VectorBytesWriter = Pool<std::vector<std::byte> >::Handle;
class SsboSetDynamicArrayCommand {
public:
	LambdaWriter writer;
	size_t byteOffset;

};

using  BufferWriter = std::variant<VectorBytesWriter, SsboSetDynamicArrayCommand>;
class UboWriteCommand {

public:
	BufferWriter data;
	GLID glId;
};




class CommandQueue {
public:
	std::vector<UboWriteCommand> uboCommands;
};
