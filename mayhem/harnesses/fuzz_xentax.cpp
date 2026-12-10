// Gw.dat entry decompressor (GWToolboxdll/Utils/GwDat/xentax.cpp), which GwDatModule runs on every
// compressed MFT entry it reads from Gw.dat.
#include <cstdint>
#include <vector>

#include "Utils/GwDat/xentax.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // Format precondition: a compressed Gw.dat entry is a stream of 32-bit words that starts with a
    // two-word bit-reader header and ends with the decompressed size (Decompress::DecompressFile reads
    // Input[0], Input[1] and Input[(InputSize >> 2) - 1] unconditionally). Shorter inputs are not
    // compressed entries; GwDatModule::ReadRaw itself only rejects size <= 0.
    if (size < 8 || size > 0x7fffffff)
        return -1;
    // Same call shape as GwDatModule.cpp: exact-size copy, output freed with delete[].
    std::vector<unsigned char> in(data, data + size);
    unsigned char* out = nullptr;
    int out_size = 0;
    UnpackGWDat(in.data(), static_cast<int>(in.size()), out, out_size);
    delete[] out;
    return 0;
}
