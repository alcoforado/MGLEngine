#include "VulkanGL.h"
#include<algorithm>
#include <MGLEngine.Shared/Utils/Exception.h>
#include <MGLEngine.Vulkan/VulkanUtils.h>
#include <MGLEngine.Shared/Utils/utils.h>
#include <MGLEngine.Shared/Utils/eassert.h>
#include <MGLEngine.Vulkan/VulkanContext/VulkanCommandBuffer.h>
#include <MGLEngine.Vulkan/VulkanContext/VulkanMappings.h>
#include "VulkanContext/VulkanDrawContext.h"

using namespace MGL;



MGL::VulkanGL::VulkanGL(s_ptr<MWindow> pWindow, AppConfiguration coptions)
	:  _vulkanConfiguration(coptions),
	_ubos(coptions.SwapChainSize)
{
	uint32_t vulkanVersion = VK_MAKE_API_VERSION(0, _vulkanConfiguration.MajorVersion, _vulkanConfiguration.MinorVersion, _vulkanConfiguration.PatchVersion);
	_pWindow = pWindow;
	_nFramesInFlight = coptions.SwapChainSize;
	_vFrames.resize(coptions.SwapChainSize);
	_vImageBufferData.resize(coptions.SwapChainSize);
	_pVulkanInstance = new VulkanInstance(
		_vulkanConfiguration.Name,
		_vulkanConfiguration.EnableDebug,
		vulkanVersion);
	ChoosePhysicalDevice();
	CreateVulkanSurface();
	CreateLogicalDevice();
	CreateVulkanMemoryAllocator();
	CreateCommandBuffers();
	CreateSwapChain();
	CreateSyncObjects();
}

void VulkanGL::LoadShaders(std::vector<ShaderContext>& shaders, MGLContainer &mglContainer)
{
	auto& bindingTable = *(mglContainer.GetResourceManager().GetGlobalBindingsTable());
	CreateDescriptorSetLayout(bindingTable);
	CreateDescritorPool(bindingTable);
	CreateBindedResources(bindingTable);
	CreateDescriptorSets();
	UpdateDescriptorSets(bindingTable);
	for (auto& ctx : shaders)
	{
		VulkanShaderData shaderData;
		shaderData.pipeline = CreatePipeline(ctx,bindingTable);
		_vVulkanShaderData.push_back(shaderData);
		ctx.glId = GLID(GLID_VULKAN_TYPES::SHADER_DATA, _vVulkanShaderData.size() - 1);

		if (ctx.GetConfiguration().enableDepth)
		{ 
			CreateDepthBufferOnce(); 
		}

	}
	CreateRenderingInfo();




}







#pragma region Init Aux Functions
void MGL::VulkanGL::CreateVulkanSurface() {
	_pVulkanSurface = new VulkanSurface(_pVulkanInstance, _pWindow);
}



void MGL::VulkanGL::CreateLogicalDevice() {
	int32_t graphicQueueIndex = _pPhysicalDevice->FindQueueFamilyIndex([](auto family) {
		return family.IsGraphic && family.SupportPresentation;
		});
	if (graphicQueueIndex == -1) {
		throw new Exception("No suitable graphic queue found that supports presentation.");
	}
	_pLogicalDevice = new VulkanLogicalDevice(*_pPhysicalDevice, graphicQueueIndex);
	_pByteCodeCollection = new ByteCodeCollection(_pLogicalDevice);

}

void MGL::VulkanGL::CreateSwapChain() {

	VulkanSwapChainOptions options{
		.NBuffers = _vulkanConfiguration.SwapChainSize,
		.VSync = _vulkanConfiguration.VSync,
	};
	_pSwapChain = new VulkanSwapChain(*_pVulkanSurface, *_pLogicalDevice, options);

}


void MGL::VulkanGL::CreateDepthBufferOnce()
{
	_needDepthBuffer = true;
	auto nImages=_pSwapChain->NImages();
	if (!_depthBuffers.empty())
		return;
	for (int i = 0; i < nImages; i++)
	{
		VkImageCreateInfo imageInfo{};
		imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
		imageInfo.imageType = VK_IMAGE_TYPE_2D;
		imageInfo.extent.width = _pSwapChain->GetExtent2D().width;
		imageInfo.extent.height = _pSwapChain->GetExtent2D().width;
		imageInfo.extent.depth = 1;
		imageInfo.mipLevels = 1;
		imageInfo.arrayLayers = 1;
		imageInfo.format = _pLogicalDevice->GetPhysicalDevice().DepthFormat();
		imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
		imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
		imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
		imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

		s_ptr<VulkanImage> image = _pMemoryAllocator->CreateImageBuffer(imageInfo);

		VkImageViewCreateInfo viewInfo{};
		viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
		viewInfo.image = image->GetHandle();
		viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
		viewInfo.format = imageInfo.format;
		viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		VkImageView imageView;
		VkResult result = vkCreateImageView(_pLogicalDevice->GetHandle(), &viewInfo, nullptr, &imageView);
		AssertVulkanSuccess(result);

		_depthBuffers.push_back(
			DepthBuffer{
			.pImage = image,
			.depthView = imageView
		});

	}

	

}

void MGL::VulkanGL::CreateRenderingInfo()
{
	_vRenderingInfo.clear();
	_vRenderingInfo.resize(_pSwapChain->NImages());
	for (int i = 0; i < _pSwapChain->NImages(); i++)
	{
		VkImageView imgView = _pSwapChain->GetImageViews()[i];
		RenderingInfo& renderingInfo = _vRenderingInfo[i];





		// Set to a struct if using stencil
//Color Attachment
		VkRenderingAttachmentInfo& colorAttachment = renderingInfo.colorAttachment;

		colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
		colorAttachment.imageView = imgView;
		colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;  // <-- Enforces the clear operation
		colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		colorAttachment.clearValue.color.float32[0] = 0.0f;
		colorAttachment.clearValue.color.float32[0] = 0.0f;
		colorAttachment.clearValue.color.float32[0] = 0.0f;
		colorAttachment.clearValue.color.float32[0] = 1.0f;
		colorAttachment.clearValue.depthStencil.depth = 0.0;
		colorAttachment.clearValue.depthStencil.stencil = 0;

		if (!_depthBuffers.empty()) //if we have depth buffer created
		{
			VkRenderingAttachmentInfo& depthAttachment = renderingInfo.depthAttachment;

			depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
			depthAttachment.pNext = NULL;
			depthAttachment.imageView = _depthBuffers[i].depthView;
			depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
			depthAttachment.resolveMode = VK_RESOLVE_MODE_NONE;
			depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;               // <-- Crucial for clearing depth
			depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;             // Or DONT_CARE if not needed next frame
			depthAttachment.clearValue.depthStencil.depth = 1.0;
			depthAttachment.clearValue.depthStencil.stencil = 0;

		}

		renderingInfo.vkRenderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
		renderingInfo.vkRenderingInfo.pNext = NULL;
		renderingInfo.vkRenderingInfo.renderArea = { { 0, 0 },{ _pSwapChain->GetExtent2D().width, _pSwapChain->GetExtent2D().height } };
		renderingInfo.vkRenderingInfo.layerCount = 1;
		renderingInfo.vkRenderingInfo.viewMask = 0;
		renderingInfo.vkRenderingInfo.pDepthAttachment = this->_needDepthBuffer ?  &renderingInfo.depthAttachment : nullptr;
		renderingInfo.vkRenderingInfo.pStencilAttachment = NULL;
		renderingInfo.vkRenderingInfo.colorAttachmentCount = 1;
		renderingInfo.vkRenderingInfo.pColorAttachments = &renderingInfo.colorAttachment;


		

		
	}
}


void MGL::VulkanGL::ResizeSwapChain()
{

	auto _wSize = _pWindow->Size();

	while (_wSize.width == 0 || _wSize.height == 0) {
		glfwWaitEvents();
		_wSize = _pWindow->Size();
	}

	_pLogicalDevice->WaitToBeIdle();

	if_free(_pSwapChain);
	this->DestroyFramebuffer();
	this->DestroySyncObjects();
	if (this->_needDepthBuffer)
		this->DestroyDepthBuffer();
	
	this->CreateSwapChain();
	
	if (this->_needDepthBuffer)
		this->CreateDepthBufferOnce();
	this->CreateRenderingInfo();
	this->CreateSyncObjects();
}

void MGL::VulkanGL::CreateCommandBuffers()
{
	_pCommandPool = new VulkanCommandPool(*_pLogicalDevice);
	for (auto &frame : _vFrames)
		frame._pCommandBuffer = new VulkanCommandBuffer(_pCommandPool);
}



void MGL::VulkanGL::CreateSyncObjects()
{
	for (auto &slot : _vFrames)
	{
		slot._pInFlightFence           = new VulkanFence(_pLogicalDevice, true);
		slot._pImageAvailableSemaphore = new VulkanSemaphore(_pLogicalDevice);
	}

	for (auto& frame : _vImageBufferData)
	{
		frame._pRenderFinishedSemaphore = new VulkanSemaphore(_pLogicalDevice);
	}
}

void MGL::VulkanGL::CreateCommandPool()
{
	_pCommandPool = new VulkanCommandPool(*_pLogicalDevice);

}



void MGL::VulkanGL::CreateBindedResources(GlobalBindingsTable& tbl)
{
	for (auto& sampler : tbl.GetSampler2DBindings())
	{
		sampler.glId = CreateTextureSampler(sampler);


	}
}





void MGL::VulkanGL::CreateVulkanMemoryAllocator()
{
	_pMemoryAllocator = new VulkanMemoryAllocator(*_pLogicalDevice);
}

int deviceScore(const VulkanPhysicalDevice& device) {
	int score = 0;
	// Example criteria for scoring
	if (device.IsDiscrete()) {
		score += 5000; // Prefer discrete GPUs
	}
	if (device.IsIntegrated())
	{
		score += 4000;
	}
	if (device.IsCPU()) {
		score += 3000; // Least preferred
	}
	if (device.IsVirtual()) {
		score = +2000;
	}
	if (device.HasComputeQueue()) {
		score += 500;
	}


	return score;
}

void MGL::VulkanGL::ChoosePhysicalDevice()
{
	auto& v = _pVulkanInstance->GetPhysicalDevices();
	std::vector<int> suitableDevices;
	for (int i = 0; i < v.size(); i++) {
		suitableDevices.push_back(i);

	}
	std::sort(suitableDevices.begin(), suitableDevices.end(), [v](int a, int b) {
		int scoreA = deviceScore(v[a]);
		int scoreB = deviceScore(v[b]);
		if (scoreA == scoreB)
		{
			return v[a].GetProperties().limits.maxImageDimension1D > v[b].GetProperties().limits.maxImageDimension1D;
		}
		return scoreA > scoreB;
		});
	_pPhysicalDevice = &(v[suitableDevices[0]]);
}
#pragma endregion



#pragma region Shaders Pipeline Creation 

std::vector<VkVertexInputBindingDescription> MGL::VulkanGL::CreatePipelineVertexInputBinding(const VerticeDataLayout& bindingManager)
{
	std::vector<VkVertexInputBindingDescription> result;
	result.push_back({
		.binding = 0,
		.stride = (uint32_t)bindingManager.GetStride(),
		.inputRate = VK_VERTEX_INPUT_RATE_VERTEX
		});
	return result;
}

std::vector<VkVertexInputAttributeDescription> MGL::VulkanGL::CreatePipelineVertexInputAttributes(const VerticeDataLayout& binding)
{

	std::vector<VkVertexInputAttributeDescription> result;
	for (const auto& attr : binding.GetVertexAttributes())
	{
		VkVertexInputAttributeDescription elem = {
			.location = attr.location,
			.binding = 0,
			.format = VulkanMappings::MapFormat(attr.type),
			.offset = static_cast<uint32_t>(attr.offset)
		};
		result.push_back(elem);
	}
	return result;
}

VkShaderModule VulkanGL::CreatePipelineShader(ShaderByteCode byteCode)
{
	return _pByteCodeCollection->AddByteCode(byteCode.byteCode, byteCode.size);

}



void MGL::VulkanGL::Serialize(ShaderContext& ctx, MGLContainer& mglContainer)
{
	auto& shaderData = _vVulkanShaderData[ctx.glId.index];



	auto result = ctx.Serialize(
		shaderData.verticeBuffer == nullptr ? nullptr : static_cast<uint8_t*>(shaderData.verticeBuffer->Map()),
		shaderData.verticeBuffer == nullptr ? 0 : shaderData.verticeBuffer->GetSizeInBytes(),
		shaderData.indicesBuffer == nullptr ? nullptr : static_cast<uint8_t*>(shaderData.indicesBuffer->Map()),
		shaderData.indicesBuffer == nullptr ? 0 : shaderData.indicesBuffer->GetSizeInBytes(), mglContainer);
	if (result.Written)
	{
		shaderData.verticeBuffer->Flush();
		shaderData.indicesBuffer->Flush();
	}
	if (result.NeedResize)
	{
		if (shaderData.verticeBuffer!=nullptr)
			shaderData.indicesBuffer->Delete();
		if (shaderData.indicesBuffer!=nullptr)
			shaderData.verticeBuffer->Delete();
		shaderData.verticeBuffer = _pMemoryAllocator->CreateVertexBuffer(result.VerticeDataSizeInBytes);
		shaderData.indicesBuffer = _pMemoryAllocator->CreateIndexBuffer(result.IndexDataSizeInBytes);
		Serialize(ctx, mglContainer);
	}

}

void MGL::VulkanGL::WriteCommandBuffer(uint32_t frameIndex,ShaderContext& ctx, VulkanCommandBuffer& commandBuffer,MGLContainer &mglContainer)
{
	if (ctx.GetTotalVertices() == 0)
		return;
	auto& vkShaderData = _vVulkanShaderData[ctx.glId.index];

	commandBuffer.BindGraphicsPipeline(vkShaderData.pipeline.handle);
	commandBuffer.BindDescriptorSetsToGraphicPipeline(vkShaderData.pipeline.layout, _vkDescriptorSets[frameIndex]);
	commandBuffer.BindVertexBuffer(vkShaderData.verticeBuffer->GetHandle());
	commandBuffer.BindIndexBuffer(vkShaderData.indicesBuffer->GetHandle());
	for (auto& drawingElement : ctx.GetDrawingElements())
	{
		VulkanDrawContext drawContext(vkShaderData,commandBuffer, ctx, drawingElement);
		drawingElement.pObject->Draw(drawContext);

	}
}

VulkanPipelineData VulkanGL::CreatePipeline(ShaderContext& ctx, GlobalBindingsTable &globalBindingTable)
{
	auto& config = ctx.GetConfiguration();
	const VerticeDataLayout& binding = ctx.GetVerticeDataLayout();

	VkPipelineShaderStageCreateInfo VertShaderStageInfo = {};
	VertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	VertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
	VertShaderStageInfo.module = CreatePipelineShader(config.verticeShader);
	VertShaderStageInfo.pName = "main";

	VkPipelineShaderStageCreateInfo FragShaderStageInfo = {};
	FragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	FragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	FragShaderStageInfo.module = CreatePipelineShader(config.fragmentShader);
	FragShaderStageInfo.pName = "main";

	std::vector<VkPipelineShaderStageCreateInfo> ShaderStages;
	ShaderStages.push_back(VertShaderStageInfo);
	ShaderStages.push_back(FragShaderStageInfo);




	VkPipelineInputAssemblyStateCreateInfo InputAssembly;
	InputAssembly = {};
	InputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	InputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	InputAssembly.primitiveRestartEnable = VK_FALSE;

	VkPipelineViewportStateCreateInfo ViewportState = {};
	ViewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	ViewportState.viewportCount = 1;
	ViewportState.pViewports = nullptr;
	ViewportState.scissorCount = 1;
	ViewportState.pScissors = nullptr;

	VkDynamicState DynamicStates[] = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR
	};

	VkPipelineDynamicStateCreateInfo DynamicState = {};
	DynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	DynamicState.dynamicStateCount = 2;
	DynamicState.pDynamicStates = DynamicStates;

	VkPipelineRasterizationStateCreateInfo Rasterizer = {};
	Rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	Rasterizer.depthClampEnable = VK_FALSE;
	Rasterizer.rasterizerDiscardEnable = VK_FALSE;
	Rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
	Rasterizer.lineWidth = 1.0f;
	Rasterizer.cullMode = config.enableCulling ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_NONE;
	Rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
	Rasterizer.depthBiasEnable = VK_FALSE;
	Rasterizer.depthBiasConstantFactor = 0.0f; // Optional
	Rasterizer.depthBiasClamp = 0.0f; // Optional
	Rasterizer.depthBiasSlopeFactor = 0.0f; // Optional

	VkPipelineMultisampleStateCreateInfo Multisampling = {};
	Multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	Multisampling.sampleShadingEnable = VK_FALSE;
	Multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	Multisampling.minSampleShading = 1.0f; // Optional
	Multisampling.pSampleMask = nullptr; /// Optional
	Multisampling.alphaToCoverageEnable = VK_FALSE; // Optional
	Multisampling.alphaToOneEnable = VK_FALSE; // Optional

	VkPipelineColorBlendAttachmentState ColorBlendAttachment = {};
	ColorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
	ColorBlendAttachment.blendEnable = VK_FALSE;
	ColorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
	ColorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
	ColorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD; // Optional
	ColorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
	ColorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
	ColorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD; // Optional

	VkPipelineColorBlendStateCreateInfo ColorBlending = {};
	ColorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	ColorBlending.logicOpEnable = VK_FALSE;
	ColorBlending.logicOp = VK_LOGIC_OP_COPY; // Optional
	ColorBlending.attachmentCount = 1;
	ColorBlending.pAttachments = &ColorBlendAttachment;
	ColorBlending.blendConstants[0] = 0.0f; // Optional
	ColorBlending.blendConstants[1] = 0.0f; // Optional
	ColorBlending.blendConstants[2] = 0.0f; // Optional
	ColorBlending.blendConstants[3] = 0.0f; // Optional

	//
	VkPipelineVertexInputStateCreateInfo _pipelineVertexInputState = {};
	auto bindingDescriptions = CreatePipelineVertexInputBinding(binding);
	auto attributeDescriptions = CreatePipelineVertexInputAttributes(binding);
	_pipelineVertexInputState.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	_pipelineVertexInputState.vertexBindingDescriptionCount = static_cast<uint32_t>(bindingDescriptions.size());
	_pipelineVertexInputState.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
	_pipelineVertexInputState.pVertexBindingDescriptions = bindingDescriptions.data();
	_pipelineVertexInputState.pVertexAttributeDescriptions = attributeDescriptions.data();

	//Shader push constant
	auto pc=ctx.GetConfiguration().pushConstant;
	VkPushConstantRange pushConstantRange{};
	if (pc.Defined())
	{
		pushConstantRange.stageFlags = VulkanMappings::Map(pc.stage); // The stages that will read this data
		pushConstantRange.offset = 0;                             // Offset in bytes from the start of the push constant block
		pushConstantRange.size = static_cast<uint32_t>(pc.size);
	}
	//PipelineLayout 
	VkPipelineLayoutCreateInfo vkPipelineLayoutInfo{};
	vkPipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	vkPipelineLayoutInfo.setLayoutCount = 1;
	vkPipelineLayoutInfo.pSetLayouts = &_descriptorSetLayout;
	vkPipelineLayoutInfo.pushConstantRangeCount = pc.Defined() ? 1 : 0;
	vkPipelineLayoutInfo.pPushConstantRanges = pc.Defined() ? &pushConstantRange : nullptr;
	VkPipelineLayout vkPipelineLayout;
	auto err = vkCreatePipelineLayout(_pLogicalDevice->GetHandle(), &vkPipelineLayoutInfo, nullptr, &vkPipelineLayout);
	AssertVulkanSuccess(err);


	VkPipelineRenderingCreateInfo pipelineRenderingInfo{};
	VkFormat formats = _pSwapChain->GetImageFormat();
	pipelineRenderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	pipelineRenderingInfo.colorAttachmentCount = 1;
	pipelineRenderingInfo.pColorAttachmentFormats = &formats;
	if (this->_needDepthBuffer)
		pipelineRenderingInfo.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT; // Optional


	//Depth Create info
	VkPipelineDepthStencilStateCreateInfo depthInfo = {};
	depthInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthInfo.pNext = nullptr;
	depthInfo.depthTestEnable = config.enableDepth ? VK_TRUE : VK_FALSE;
	depthInfo.depthWriteEnable = VK_TRUE;
	depthInfo.depthCompareOp = VK_COMPARE_OP_LESS;
	depthInfo.depthBoundsTestEnable = VK_FALSE;
	depthInfo.minDepthBounds = 0.0f; // Optional
	depthInfo.maxDepthBounds = 1.0f; // Optional
	depthInfo.stencilTestEnable = VK_FALSE;
	


	//Create Pipeline
	VkGraphicsPipelineCreateInfo pipelineInfo = {};
	pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineInfo.stageCount = static_cast<uint32_t>(ShaderStages.size());
	pipelineInfo.pStages = ShaderStages.data();
	pipelineInfo.pVertexInputState = &_pipelineVertexInputState;
	pipelineInfo.pInputAssemblyState = &InputAssembly;

	pipelineInfo.renderPass = VK_NULL_HANDLE;
	pipelineInfo.subpass = 0;
	pipelineInfo.pNext = &pipelineRenderingInfo;


	pipelineInfo.pViewportState = &ViewportState;
	pipelineInfo.pRasterizationState = &Rasterizer;
	pipelineInfo.pMultisampleState = &Multisampling;
	pipelineInfo.pColorBlendState = &ColorBlending;
	pipelineInfo.pDynamicState = &DynamicState;
	pipelineInfo.layout = vkPipelineLayout;
	pipelineInfo.basePipelineHandle = VK_NULL_HANDLE; // Optional
	pipelineInfo.basePipelineIndex = -1; // Optional
	pipelineInfo.pDepthStencilState = config.enableDepth ?  &depthInfo : nullptr ;
	VkPipeline vkPipeline;
	auto err1 = vkCreateGraphicsPipelines(_pLogicalDevice->GetHandle(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &vkPipeline);
	AssertVulkanSuccess(err1);
	return  {
		.handle = vkPipeline,
		.layout = vkPipelineLayout
	};
}


#pragma endregion




void MGL::VulkanGL::ProcessEngineCommandQueue(const CommandQueue &queue)
{
	for (auto& cmd : queue.uboCommands)
	{
		this->_ubos.ScheduleWriteOperation(cmd);
	}
	this->_ubos.ProcessWriteOperations(_currentFrameInFlight);
	
}


void MGL::VulkanGL::Draw(std::vector<ShaderContext>& shaders, MGLContainer& mglContainer, const CommandQueue& queue)
{
	auto& frame = _vFrames[_currentFrameInFlight];
	frame._pInFlightFence->Wait();

	auto imageIndexResult = _pSwapChain->NextImagePipelineAsync(frame._pImageAvailableSemaphore);

	if (imageIndexResult.bNeedResize)
	{
		this->ResizeSwapChain();
		return;
	}
	uint32_t imageIndex = imageIndexResult.index;
	VkImage framebuffer= _pSwapChain->GetCurrentImage();
	auto& imageData = _vImageBufferData[imageIndex];
	ProcessEngineCommandQueue(queue);

	VulkanCommandBuffer* pCommandBuffer = frame._pCommandBuffer;
	(*pCommandBuffer)
		.Reset()
		.Begin()
		.ImageMemoryBarrier(_barriers.ColorTransitionToRendering(framebuffer));
	if (!_depthBuffers.empty())
	{
		pCommandBuffer->ImageMemoryBarrier(_barriers.DepthTransitionToRendering(_depthBuffers[imageIndex].pImage->GetHandle()));
	}
	(*pCommandBuffer)
		.BeginRendering(_vRenderingInfo[imageIndex].vkRenderingInfo)
		.SetViewportAndScissor(_pSwapChain->GetExtent2D());

	for (auto& ctx : shaders)
	{
		Serialize(ctx, mglContainer);
		WriteCommandBuffer(_currentFrameInFlight,ctx, *pCommandBuffer,mglContainer);
	}
	pCommandBuffer->EndRendering();
	pCommandBuffer->ImageMemoryBarrier(_barriers.ColorTransitionToPresentation(framebuffer));
	pCommandBuffer->End();
	_vFrames[_currentFrameInFlight]._pInFlightFence->Reset();
	_pLogicalDevice->GetGraphicQueue().Submit(
		pCommandBuffer,
		imageData._pRenderFinishedSemaphore, //signal when finished
		frame._pImageAvailableSemaphore, //wait on
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, //stage to wait
		frame._pInFlightFence //fence to signal		
	);
	auto vkResult = _pLogicalDevice->GetGraphicQueue().Present(_pSwapChain->GetHandle(), imageIndex, imageData._pRenderFinishedSemaphore);
	if (vkResult == VK_ERROR_OUT_OF_DATE_KHR || vkResult == VK_SUBOPTIMAL_KHR) {
		ResizeSwapChain();
		return;
	}
	else {
		AssertVulkanSuccess(vkResult);
	}
	_currentFrameInFlight = (_currentFrameInFlight + 1) % _vFrames.size();

}

void* MGL::VulkanGL::GetBufferContent(GLID resource)
{
	eassert(resource.type == GLID_VULKAN_TYPES::UBO, "This resource cannot have its memory accessed yet, implementatin missing");
	eassert(resource.index < _ubos.buffers.size(), "Invalid Ubo index");
	return _ubos.GetBuffer(_currentFrameInFlight,resource.index)->Map();
}

#pragma region DescriporSet Configurations

void VulkanGL::CreateDescritorPool(GlobalBindingsTable& tbl)
{
	std::vector<VkDescriptorPoolSize> poolSizes;

	if (tbl.GetSampler2DBindings().size() > 0)
	{
		poolSizes.push_back(VkDescriptorPoolSize{
			.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.descriptorCount = static_cast<uint32_t>(tbl.GetSampler2DBindings().size() * _nFramesInFlight)
			});
	}

	size_t nSSBO = tbl.CountSSBO();
	if (nSSBO > 0)
	{
		poolSizes.push_back(VkDescriptorPoolSize{
			.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
			.descriptorCount = static_cast<uint32_t>(nSSBO * _nFramesInFlight)
			});
	}
	if (tbl.GetUboBindings().size() - nSSBO > 0)
	{
		poolSizes.push_back(VkDescriptorPoolSize{
			.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.descriptorCount = static_cast<uint32_t>(tbl.GetUboBindings().size() * _nFramesInFlight)
			});
	}



	VkDescriptorPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
	poolInfo.pPoolSizes = poolSizes.data();
	poolInfo.maxSets = _nFramesInFlight;

	auto vkResult = vkCreateDescriptorPool(_pLogicalDevice->GetHandle(), &poolInfo, nullptr, &_descriptorPool);
	AssertVulkanSuccess(vkResult);

}

void VulkanGL::CreateDescriptorSetLayout(GlobalBindingsTable& tbl)
{
	std::vector<VkDescriptorSetLayoutBinding> vulkanBindings;
	for (const auto& sampler : tbl.GetSampler2DBindings())
	{
		VkDescriptorSetLayoutBinding layout{
			.binding = sampler.binding,
			.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.descriptorCount = 1,
			.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
			.pImmutableSamplers = nullptr,
		};
		vulkanBindings.push_back(layout);
	};

	for (const auto& ubo : tbl.GetUboBindings())
	{
		VkDescriptorSetLayoutBinding layout{
			.binding = ubo.binding,
			.descriptorType = ubo.HasDynamicArray() ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.descriptorCount = 1,
			.stageFlags = VulkanMappings::Map(ubo.stage),
			.pImmutableSamplers = nullptr,
		};
		vulkanBindings.push_back(layout);
	}


	//Finally assign all the layouts
	VkDescriptorSetLayoutCreateInfo layoutInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = static_cast<uint32_t>(vulkanBindings.size()),
		.pBindings = vulkanBindings.data()
	};

	//Create Descrirptor Set Layout
	auto vkResult = vkCreateDescriptorSetLayout(_pLogicalDevice->GetHandle(), &layoutInfo, nullptr, &_descriptorSetLayout);
	AssertVulkanSuccess(vkResult);

}


void MGL::VulkanGL::CreateDescriptorSets()
{
	std::vector< VkDescriptorSetLayout> layouts(_nFramesInFlight, _descriptorSetLayout);
	VkDescriptorSetAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	allocInfo.descriptorPool = _descriptorPool;
	allocInfo.descriptorSetCount = _nFramesInFlight;
	allocInfo.pSetLayouts = layouts.data();

	_vkDescriptorSets.resize(_nFramesInFlight);
	auto result = vkAllocateDescriptorSets(_pLogicalDevice->GetHandle(), &allocInfo, _vkDescriptorSets.data());
	AssertVulkanSuccess(result);
}

void MGL::VulkanGL::UpdateDescriptorSets(GlobalBindingsTable& tbl)
{
	std::vector<VkWriteDescriptorSet> writes;
	writes.reserve(tbl.NBindings() * _nFramesInFlight);
	std::deque<VkDescriptorImageInfo> imgInfos;
	std::deque<VkDescriptorBufferInfo> bufferInfos;
	uint32_t frameIndex = 0;
	for (auto ds : _vkDescriptorSets)
	{

		for (const auto& sampler : tbl.GetSampler2DBindings())
		{
			eassert(!sampler.glId.Undefined(), "Sampler Undefined");

			VkDescriptorImageInfo imageInfo{};
			imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
			imageInfo.imageView = _vImages[sampler.resources[0].glId.index].view;
			imageInfo.sampler = _vSamplers[sampler.glId.index];
			imgInfos.push_back(imageInfo);

			VkWriteDescriptorSet write{};

			write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			write.pNext = nullptr;
			write.dstSet = ds;
			write.dstBinding = sampler.binding;
			write.dstArrayElement = 0;
			write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			write.descriptorCount = 1;
			write.pImageInfo = &(imgInfos.back());
			writes.push_back(write);
		};


		for (const auto& ubo : tbl.GetUboBindings())
		{
			eassert(!ubo.glId.Undefined(), "UBO not created yet");

			VkDescriptorBufferInfo bufferInfo{};
			bufferInfo.buffer = _ubos.GetBuffer(frameIndex, ubo.glId.index)->GetHandle();
			bufferInfo.offset = 0;
			bufferInfo.range = ubo.totalSize();
			bufferInfos.push_back(bufferInfo);

			VkWriteDescriptorSet write{};

			write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			write.pNext = nullptr;
			write.dstSet = ds;
			write.dstBinding = ubo.binding;
			write.dstArrayElement = 0;
			write.descriptorType = ubo.HasDynamicArray() ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			write.descriptorCount = 1;
			write.pBufferInfo = &(bufferInfos.back());
			writes.push_back(write);
		};


		frameIndex++;
	}
	vkUpdateDescriptorSets(_pLogicalDevice->GetHandle(), static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr);


}

#pragma endregion

#pragma region Texture Loading
VkFormat MGL::VulkanGL::MapToVulkanFormat(ImageFormat format)
{
	switch (format)
	{
	case ImageFormat::R8G8B8A8:
		return VK_FORMAT_R8G8B8A8_SRGB;
	case ImageFormat::R8:
		return VK_FORMAT_R8_UNORM;
	default:
		throw_error("Unknown ImageFormat");
	}
}

GLID MGL::VulkanGL::LoadTexture(ITexImage& img)
{
	eassert(img.data != nullptr, std::format("failed to load texture image"));
	VkFormat format = MapToVulkanFormat(img.format);
	VkDeviceSize imageSize = static_cast<VkDeviceSize>(img.texWidth) * img.texHeight * VulkanImage::GetTexelSize(format);

	s_ptr<VulkanBuffer> stagingBuffer = _pMemoryAllocator->CreateStagingBuffer(imageSize);
	stagingBuffer->CopyToGPU(img.data, imageSize);

	VkImageCreateInfo imageInfo{};
	imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	imageInfo.imageType = VK_IMAGE_TYPE_2D;
	imageInfo.extent.width = static_cast<uint32_t>(img.texWidth);
	imageInfo.extent.height = static_cast<uint32_t>(img.texHeight);
	imageInfo.extent.depth = 1;
	imageInfo.mipLevels = 1;
	imageInfo.arrayLayers = 1;
	imageInfo.format = format;
	imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
	imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
	imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
	imageInfo.flags = 0; // Optional

	VulkanImageData res;
	res.image = _pMemoryAllocator->CreateImageBuffer(imageInfo);

	auto pCommandBuffer = _pLogicalDevice->GetGraphicQueue().CreateCommandBuffer();
	pCommandBuffer->BeginOnce();
	pCommandBuffer->TransitionImageToCopyTarget(*res.image);
	pCommandBuffer->End();
	_pLogicalDevice->GetGraphicQueue().Submit(*pCommandBuffer);
	_pLogicalDevice->WaitToBeIdle();

	pCommandBuffer->BeginOnce();
	pCommandBuffer->CopyToImage(*stagingBuffer, *res.image);
	pCommandBuffer->TransitionImageToFinalLayout(*res.image);
	pCommandBuffer->End();
	_pLogicalDevice->GetGraphicQueue().Submit(*pCommandBuffer);
	_pLogicalDevice->WaitToBeIdle();
	pCommandBuffer->Delete();

	VkImageViewCreateInfo viewInfo{};
	viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	viewInfo.image = res.image->GetHandle();
	viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
	viewInfo.format = format;
	viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	viewInfo.subresourceRange.baseMipLevel = 0;
	viewInfo.subresourceRange.levelCount = 1;
	viewInfo.subresourceRange.baseArrayLayer = 0;
	viewInfo.subresourceRange.layerCount = 1;

	VkImageView imageView;
	VkResult result = vkCreateImageView(_pLogicalDevice->GetHandle(), &viewInfo, nullptr, &imageView);
	AssertVulkanSuccess(result);
	res.view = imageView;

	auto id = this->_vImages.size();
	this->_vImages.push_back(res);
	stagingBuffer->Delete();
	return GLID(GLID_VULKAN_TYPES::IMAGE, id);

}


GLID MGL::VulkanGL::CreateUbo(UboBinding &ubo)
{
	eassert(ubo.sizeOfDataType > 0, std::format("Error on binding {}, size not defined", ubo.name));
	eassert(ubo.initValue.size() != 0, std::format("Error on binding {}, initValue not defined", ubo.name));
	eassert(ubo.initValue.size() == ubo.totalSize(), std::format("Error initValue incompatible with ubo {} size", ubo.name));
	std::vector<s_ptr<VulkanBuffer>> buffers;
	
	for (unsigned i=0;i<_nFramesInFlight;i++)
	{
		s_ptr<VulkanBuffer> pBuffer = nullptr;
		if (ubo.HasDynamicArray())
		{
			pBuffer = _pMemoryAllocator->CreateSSOBuffer(ubo.totalSize());
		}
		else {
			pBuffer = _pMemoryAllocator->CreateUniformBuffer(ubo.totalSize());

		}
		pBuffer->CopyToGPU(ubo.initValue.data(), ubo.initValue.size());
		buffers.push_back(pBuffer);
	};
	size_t index = _ubos.AddUbo(buffers);

	return GLID(GLID_VULKAN_TYPES::UBO, index);
}



GLID MGL::VulkanGL::CreateTextureSampler(const Sampler2DBinding& sampler)
{
	VkSamplerCreateInfo samplerInfo{};
	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.anisotropyEnable = _pLogicalDevice->GetEnabledFeatures().V1.features.samplerAnisotropy;
	samplerInfo.maxAnisotropy = _pLogicalDevice->GetPhysicalDevice().GetProperties().limits.maxSamplerAnisotropy;
	samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
	samplerInfo.unnormalizedCoordinates = VK_FALSE;
	samplerInfo.compareEnable = VK_FALSE;
	samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	VkSampler vkSampler;
	auto result = vkCreateSampler(_pLogicalDevice->GetHandle(), &samplerInfo, nullptr, &vkSampler);
	AssertVulkanSuccess(result);
	_vSamplers.push_back(vkSampler);
	return  GLID(GLID_VULKAN_TYPES::SAMPLER2D, _vSamplers.size() - 1);
}

#pragma endregion




#pragma region Cleanup
MGL::VulkanGL::~VulkanGL() {
	_pLogicalDevice->GetGraphicQueue().WaitIdle();
	DestroyShaderContexts();
	if (_pSwapChain)
		delete _pSwapChain;
	DestroyImages();
	DestroySamplers();
	DestroyDescriptorSets();
	DestroyMappedUbos();
	DestroyDepthBuffer();
	DestroyVulkanMemoryAllocator();
	if_free(_pCommandPool);
	DestroySyncObjects();
	if_free(_pByteCodeCollection);

	if_free(_pLogicalDevice);
	if_free(_pVulkanSurface);
	if_free(_pVulkanInstance);

	// Destructor implementation (if needed)
}

void MGL::VulkanGL::DestroySyncObjects() {
	
	for (auto& frame : _vFrames)
	{
		if_free(frame._pInFlightFence);
		if_free(frame._pImageAvailableSemaphore);
	}
	for (auto& frame : _vImageBufferData)
	{
		if_free(frame._pRenderFinishedSemaphore);
	}
}

void MGL::VulkanGL::DestroyMappedUbos()
{
	_ubos.Dispose();
}

void MGL::VulkanGL::DestroyDepthBuffer() {

	for(auto& elem:_depthBuffers)
	{
		vkDestroyImageView(_pLogicalDevice->GetHandle(), elem.depthView, nullptr);
		elem.pImage->Delete();
	}
	_depthBuffers.clear();
}

void MGL::VulkanGL::DestroyDescriptorSets()
{
	if (_descriptorSetLayout != VK_NULL_HANDLE)
		vkDestroyDescriptorSetLayout(_pLogicalDevice->GetHandle(), _descriptorSetLayout,nullptr);
	if (_descriptorPool != VK_NULL_HANDLE)
		vkDestroyDescriptorPool(_pLogicalDevice->GetHandle(), _descriptorPool, nullptr);
};

void MGL::VulkanGL::DestroyShaderContexts()
{
	for (auto& ctx : _vVulkanShaderData)
	{
		vkDestroyPipeline(_pLogicalDevice->GetHandle(), ctx.pipeline.handle, nullptr);
		vkDestroyPipelineLayout(_pLogicalDevice->GetHandle(), ctx.pipeline.layout, nullptr);
		ctx.indicesBuffer->Delete();
		ctx.verticeBuffer->Delete();

	}

}

void MGL::VulkanGL::DestroyRenderPass()
{
	vkDestroyRenderPass(_pLogicalDevice->GetHandle(), _vkRenderPass, nullptr);

}

void MGL::VulkanGL::DestroyImages()
{
	for (auto& img : _vImages)
	{
		vkDestroyImageView(_pLogicalDevice->GetHandle(), img.view, nullptr);
		img.image->Delete();
	}

}

void MGL::VulkanGL::DestroySamplers()
{
	for (auto sampler : _vSamplers)
	{
		vkDestroySampler(_pLogicalDevice->GetHandle(), sampler, nullptr);
	}
}

void MGL::VulkanGL::DestroyFramebuffer()
{
	for (size_t i = 0; i < _framebuffers.size(); i++) {
		vkDestroyFramebuffer(_pLogicalDevice->GetHandle(), _framebuffers[i], nullptr);
	}
	_framebuffers.clear();
}

void MGL::VulkanGL::DestroyVulkanMemoryAllocator()
{
	if (_pMemoryAllocator)
	{
		delete _pMemoryAllocator;
	}
}



#pragma endregion 
