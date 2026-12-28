set(CMAKE_GENERATOR_PLATFORM "x64")
project(MGLEngine.Shared)




message("====== Looking for Vulkan Shader compiler  =====")
set(SHADER_COMPILER_EXEC "$ENV{VULKAN_SDK}/Bin/glslangValidator.exe")
if (EXISTS ${SHADER_COMPILER_EXEC})
	message("===== Vulkan Compiler  found at ${SHADER_COMPILER_EXEC}")
else()
	message("====== Error, Vulkan SDK not found =====")
endif()

message("====== Compiling Shaders to Headers =====")
file(GLOB_RECURSE SHADERS "${PROJECT_SOURCE_DIR}/*.frag" "${PROJECT_SOURCE_DIR}/*.vert")



foreach (sh IN LISTS SHADERS )
	
	string(REPLACE ".vert" "_vert.h" HEADER_FILE ${sh})
    if(HEADER_FILE STREQUAL sh)
	    string(REPLACE ".frag" "_frag.h" HEADER_FILE ${sh})
    endif()
    cmake_path(GET HEADER_FILE FILENAME VAR_NAME)  #VAR_NAME=filename with extension
    string(REPLACE ".h" "" VAR_NAME ${VAR_NAME}) #Remove .h extension
    file(RELATIVE_PATH SHADER_RELATIVE_PATH "${PROJECT_SOURCE_DIR}" "${sh}")
    set(SHADER_DEPFILE "${CMAKE_CURRENT_BINARY_DIR}/${SHADER_RELATIVE_PATH}.d")
    cmake_path(GET SHADER_DEPFILE PARENT_PATH SHADER_DEPFILE_DIR)
    file(MAKE_DIRECTORY "${SHADER_DEPFILE_DIR}")
    message("\t\tProcessing Shader File: ${sh} to Header: ${HEADER_FILE} Into Variable ${VAR_NAME}")
	add_custom_command(
	OUTPUT "${HEADER_FILE}" 
	COMMAND ${SHADER_COMPILER_EXEC} ARGS -V  --vn ${VAR_NAME} -l -I${PROJECT_SOURCE_DIR}/Shaders/Shared --depfile ${SHADER_DEPFILE} -o ${HEADER_FILE}  ${sh}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	DEPENDS "${sh}" 
    DEPFILE "${SHADER_DEPFILE}"
    VERBATIM
	)
	list(APPEND SHADERS_HEADERS "${HEADER_FILE}")
endforeach()

message ("Shader Header lists is : ${SHADERS_HEADERS}")

# Create the executable
add_library(${PROJECT_NAME} STATIC
    ${SHADERS_HEADERS}
    "Interfaces/AppConfiguration.h"
    "Interfaces/AppConfiguration.cpp"
    "Interfaces/IDrawingObject.h"
    "Interfaces/IMesh2D.h"
    "Interfaces/IShader.h"
    
    "Interfaces/IShapeHandle.h"
    "MGLEngine.h"
    "MGLEngine.cpp"
    

    "Interfaces/IWindowOptions.h"
    
    "Shaders/Color2D/ShaderColor2D.cpp"
    "Shaders/PBRLightTexture/PBRLightTexture.h"
    "Shaders/PBRLight/PBRLight.cpp"
    "Shaders/Std140Types.h"
    "Shaders/ColorPalette.h"
    "Shaders/Texture2D/Texture2D.h"
    "Shaders/IShader2D.h"
    "Shaders/VerticeDataLayout.cpp"
    "Shaders/VerticeDataLayout.h"
    "Shaders/TextBox/TextBox.h"
    "Shaders/TextBox/TextBox.cpp"

    
    
    "ShapesService/ShapesService.cpp"
    "ShapesService/ShapesService.h"
    "Utils/Arrays/ArrayFunctions.h"
    "Utils/Arrays/ArraySelect.cpp"
    "Utils/Arrays/ArraySelect.h"
    "Utils/Arrays/FlagBitVector.h"
    "Utils/Arrays/IArray.h"
    "Utils/Arrays/Indices.cpp"
    "Utils/Arrays/Indices.h"
    "Utils/Arrays/IndicesMemoryStream.cpp"
    "Utils/Arrays/IndicesMemoryStream.h"
    "Utils/Arrays/InterleavedMemoryStream.cpp"
    "Utils/Arrays/InterleavedMemoryStream.h"
    "Utils/CommitTag.cpp"
    "Utils/CommitTag.h"
    "Utils/DefragArray/ArrayRegion.h"
    "Utils/DefragArray/CopyPlanSequenceDetail.h"
    "Utils/DefragArray/CopyRegion.h"
    "Utils/DefragArray/DefragArray.h"
    "Utils/Exception.cpp"
    "Utils/Exception.h"
    "Utils/NTree.h"
    "Utils/Observable.h"
    "Utils/Path.cpp"
    "Utils/Path.h"
    "Utils/PoolBuffer.h"
    "Utils/UniqueNameGenerator.h"
    "Utils/collection_functions.h"
    "Utils/eassert.cpp"
    "Utils/eassert.h"
    "Utils/opointer.h"
    
    "Utils/JsonParser/mjson.cpp"
    "Utils/JsonParser/mjson.h"
    "Window/IWindow.h"
    "Window/IWindowEventHandler.cpp"
    "Window/IWindowEventHandler.h"
 "Interfaces/RenderSerializationContext.h" 
 "Interfaces/IDrawContext.h" 
 "Mesh/OrthoRect2D.h" 
 "Mesh/OrthoBox3D.h"
 "Shaders/Color3D/VertexColor3D.h" 
 "Shaders/FieldType.h"
 "Shaders/VerticeDataLayout.h" 
 "Shaders/VerticeDataLayout.cpp" 
 "Utils/utils.h" "common.h" 
 "Shaders/Texture2D/Sprite2D.h" 
 "Shaders/Texture2D/Sprite2D.cpp" 
 "Interfaces/TextureHandler.h" 
 "Interfaces/ShapeRegistrationConfig.h" 
   "Utils/stb_implementation.cpp" 
   "utils.h" 
    
   "Shaders/GlobalBindingsTable.h" 
   "Shaders/GlobalBindingsTable.cpp" 
   "Utils/Tracer.h" 
   "Utils/Tracer.cpp" 
   "Resources/ImageLoader.h" 
   "Resources/ImageLoader.cpp"
   "Utils/glm_extensions.cpp"
   "Utils/glm_extensions.h"
   "Utils/string.h" 
   "Utils/string.cpp" 
   "Interfaces/IGraphicLibrary.h" 
   "Shaders/ShaderConfiguration.h" "Shaders/ShaderContext.cpp" "AppBuilder.h" "AppBuilder.cpp"  "Resources/FreeTypeLoader.h" "Resources/FreeTypeLoader.cpp" "Resources/ResourceManager.h" "Resources/ResourceManager.cpp"   "Interfaces/ITexImage.h" "Interfaces/GLID.h" "Interfaces/RenderSerializationContext.cpp" "Interfaces/IEngineContext.h" "Container/MGLContainer.h" "Utils/numeric_vector_functions.h" "Interfaces/IMesh3D.h"  "Shaders/Color3D/VertexColor3D.h" "Shaders/Color3D/VertexColor3D.cpp" "Scene/Camera.h" "Scene/Camera.cpp" "Events/KeyboardSource.h" "Utils/Pool.h" "Scene/CameraInputMapping.h" "Scene/CameraInputMapping.cpp" "Utils/math.h" "Events/KeyboardSource.cpp" "Shaders/PhongLight/PhongLight.h" "Shaders/PhongLight/PhongLight.cpp" "Scene/Light.h" "Mesh/NormalsAdapter.h" "Utils/MeshUtils.h" "Utils/MeshUtils.cpp" "Mesh/OrthoBox3DN.h" "Utils/MeshUtilsModels.h" "Shaders/Std430Types.h" "Utils/StructOffsetMap.h" "Scene/Scene.cpp" "Events/IMGLEvents.h" "CommandQueue/CommandQueue.h" "Utils/LambdaWrapper.h" "Shaders/PBRLightTexture/PBRLightTexture.cpp" "Shaders/PBRLightTexture/PBRLightTexture.h" "Interfaces/ShapeRegistrationConfig.cpp")
find_package(Stb REQUIRED)
find_package(Freetype REQUIRED)
find_package(Boost REQUIRED)
target_link_libraries(${PROJECT_NAME} PUBLIC Freetype::Freetype)
target_include_directories(MGLEngine.Shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../)
target_include_directories(${PROJECT_NAME} PRIVATE ${Stb_INCLUDE_DIR})
