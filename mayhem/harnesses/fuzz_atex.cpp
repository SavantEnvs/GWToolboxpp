// Gw.dat texture decoding as GwDatModule's DecodeTextureToArgb does it
// (GWToolboxdll/Modules/GwDatModule.cpp): an "ffna" model file is walked for its inline DXT3 chunk
// (Utils/ArenaNetFileParser.cpp), then the ATEX/ATTX texture is decoded by Utils/GwDat/AtexReader.cpp
// (+ AtexDecompress.cpp, AtexAsm.cpp) through both ProcessImageFile and ProcessImageFileRaw.
// The DDS branch (DirectXTex, Windows-only) is not built.
#include <cstdint>
#include <cstring>
#include <vector>

#include "Utils/ArenaNetFileParser.h"
#include "Utils/GwDat/AtexReader.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size > 0x7fffffff)
        return -1;
    std::vector<uint8_t> bytes(data, data + size);
    // The preconditions below are the caller's own checks, in DecodeTextureToArgb's order.
    if (bytes.size() < 4)
        return -1;
    const uint8_t* image_bytes = bytes.data();
    size_t image_size = bytes.size();

    ArenaNetFileParser::ArenaNetFile anet_file;
    if (memcmp(image_bytes, "ffna", 4) == 0) {
        anet_file.parse(bytes);  // takes ownership of the bytes, as GameAssetFile does
        if (!anet_file.isValid())
            return 0;
        const auto found = anet_file.FindChunk(ArenaNetFileParser::ChunkType::FA3_InlineTextureDXT3);
        if (!found)
            return 0;
        // Same fields as the caller's UnknownChunk view (data, chunk_size), read with memcpy: the
        // chunk sits at an odd file offset and the caller's direct read would only trip UBSan's
        // alignment check in this harness.
        uint32_t chunk_size;
        memcpy(&chunk_size, reinterpret_cast<const uint8_t*>(found) + 4, sizeof(chunk_size));
        image_bytes = reinterpret_cast<const uint8_t*>(found) + sizeof(ArenaNetFileParser::Chunk);
        image_size = chunk_size;
        if (image_size < 4)
            return 0;
    }
    if (memcmp(image_bytes, "ATEX", 4) != 0 && memcmp(image_bytes, "ATTX", 4) != 0)
        return 0;

    // Each decoder gets its own copy: they take a mutable buffer of image_size bytes.
    std::vector<unsigned char> a(image_bytes, image_bytes + image_size);
    DatTexture tex = ProcessImageFile(a.data(), static_cast<int>(image_size));
    (void)tex;
    std::vector<unsigned char> b(image_bytes, image_bytes + image_size);
    DatTextureRaw raw = ProcessImageFileRaw(b.data(), static_cast<int>(image_size));
    (void)raw;
    return 0;
}
