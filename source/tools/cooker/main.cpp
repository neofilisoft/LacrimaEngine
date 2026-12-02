#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>
#include <zlib.h>
#include <cstring>
#include <algorithm>
#include <cctype>
#include <sstream>

#if defined(_WIN32)
#include <windows.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#define STB_IMAGE_IMPLEMENTATION
#include "../../../thirdparty/stb/stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NOEXCEPTION
#define JSON_NOEXCEPTION
#include <tinygltf/tiny_gltf.h>

namespace fs = std::filesystem;

namespace
{
#if defined(_WIN32)
    std::wstring QuoteWindowsArgument(const std::wstring& argument)
    {
        std::wstring result;
        result.push_back(L'"');
        size_t backslashCount = 0;

        for (const wchar_t character : argument)
        {
            if (character == L'\\')
            {
                ++backslashCount;
                continue;
            }

            if (character == L'"')
            {
                result.append(backslashCount * 2 + 1, L'\\');
                result.push_back(L'"');
                backslashCount = 0;
                continue;
            }

            result.append(backslashCount, L'\\');
            backslashCount = 0;
            result.push_back(character);
        }

        result.append(backslashCount * 2, L'\\');
        result.push_back(L'"');
        return result;
    }
#endif

    bool RunGlslc(const fs::path& inputPath, const fs::path& outputPath)
    {
#if defined(_WIN32)
        std::wstring commandLine = L"glslc.exe ";
        commandLine += QuoteWindowsArgument(inputPath.wstring());
        commandLine += L" -o ";
        commandLine += QuoteWindowsArgument(outputPath.wstring());

        STARTUPINFOW startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        PROCESS_INFORMATION processInfo{};
        if (!CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startupInfo, &processInfo))
        {
            std::cerr << "Error: could not start glslc (Windows error " << GetLastError() << ")\n";
            return false;
        }

        CloseHandle(processInfo.hThread);
        const DWORD waitResult = WaitForSingleObject(processInfo.hProcess, INFINITE);
        DWORD exitCode = 1;
        const bool receivedExitCode = waitResult == WAIT_OBJECT_0 && GetExitCodeProcess(processInfo.hProcess, &exitCode);
        CloseHandle(processInfo.hProcess);
        return receivedExitCode && exitCode == 0;
#else
        const std::string input = inputPath.string();
        const std::string output = outputPath.string();
        const pid_t processId = fork();
        if (processId < 0)
        {
            std::cerr << "Error: could not start glslc\n";
            return false;
        }
        if (processId == 0)
        {
            execlp("glslc", "glslc", input.c_str(), "-o", output.c_str(), nullptr);
            _exit(127);
        }

        int status = 0;
        return waitpid(processId, &status, 0) == processId && WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
    }
}

struct AssetHeader {
    char magic[4]; // "DTAS"
    uint32_t version; // 2 (added compression fields)
    uint32_t type; // 1 = Texture, 2 = Mesh, 3 = Shader
    uint32_t isCompressed; // 1 if payload is compressed
    uint32_t uncompressedSize; // size of original payload
};

struct TexturePayloadHeader {
    uint32_t width;
    uint32_t height;
    uint32_t channels;
};

struct SpritePayloadHeader {
    uint32_t width;
    uint32_t height;
    float framesPerSecond;
    uint32_t looping;
    uint32_t pixelPerfect;
    uint32_t frameCount;
    uint32_t frameNameBytes;
};
struct SpriteAtlasMetadata {
    uint32_t atlasColumns;
    uint32_t atlasRows;
};
struct Vertex {
    float position[3];
    float normal[3];
        float texCoord[2];
    float tangent[4];
};

struct MeshPayloadHeader {
    uint32_t vertexCount;
    uint32_t indexCount;
};

// Helper to write an asset file with optional Zlib compression for the payload
bool WriteAssetFile(const std::string& outputPath, uint32_t type, 
                    const void* payloadHeader, size_t payloadHeaderSize, 
                    const void* payloadData, size_t payloadDataSize)
{
    std::ofstream out(outputPath, std::ios::binary);
    if (!out)
    {
        std::cerr << "Error: failed to open output file " << outputPath << "\n";
        return false;
    }

    // Try to compress payload
    uLongf compressedSize = compressBound(static_cast<uLong>(payloadDataSize));
    std::vector<uint8_t> compressedBuffer(compressedSize);
    
    int zResult = compress(compressedBuffer.data(), &compressedSize, 
                           static_cast<const Bytef*>(payloadData), 
                           static_cast<uLong>(payloadDataSize));
                           
    bool useCompression = (zResult == Z_OK && compressedSize < payloadDataSize);

    // Write header
    AssetHeader header;
    header.magic[0] = 'D';
    header.magic[1] = 'T';
    header.magic[2] = 'A';
    header.magic[3] = 'S';
    header.version = 2; // version 2 uses compression
    header.type = type;
    header.isCompressed = useCompression ? 1 : 0;
    header.uncompressedSize = static_cast<uint32_t>(payloadDataSize);
    out.write(reinterpret_cast<const char*>(&header), sizeof(header));

    // Write payload header
    out.write(reinterpret_cast<const char*>(payloadHeader), payloadHeaderSize);

    // Write payload data
    if (useCompression)
    {
        out.write(reinterpret_cast<const char*>(compressedBuffer.data()), compressedSize);
    }
    else
    {
        out.write(reinterpret_cast<const char*>(payloadData), payloadDataSize);
    }

    return true;
}

bool CookTexture(const std::string& inputPath, const std::string& outputPath)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    // Load image as RGBA
    unsigned char* pixels = stbi_load(inputPath.c_str(), &width, &height, &channels, 4);
    if (!pixels)
    {
        std::cerr << "Error: failed to load image " << inputPath << " (" << stbi_failure_reason() << ")\n";
        return false;
    }

    // Write payload header
    TexturePayloadHeader texHeader;
    texHeader.width = static_cast<uint32_t>(width);
    texHeader.height = static_cast<uint32_t>(height);
    texHeader.channels = 4; // We forced 4 channels (RGBA)

    bool success = WriteAssetFile(outputPath, 1, 
                                  &texHeader, sizeof(texHeader), 
                                  pixels, width * height * 4);

    stbi_image_free(pixels);
    
    if (success)
    {
        std::cout << "Successfully cooked texture: " << inputPath << " -> " << outputPath << " (" << width << "x" << height << ")\n";
    }
    return success;
}

bool CookTextureAtlas(const std::string& inputPath, const std::string& outputPath)
{
    const fs::path directory(inputPath);
    if (!fs::is_directory(directory))
    {
        std::cerr << "Error: atlas input must be a directory: " << inputPath << "\n";
        return false;
    }

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(directory))
    {
        if (!entry.is_regular_file())
            continue;
        const std::string ext = entry.path().extension().string();
        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
            files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b)
    {
        return a.filename().string() < b.filename().string();
    });
    if (files.empty())
    {
        std::cerr << "Error: atlas directory contains no PNG/JPG images: " << inputPath << "\n";
        return false;
    }

    struct Image
    {
        int width = 0;
        int height = 0;
        std::vector<unsigned char> pixels;
    };
    std::vector<Image> images;
    images.reserve(files.size());
    int atlasWidth = 0;
    int tileHeight = 0;
    for (const auto& file : files)
    {
        int width = 0;
        int height = 0;
        int channels = 0;
        unsigned char* pixels = stbi_load(file.string().c_str(), &width, &height, &channels, 4);
        if (!pixels)
        {
            std::cerr << "Error: failed to load atlas image " << file << " ("
                      << stbi_failure_reason() << ")\n";
            return false;
        }
        Image image;
        image.width = width;
        image.height = height;
        image.pixels.assign(pixels, pixels + static_cast<size_t>(width) * height * 4);
        stbi_image_free(pixels);
        images.push_back(std::move(image));
        atlasWidth = std::max(atlasWidth, width);
        tileHeight = std::max(tileHeight, height);
    }

    std::vector<unsigned char> atlas(static_cast<size_t>(atlasWidth) * tileHeight * images.size() * 4, 0);
    for (size_t index = 0; index < images.size(); ++index)
    {
        const Image& image = images[index];
        for (int row = 0; row < image.height; ++row)
        {
            const size_t sourceOffset = static_cast<size_t>(row) * image.width * 4;
            const size_t targetOffset = (static_cast<size_t>(index) * tileHeight + row) * atlasWidth * 4;
            std::memcpy(atlas.data() + targetOffset, image.pixels.data() + sourceOffset,
                        static_cast<size_t>(image.width) * 4);
        }
    }

    TexturePayloadHeader header{};
    header.width = static_cast<uint32_t>(atlasWidth);
    header.height = static_cast<uint32_t>(tileHeight * images.size());
    header.channels = 4;
    const bool success = WriteAssetFile(outputPath, 1, &header, sizeof(header),
                                        atlas.data(), atlas.size());
    if (success)
        std::cout << "Successfully cooked vertical texture atlas: " << inputPath
                  << " -> " << outputPath << " (" << images.size() << " rows)\n";
    return success;
}
bool CookSprite(const std::string& inputPath, const std::string& outputPath,
                float framesPerSecond, bool looping, bool pixelPerfect,
                uint32_t atlasColumns, uint32_t atlasRows)
{
    const fs::path directory(inputPath);
    if (!fs::is_directory(directory))
    {
        std::cerr << "Error: sprite input must be a directory: " << inputPath << "\n";
        return false;
    }

    std::vector<fs::path> frames;
    for (const auto& entry : fs::directory_iterator(directory))
    {
        if (!entry.is_regular_file())
            continue;
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
            frames.push_back(entry.path());
    }

    std::sort(frames.begin(), frames.end(), [](const fs::path& a, const fs::path& b)
    {
        // Numeric stems sort naturally: 2.png before 10.png.
        const std::string as = a.stem().string();
        const std::string bs = b.stem().string();
        const bool an = !as.empty() && std::all_of(as.begin(), as.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
        const bool bn = !bs.empty() && std::all_of(bs.begin(), bs.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
        if (an && bn)
        {
            const auto av = std::stoull(as);
            const auto bv = std::stoull(bs);
            if (av != bv) return av < bv;
        }
        return a.filename().generic_string() < b.filename().generic_string();
    });

    if (frames.empty())
    {
        std::cerr << "Error: sprite directory contains no image frames: " << inputPath << "\n";
        return false;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    if (!stbi_info(frames.front().string().c_str(), &width, &height, &channels))
    {
        std::cerr << "Error: failed to inspect first sprite frame: " << frames.front() << "\n";
        return false;
    }

    std::ostringstream names;
    for (const auto& frame : frames)
        names << frame.filename().generic_string() << '\n';
    const std::string nameData = names.str();

    SpritePayloadHeader spriteHeader{};
    spriteHeader.width = static_cast<uint32_t>(width);
    spriteHeader.height = static_cast<uint32_t>(height);
    spriteHeader.framesPerSecond = framesPerSecond > 0.0f ? framesPerSecond : 1.0f;
    spriteHeader.looping = looping ? 1u : 0u;
    spriteHeader.pixelPerfect = pixelPerfect ? 1u : 0u;
    spriteHeader.frameCount = static_cast<uint32_t>(frames.size());
    spriteHeader.frameNameBytes = static_cast<uint32_t>(nameData.size());

    std::vector<uint8_t> payload(nameData.begin(), nameData.end());
    SpriteAtlasMetadata atlasMetadata{ std::max(1u, atlasColumns), std::max(1u, atlasRows) };
    const auto* metadataBytes = reinterpret_cast<const uint8_t*>(&atlasMetadata);
    payload.insert(payload.end(), metadataBytes, metadataBytes + sizeof(atlasMetadata));

    const bool success = WriteAssetFile(outputPath, 4, &spriteHeader, sizeof(spriteHeader),
                                        payload.data(), payload.size());
    if (success)
    {
        std::cout << "Successfully cooked sprite animation: " << inputPath
                  << " -> " << outputPath << " (" << frames.size() << " frames)\n";
    }
    return success;
}
bool CookMesh(const std::string& inputPath, const std::string& outputPath)
{
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err;
    std::string warn;

    bool ret = false;
    if (fs::path(inputPath).extension() == ".glb")
    {
        ret = loader.LoadBinaryFromFile(&model, &err, &warn, inputPath);
    }
    else
    {
        ret = loader.LoadASCIIFromFile(&model, &err, &warn, inputPath);
    }

    if (!warn.empty())
    {
        std::cout << "Warning: " << warn << "\n";
    }

    if (!ret)
    {
        std::cerr << "Error: failed to parse glTF: " << err << "\n";
        return false;
    }

    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;

    // Parse the first mesh in the model
    if (model.meshes.empty())
    {
        std::cerr << "Error: glTF file contains no meshes.\n";
        return false;
    }

    const auto& mesh = model.meshes[0];
    for (const auto& primitive : mesh.primitives)
    {
        // Extract indices
        const auto& indexAccessor = model.accessors[primitive.indices];
        const auto& indexBufferView = model.bufferViews[indexAccessor.bufferView];
        const auto& indexBuffer = model.buffers[indexBufferView.buffer];
        
        size_t indexCount = indexAccessor.count;
        const unsigned char* indexData = &indexBuffer.data[indexBufferView.byteOffset + indexAccessor.byteOffset];

        size_t startIndex = vertices.size();

        // Access positions
        int posAccessorIdx = primitive.attributes.at("POSITION");
        const auto& posAccessor = model.accessors[posAccessorIdx];
        const auto& posBufferView = model.bufferViews[posAccessor.bufferView];
        const auto& posBuffer = model.buffers[posBufferView.buffer];
        const float* posData = reinterpret_cast<const float*>(&posBuffer.data[posBufferView.byteOffset + posAccessor.byteOffset]);

        // Access normals
        const float* normalData = nullptr;
        if (primitive.attributes.find("NORMAL") != primitive.attributes.end())
        {
            int normAccessorIdx = primitive.attributes.at("NORMAL");
            const auto& normAccessor = model.accessors[normAccessorIdx];
            const auto& normBufferView = model.bufferViews[normAccessor.bufferView];
            const auto& normBuffer = model.buffers[normBufferView.buffer];
            normalData = reinterpret_cast<const float*>(&normBuffer.data[normBufferView.byteOffset + normAccessor.byteOffset]);
        }        // Access uvs
        const float* uvData = nullptr;
        if (primitive.attributes.find("TEXCOORD_0") != primitive.attributes.end())
        {
            int uvAccessorIdx = primitive.attributes.at("TEXCOORD_0");
            const auto& uvAccessor = model.accessors[uvAccessorIdx];
            const auto& uvBufferView = model.bufferViews[uvAccessor.bufferView];
            const auto& uvBuffer = model.buffers[uvBufferView.buffer];
            uvData = reinterpret_cast<const float*>(&uvBuffer.data[uvBufferView.byteOffset + uvAccessor.byteOffset]);
        }

        // Access tangents
        const float* tangentData = nullptr;
        if (primitive.attributes.find("TANGENT") != primitive.attributes.end())
        {
            int tanAccessorIdx = primitive.attributes.at("TANGENT");
            const auto& tanAccessor = model.accessors[tanAccessorIdx];
            const auto& tanBufferView = model.bufferViews[tanAccessor.bufferView];
            const auto& tanBuffer = model.buffers[tanBufferView.buffer];
            tangentData = reinterpret_cast<const float*>(&tanBuffer.data[tanBufferView.byteOffset + tanAccessor.byteOffset]);
        }

        for (size_t i = 0; i < posAccessor.count; ++i)
        {
            Vertex vertex{};
            vertex.position[0] = posData[i * 3 + 0];
            vertex.position[1] = posData[i * 3 + 1];
            vertex.position[2] = posData[i * 3 + 2];

            if (normalData)
            {
                vertex.normal[0] = normalData[i * 3 + 0];
                vertex.normal[1] = normalData[i * 3 + 1];
                vertex.normal[2] = normalData[i * 3 + 2];
            }            if (uvData)
            {
                vertex.texCoord[0] = uvData[i * 2 + 0];
                vertex.texCoord[1] = uvData[i * 2 + 1];
            }

            if (tangentData)
            {
                vertex.tangent[0] = tangentData[i * 4 + 0];
                vertex.tangent[1] = tangentData[i * 4 + 1];
                vertex.tangent[2] = tangentData[i * 4 + 2];
                vertex.tangent[3] = tangentData[i * 4 + 3];
            }
            else
            {
                // Fallback tangent
                vertex.tangent[0] = 1.0f;
                vertex.tangent[1] = 0.0f;
                vertex.tangent[2] = 0.0f;
                vertex.tangent[3] = 1.0f;
            }

            vertices.push_back(vertex);
        }

        // Process indices
        if (indexAccessor.componentType == TINYGLTF_PARAMETER_TYPE_UNSIGNED_SHORT)
        {
            const uint16_t* idxs = reinterpret_cast<const uint16_t*>(indexData);
            for (size_t i = 0; i < indexCount; ++i)
            {
                indices.push_back(static_cast<uint32_t>(idxs[i] + startIndex));
            }
        }
        else if (indexAccessor.componentType == TINYGLTF_PARAMETER_TYPE_UNSIGNED_INT)
        {
            const uint32_t* idxs = reinterpret_cast<const uint32_t*>(indexData);
            for (size_t i = 0; i < indexCount; ++i)
            {
                indices.push_back(idxs[i] + static_cast<uint32_t>(startIndex));
            }
        }
        else if (indexAccessor.componentType == TINYGLTF_PARAMETER_TYPE_UNSIGNED_BYTE)
        {
            const uint8_t* idxs = reinterpret_cast<const uint8_t*>(indexData);
            for (size_t i = 0; i < indexCount; ++i)
            {
                indices.push_back(static_cast<uint32_t>(idxs[i] + startIndex));
            }
        }
    }

    MeshPayloadHeader meshHeader;
    meshHeader.vertexCount = static_cast<uint32_t>(vertices.size());
    meshHeader.indexCount = static_cast<uint32_t>(indices.size());

    // Combine vertices and indices into a single payload buffer
    std::vector<uint8_t> payload;
    size_t vertexBytes = vertices.size() * sizeof(Vertex);
    size_t indexBytes = indices.size() * sizeof(uint32_t);
    payload.resize(vertexBytes + indexBytes);
    
    std::memcpy(payload.data(), vertices.data(), vertexBytes);
    if (indexBytes > 0)
    {
        std::memcpy(payload.data() + vertexBytes, indices.data(), indexBytes);
    }

    bool success = WriteAssetFile(outputPath, 2, 
                                  &meshHeader, sizeof(meshHeader), 
                                  payload.data(), payload.size());

    if (success)
    {
        std::cout << "Successfully cooked mesh: " << inputPath << " -> " << outputPath << " (" << vertices.size() << " vertices, " << indices.size() << " indices)\n";
    }
    return success;
}

struct ShaderPayloadHeader {
    uint32_t byteSize;
    uint32_t stage; // 0 = Vertex, 1 = Fragment, 2 = Compute
};

bool CookShader(const std::string& inputPath, const std::string& outputPath)
{
    // Determine shader stage from extension
    fs::path inPath(inputPath);
    std::string ext = inPath.extension().string();
    uint32_t stage = 0; // Default vertex
    if (ext == ".vert") stage = 0;
    else if (ext == ".frag") stage = 1;
    else if (ext == ".comp") stage = 2;
    else
    {
        std::cerr << "Error: Unknown shader extension '" << ext << "'. Expected .vert, .frag, or .comp\n";
        return false;
    }

    // Call glslc
    const fs::path tempSpv = fs::path(outputPath).concat(".spv");
    if (!RunGlslc(fs::path(inputPath), tempSpv))
    {
        std::cerr << "Error: glslc compilation failed for " << inputPath << "\n";
        return false;
    }

    // Read the compiled SPIR-V
    std::ifstream spvFile(tempSpv, std::ios::binary | std::ios::ate);
    if (!spvFile)
    {
        std::cerr << "Error: Failed to read temporary SPIR-V file " << tempSpv.string() << "\n";
        return false;
    }

    std::streamsize size = spvFile.tellg();
    spvFile.seekg(0, std::ios::beg);

    std::vector<char> buffer(size);
    if (!spvFile.read(buffer.data(), size))
    {
        std::cerr << "Error: Failed to read SPIR-V data\n";
        return false;
    }
    spvFile.close();
    fs::remove(tempSpv);

    ShaderPayloadHeader shaderHeader;
    shaderHeader.byteSize = static_cast<uint32_t>(size);
    shaderHeader.stage = stage;

    bool success = WriteAssetFile(outputPath, 3, 
                                  &shaderHeader, sizeof(shaderHeader), 
                                  buffer.data(), buffer.size());

    if (success)
    {
        std::cout << "Successfully cooked shader: " << inputPath << " -> " << outputPath << " (" << buffer.size() << " bytes)\n";
    }
    return success;
}

int main(int argc, char* argv[])
{
    std::string input;
    std::string output;
    std::string type;
    float fps = 8.0f;
    bool loop = true;
    bool pixelPerfect = true;
    uint32_t atlasColumns = 1;
    uint32_t atlasRows = 1;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "-i" && i + 1 < argc)
        {
            input = argv[++i];
        }
        else if (arg == "-o" && i + 1 < argc)
        {
            output = argv[++i];
        }
        else if (arg == "-t" && i + 1 < argc)
        {
            type = argv[++i];
        }
        else if (arg == "-fps" && i + 1 < argc)
        {
            fps = std::stof(argv[++i]);
        }
        else if (arg == "-loop" && i + 1 < argc)
        {
            loop = std::stoi(argv[++i]) != 0;
        }
        else if (arg == "-pixel-perfect" && i + 1 < argc)
        {
            pixelPerfect = std::stoi(argv[++i]) != 0;
        }        else if (arg == "-atlas-columns" && i + 1 < argc)
        {
            atlasColumns = static_cast<uint32_t>(std::stoul(argv[++i]));
        }
        else if (arg == "-atlas-rows" && i + 1 < argc)
        {
            atlasRows = static_cast<uint32_t>(std::stoul(argv[++i]));
        }
    }

    if (input.empty() || output.empty() || type.empty())
    {
        std::cerr << "DTCooker - DTEngine Asset Cooker\n";
        std::cerr << "Usage: DTCooker -i <input_file_or_sprite_dir> -o <output_file> -t <type: texture|atlas|mesh|shader|sprite> [-fps N] [-loop 0|1] [-pixel-perfect 0|1] [-atlas-columns N] [-atlas-rows N]\n";
        return 1;
    }

    if (type == "texture")
    {
        return CookTexture(input, output) ? 0 : 1;
    }
    else if (type == "sprite")
    {
        return CookSprite(input, output, fps, loop, pixelPerfect, atlasColumns, atlasRows) ? 0 : 1;
    }
    else if (type == "mesh")
    {
        return CookMesh(input, output) ? 0 : 1;
    }
    else if (type == "atlas")
    {
        return CookTextureAtlas(input, output) ? 0 : 1;
    }
    else if (type == "shader")
    {
        return CookShader(input, output) ? 0 : 1;
    }
    else
    {
        std::cerr << "Error: unknown type '" << type << "'\n";
        return 1;
    }
}


