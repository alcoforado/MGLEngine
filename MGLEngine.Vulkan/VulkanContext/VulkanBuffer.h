#pragma once
#include <vulkan/vulkan.h>
#include <MGLEngine.Vulkan/VulkanContext/vmausage.h>
#include <MGLEngine.Vulkan/VulkanContext/VulkanMemoryProperties.h>
#include <vector>
class VulkanMemoryAllocator;
class VulkanBuffer {
	friend class VulkanMemoryAllocator;
private:

	VkBuffer _buffer;
	VkDeviceSize _size;
	VmaAllocator* _pAllocator;
	VulkanMemoryProperties _memType;
	uint32_t _deviceMemoryTypeIndex;
	VkBufferUsageFlags _usage;
	VmaAllocation _allocation;
	VmaAllocationInfo _allocationInfo;
	void* _pMappedData;
	void Unmap(); //you only unmap when you need to delete the buffer. So it is private.

	
public:
	
	VulkanBuffer() {
		_memType = {};
		_pAllocator = nullptr;
		_pMappedData = nullptr;
		_buffer = VK_NULL_HANDLE;
		_size = 0;
	}
	

	~VulkanBuffer();

	VkBuffer GetHandle() {
		return _buffer;
	}
	void* Map();


	bool Empty() {
		return _size == 0;
	}

	VkDeviceSize GetSizeInBytes() {
		return _size;
	}

	void CopyToGPU(const void* pData, uint64_t sizeInBytes);
	void CopyToGPU(const std::vector<std::byte>& src);
	
	//Flush the content to CPU
	void Flush();
	void Flush(size_t startByteOffset, size_t sizeInBytes);
	bool IsMemoryCoherent();
	void Delete();
	

};