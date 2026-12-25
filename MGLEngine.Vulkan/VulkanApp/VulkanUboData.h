#pragma once
#include <vector>
#include <deque>
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Shared/Utils/pointers.h>
#include <MGLEngine.Shared/Utils/Pool.h>
#include <MGLEngine.Shared/CommandQueue/CommandQueue.h>
#include <MGLEngine.Vulkan/VulkanContext/VulkanBuffer.h>
#include <stddef.h>

struct VulkanUboBufferElem {
	s_ptr<VulkanBuffer> pBuffer;
	bool dirty;
};
typedef Pool<std::vector<std::byte>>::Handle VecOfBytesHandle;

struct VulkanUbo {
	size_t bufferStartIndex; //The actually vulkan buffer are stored in an external array 
};

struct UboWriteOperation {
	size_t vulkanBuffersStartIndex;
	BytesWriter writter;
	size_t byteOffset = 0;
	size_t dirtyFrames; // number of dirty frames
};


class VulkanUboData
{
	unsigned NFramesInFlight;
	static const int NULL_INDEX = -1;

public:

	std::vector<VulkanUboBufferElem> buffers; //contain the list of ubos. Each ubo has NFrameInFlight buffers allocate in sequence
	std::vector<VulkanUbo> uboStates; //state for each ubo. 
	GrowingCircularBuffer<UboWriteOperation> writes; //buffer of writes commands

	VulkanUboData(unsigned framesInFlight)
		:NFramesInFlight(framesInFlight)
	{

	}

	size_t AddUbo(const std::vector<s_ptr<VulkanBuffer>>& uboBuffers)
	{
		//A ubo in vulkan is just a sequence of buffers, one for each frame in flight
		eassert(uboBuffers.size() == NFramesInFlight, "Expect buffers size equal to frames in flight ");
		auto newUboIndex = uboStates.size(); //this is the ubo index.
		//create new ubo
		uboStates.push_back(VulkanUbo{
			.bufferStartIndex = buffers.size(), //index where the buffers of the ubo starts in the buffers vector. Each ubo has NFramesInFlight
		});
		//add the buffers for this new ubo NFrameInFlight times
		for (auto b : uboBuffers)
		{
			buffers.push_back(VulkanUboBufferElem{
				.pBuffer = b,
				.dirty = false
			});
		}
		return newUboIndex;
	}

	//data will be garbage after it
	void ScheduleWriteOperation(const UboWriteCommand &cmd)
	{
		
		writes.push_back(UboWriteOperation{
			.vulkanBuffersStartIndex = cmd.glId.index * NFramesInFlight,
			.writter = cmd.data,
			.byteOffset=cmd.byteOffset,
			.dirtyFrames = NFramesInFlight
		});
	}

	
	

	void ProcessWriteOperations(unsigned frameIndex)
	{
		//sanity check
		eassert(frameIndex < NFramesInFlight, "Invalid frame index");
		
		//First clean the kitchen, empty all entries already computed
		while (!writes.empty() && writes.front().dirtyFrames==0)
		{
			writes.pop_front();
		}
		
		for (auto it = writes.begin();it!=writes.end();it++)
		{
			//some write commands may be already in time to uneschedule,
			//but were not removed from the circular buffer because they were not in the front.
			//Eventually, all of them will as ProcessWriteOperations is called repeatedely for each frame
			if (it->dirtyFrames == 0)
				continue; //this write op already wrote to this frame, nothing to do here,
			
			VulkanUboBufferElem& buffer = buffers[it->vulkanBuffersStartIndex + frameIndex];

			if (auto pVector = std::get_if<VectorBytesWriter>(&(it->writter)))
			{
				std::vector<std::byte>& bytes = (*pVector)->Data();
				buffer.pBuffer->CopyToGPU(bytes.data(), bytes.size());
			}
			else if (auto lambda = std::get_if<LambdaBytesWriter>(&(it->writter)))
			{
				eassert(buffer.pBuffer->IsMemoryCoherent(), "Lambda buffer writes require host-coherent memory");
				eassert(it->byteOffset < buffer.pBuffer->GetSizeInBytes(), "SSBO write offset out of range");
				auto pData = static_cast<std::byte*>(buffer.pBuffer->Map());
				(*lambda)(pData + it->byteOffset);
				buffer.pBuffer->Flush();

			}
			else
			{
				throw_error("Invalid Write Command");
			}
			
			//once it reaches 0 it will be eventually deleted
			it->dirtyFrames--;
			
			

		}

	}

	

	s_ptr<VulkanBuffer> GetBuffer(unsigned frameIndex, size_t uboIndex)
	{
		eassert(uboIndex < uboStates.size(), "Index out of range");
		return buffers[uboStates[uboIndex].bufferStartIndex + frameIndex].pBuffer;
	}

	void Dispose() {
		for (auto& elem : buffers)
		{
			elem.pBuffer->Delete();
		}
		buffers.clear();
		uboStates.clear();
		writes.clear();
		return;
	}


};
