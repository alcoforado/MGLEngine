#include "VulkanMemoryAllocator.h"
#include "VulkanLogicalDevice.h"
#include "VulkanPhysicalDevice.h"
#include "VulkanInstance.h"
#define VMA_IMPLEMENTATION
#include <MGLEngine.Vulkan/VulkanContext/vmausage.h>
#include <MGLEngine.Vulkan/VulkanUtils.h>


VulkanMemoryAllocator::VulkanMemoryAllocator(const VulkanLogicalDevice& device)
	:_device(device)
{
	VmaAllocatorCreateInfo allocatorCreateInfo = {};
	allocatorCreateInfo.flags = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT;
	allocatorCreateInfo.vulkanApiVersion = VK_API_VERSION_1_0;
	allocatorCreateInfo.physicalDevice = device.GetPhysicalDevice().GetHandle();
	allocatorCreateInfo.device = device.GetHandle();
	allocatorCreateInfo.instance = device.GetPhysicalDevice().GetVulkanInstance().GetHandle();

	VkResult err=vmaCreateAllocator(&allocatorCreateInfo, &_allocator);
	AssertVulkanSuccess(err);
}

VulkanMemoryAllocator::~VulkanMemoryAllocator()
{
	vmaDestroyAllocator(_allocator);
}

s_ptr<VulkanBuffer> VulkanMemoryAllocator::CreateBuffer(VkBufferCreateInfo* pCreateInfo, VmaAllocationCreateInfo* pAllocInfo)
{
	

	VkBuffer buffer;
	VmaAllocation allocation;
	VmaAllocationInfo allocInfoResult;
	auto err=vmaCreateBuffer(_allocator, pCreateInfo, pAllocInfo, &buffer, &allocation, &allocInfoResult);
	AssertVulkanSuccess(err);
	auto vb = s_new<VulkanBuffer>();
	vb->_buffer = buffer;
	vb->_size = pCreateInfo->size;
	vb->_usage = pCreateInfo->usage;
	vb->_allocation = allocation;
	vb->_allocationInfo = allocInfoResult;
	vb->_memType = _device.GetPhysicalDevice().GetMemoryProperties()[allocInfoResult.memoryType];
	vb->_deviceMemoryTypeIndex = allocInfoResult.memoryType;
	vb->_pAllocator = &_allocator;
	
	return vb;
}

s_ptr<VulkanBuffer> VulkanMemoryAllocator::CreateVertexBuffer(uint64_t sizeInBytes)
{
	VkBufferCreateInfo bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bufferInfo.pNext = nullptr;
	bufferInfo.size = sizeInBytes;
	bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	

	VmaAllocationCreateInfo allocInfo = {};
	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
	allocInfo.flags= VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;

	return CreateBuffer(&bufferInfo, &allocInfo);
}

s_ptr<VulkanBuffer> VulkanMemoryAllocator::CreateIndexBuffer(uint64_t numOfBytes)
{
	VkBufferCreateInfo bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bufferInfo.size = numOfBytes;
	bufferInfo.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;


	VmaAllocationCreateInfo allocInfo = {};
	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
	allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;

	return CreateBuffer(&bufferInfo, &allocInfo);
	
}




s_ptr<VulkanBuffer> VulkanMemoryAllocator::CreateStagingBuffer(uint64_t sizeInBytes)
{
	VkBufferCreateInfo bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bufferInfo.size = sizeInBytes;
	bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;


	VmaAllocationCreateInfo allocInfo = {};
	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
	allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;

	return CreateBuffer(&bufferInfo, &allocInfo);
}


s_ptr<VulkanBuffer> VulkanMemoryAllocator::CreateUniformBuffer(uint64_t sizeInBytes)
{
	VkBufferCreateInfo bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bufferInfo.size = sizeInBytes;
	bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;


	VmaAllocationCreateInfo allocInfo = {};
	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
	allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;

	return CreateBuffer(&bufferInfo, &allocInfo);
}

s_ptr<VulkanBuffer> VulkanMemoryAllocator::CreateSSOBuffer(uint64_t sizeInBytes)
{
	VkBufferCreateInfo bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bufferInfo.size = sizeInBytes;
	bufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;


	VmaAllocationCreateInfo allocInfo = {};
	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
	allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;

	return CreateBuffer(&bufferInfo, &allocInfo);
}


s_ptr<VulkanImage> VulkanMemoryAllocator::CreateImageBuffer(VkImageCreateInfo imgInfo)
{
	VkImage image;
	VmaAllocation allocation;
	VmaAllocationInfo allocationInfo;

	VmaAllocationCreateInfo allocCreateInfo = {};
	allocCreateInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
	
	VkResult result=vmaCreateImage(_allocator, &imgInfo, &allocCreateInfo, &image, &allocation, &allocationInfo);
	AssertVulkanSuccess(result);

	

	return s_new<VulkanImage>(this, image, imgInfo,allocation, allocationInfo);

}



