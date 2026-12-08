#pragma once
#include <vector>
#include <functional>

class UboWriteCommand {

public:
	Pool<std::vector<std::byte>>::Handle  dataHandle;
	GLID glId;
};

using  SetMemHandler = std::function<void(void* mapped_dst)>;

class SsboWriteDynamicArrayCommand {
public:
	SetMemHandler writer;
	size_t elemIndex;
	GLID glId;
};

class CommandQueue {
public:
	std::vector<UboWriteCommand> uboCommands;
	std::vector<SsboWriteDynamicArrayCommand> ssboWriteCommands;
};
