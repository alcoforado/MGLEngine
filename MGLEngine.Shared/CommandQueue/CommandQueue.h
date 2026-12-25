#pragma once
#include <vector>
#include <functional>
#include <variant>

using  LambdaBytesWriter = std::function<void(void* mapped_dst)>;
using  VectorBytesWriter = Pool<std::vector<std::byte> >::Handle;


using  BytesWriter = std::variant<VectorBytesWriter, LambdaBytesWriter>;
class UboWriteCommand {

public:
	BytesWriter data;
	GLID glId;
	size_t byteOffset;
};




class CommandQueue {
public:
	std::vector<UboWriteCommand> uboCommands;
};
