#pragma once
#include <vector>
#include <MGLEngine.Shared/Resources/ResourceManager.h>
#include <MGLEngine.Shared/Utils/Pool.h>
#include "CommandQueue.h"



class MGLEngine;




class CommandDispatcher {
	friend class MGLEngine;
private:
	ResourceManager& _resourceManager;
	Pool<std::vector<std::byte> > _vectorOfBytesPool;
	CommandQueue _queues;

	CommandDispatcher(ResourceManager& res)
		:_resourceManager(res) {
	};

	CommandQueue& GetCommandQueues() {
		return _queues;
	}

public:

	template<typename T>
	void SetUbo(unsigned binding, std::function<void(T*)>&& f)
	{
		static_assert(std::derived_from<T, std140>, "UBO types must publicly inherit from std140 and explicitly match the shader layout.");
		static_assert(!std::is_same_v<T, std140>, "Use a concrete std140 data type, not the marker itself.");
		static_assert(std::is_trivially_copyable<T>::value, "Initializable type must be Trivially Copyable to use with DeclareMappedUbo!");
		static_assert(std::is_standard_layout_v<T>, "UBO types must have a standard layout.");

		auto& uboBinding = _resourceManager.GetGlobalBindingsTable()->GetUboBinding(binding);
		eassert(uboBinding.sizeOfDataType == sizeof(T), "Ubo write command has incompatible sizes");
		eassert(uboBinding.typeIndex == typeid(T).hash_code(), "Ubo write command has incompatible types");
		eassert(!uboBinding.glId.Undefined(), "Trying to submit a command over a resource not yet initialized")

			_queues.uboCommands.push_back(
				UboWriteCommand{
					.data = [lf = std::move(f)](void* buffer) {
							T* data = static_cast<T*>(buffer);
							lf(data);
					},
					.glId = uboBinding.glId,
					.byteOffset = 0
				});

	}


	template<typename T>
	void SetUbo(unsigned  binding, const T& data)
	{
		static_assert(std::derived_from<T, std140>, "UBO types must publicly inherit from std140 and explicitly match the shader layout.");
		static_assert(!std::is_same_v<T, std140>, "Use a concrete std140 data type, not the marker itself.");
		static_assert(std::is_trivially_copyable<T>::value, "Initializable type must be Trivially Copyable to use with DeclareMappedUbo!");
		static_assert(std::is_standard_layout_v<T>, "UBO types must have a standard layout.");


		auto& uboBinding = _resourceManager.GetGlobalBindingsTable()->GetUboBinding(binding);
		eassert(uboBinding.sizeOfDataType == sizeof(T), "Ubo write command has incompatible sizes");
		eassert(uboBinding.typeIndex == typeid(T).hash_code(), "Ubo write command has incompatible types");
		eassert(!uboBinding.glId.Undefined(), "Trying to submit a command over a resource not yet initialized")



			VectorBytesWriter bytes = _vectorOfBytesPool.Allocate();

		std::vector<std::byte>& buffer = bytes->Data();
		buffer.resize(sizeof(T));
		std::memcpy(buffer.data(), &data, sizeof(T));

		_queues.uboCommands.push_back(UboWriteCommand{
			.data = bytes,
			.glId = uboBinding.glId,
			.byteOffset = 0
			});

	}

	template<typename T>
	void SetSSboDynamicArray(unsigned  binding, size_t index, std::function<void(T*)>&& f)
	{
		auto& ssbo = _resourceManager.GetGlobalBindingsTable()->GetUboBinding(binding);
		eassert(index < ssbo.dynamicArraySize, "SSBO dynamic array overflow");
		eassert(ssbo.dynamicArrayElemTypeIndex == typeid(T).hash_code(), "SSBO Array Element type mismatch");
		eassert(!ssbo.glId.Undefined(), "Trying to submit a command over a resource not yet initialized");


		_queues.uboCommands.push_back(
			UboWriteCommand{
				.data = [lf = std::move(f)](void* buffer) {
						T* data = static_cast<T*>(buffer);
						lf(data);
				},
				.glId = ssbo.glId,
				.byteOffset = ssbo.sizeOfDataType + index * ssbo.dynamicArrayElemSize
			});
	}

	void ClearQueue() {
		_queues.uboCommands.clear();
	}


};
