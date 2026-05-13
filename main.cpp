#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <filesystem>
#include <cstdint>

#include "rle.h"
#include "ha.h"
#include "bwt.h"
#include "mtf.h"
#include "LZ77.h"
#include "LZ78.h"
#include "LZSS.h"
#include "LZW.h"

namespace fs = filesystem;

using namespace std;

vector<uint8_t> readBinaryFile(const string& path) {
    ifstream file(path, ios::binary);

    return vector<uint8_t>(
            (istreambuf_iterator<char>(file)),
            istreambuf_iterator<char>()
    );
}

void writeBinaryFile(const string& path, const vector<uint8_t>& data) {
    ofstream file(path, ios::binary);

    file.write(
            reinterpret_cast<const char*>(data.data()),
            static_cast<streamsize>(data.size())
    );
}

void writeUint32(vector<uint8_t>& out, uint32_t value) {
    out.push_back(static_cast<uint8_t>( value        & 0xFF));
    out.push_back(static_cast<uint8_t>((value >> 8)  & 0xFF));
    out.push_back(static_cast<uint8_t>((value >> 16) & 0xFF));
    out.push_back(static_cast<uint8_t>((value >> 24) & 0xFF));
}

uint32_t readUint32(const vector<uint8_t>& data, size_t& pos) {
    uint32_t value = 0;

    value |= static_cast<uint32_t>(data[pos++]);
    value |= static_cast<uint32_t>(data[pos++]) << 8;
    value |= static_cast<uint32_t>(data[pos++]) << 16;
    value |= static_cast<uint32_t>(data[pos++]) << 24;

    return value;
}

string getBaseNameWithoutExtension(const string& fileName) {
    return fs::path(fileName).stem().string();
}

string getOriginalExtension(const string& fileName) {
    string ext = fs::path(fileName).extension().string();

    if (ext.empty()) {
        return ".bin";
    }

    return ext;
}

void ensureDir(const string& dirPath) {
    fs::create_directories(dirPath);
}

int main() {
    const string inputRoot =
            R"(C:\Users\Gleb\CLionProjects\lab1AISD\test)";

    const string outputRoot =
            R"(C:\Users\Gleb\CLionProjects\lab1AISD\results)";

    vector<string> files = {
            "angl.txt",
            "enwik7",
            "random.bin",
            "bw.raw",
            "grey.raw",
            "color.raw"
    };

    for (const auto& fileName : files) {
        const string inputPath = inputRoot + "\\" + fileName;

        const string baseName =
                getBaseNameWithoutExtension(fileName);

        const string ext =
                getOriginalExtension(fileName);

        vector<uint8_t> original =
                readBinaryFile(inputPath);


        // HA

        {
            const string method = "HA";

            const string outDir =
                    outputRoot + "\\" + method;

            ensureDir(outDir);

            vector<uint8_t> encoded =
                    huffmanCompress(original);

            vector<uint8_t> decoded =
                    huffmanDecompress(encoded);

            writeBinaryFile(
                    outDir + "\\" + baseName + "_HA_enc.ha",
                    encoded
            );

            writeBinaryFile(
                    outDir + "\\" + baseName + "_HA_dec" + ext,
                    decoded
            );
        }


        // RLE

        {
            const string method = "RLE";

            const string outDir =
                    outputRoot + "\\" + method;

            ensureDir(outDir);

            vector<uint8_t> encoded =
                    rleCompress(original);

            vector<uint8_t> decoded =
                    rleDecompress(encoded);

            writeBinaryFile(
                    outDir + "\\" + baseName + "_RLE_enc.rle",
                    encoded
            );

            writeBinaryFile(
                    outDir + "\\" + baseName + "_RLE_dec" + ext,
                    decoded
            );
        }


        // BWT + RLE

        {
            const string method = "BWT_RLE";

            const string outDir =
                    outputRoot + "\\" + method;

            ensureDir(outDir);

            BWTBlock bwt =
                    bwtTransform(original);

            vector<uint8_t> rlePart =
                    rleCompress(bwt.data);

            vector<uint8_t> encoded;

            writeUint32(encoded, bwt.primaryIndex);

            encoded.insert(
                    encoded.end(),
                    rlePart.begin(),
                    rlePart.end()
            );

            size_t pos = 0;

            uint32_t primaryIndex =
                    readUint32(encoded, pos);

            vector<uint8_t> rleStored(
                    encoded.begin() + static_cast<long long>(pos),
                    encoded.end()
            );

            vector<uint8_t> restoredBWT =
                    rleDecompress(rleStored);

            vector<uint8_t> decoded =
                    bwtInverse(restoredBWT, primaryIndex);

            writeBinaryFile(
                    outDir + "\\" + baseName + "_BWT_RLE_enc.rle",
                    encoded
            );

            writeBinaryFile(
                    outDir + "\\" + baseName + "_BWT_RLE_dec" + ext,
                    decoded
            );
        }


        // BWT + MTF + HA

        {
            const string method = "BWT_MTF_HA";

            const string outDir =
                    outputRoot + "\\" + method;

            ensureDir(outDir);

            BWTBlock bwt =
                    bwtTransform(original);

            vector<uint8_t> mtfData =
                    mtfEncode(bwt.data);

            vector<uint8_t> packed;

            writeUint32(packed, bwt.primaryIndex);

            packed.insert(
                    packed.end(),
                    mtfData.begin(),
                    mtfData.end()
            );

            vector<uint8_t> encoded =
                    huffmanCompress(packed);

            vector<uint8_t> unpacked =
                    huffmanDecompress(encoded);

            size_t pos = 0;

            uint32_t primaryIndex =
                    readUint32(unpacked, pos);

            vector<uint8_t> restoredMTF(
                    unpacked.begin() + static_cast<long long>(pos),
                    unpacked.end()
            );

            vector<uint8_t> restoredBWT =
                    mtfDecode(restoredMTF);

            vector<uint8_t> decoded =
                    bwtInverse(restoredBWT, primaryIndex);

            writeBinaryFile(
                    outDir + "\\" + baseName + "_BWT_MTF_HA_enc.ha",
                    encoded
            );

            writeBinaryFile(
                    outDir + "\\" + baseName + "_BWT_MTF_HA_dec" + ext,
                    decoded
            );
        }


        // BWT + MTF + RLE + HA

        {
            const string method = "BWT_MTF_RLE_HA";

            const string outDir =
                    outputRoot + "\\" + method;

            ensureDir(outDir);

            BWTBlock bwt =
                    bwtTransform(original);

            vector<uint8_t> mtfData =
                    mtfEncode(bwt.data);

            vector<uint8_t> rleData =
                    rleCompress(mtfData);

            vector<uint8_t> packed;

            writeUint32(packed, bwt.primaryIndex);

            packed.insert(
                    packed.end(),
                    rleData.begin(),
                    rleData.end()
            );

            vector<uint8_t> encoded =
                    huffmanCompress(packed);

            vector<uint8_t> unpacked =
                    huffmanDecompress(encoded);

            size_t pos = 0;

            uint32_t primaryIndex =
                    readUint32(unpacked, pos);

            vector<uint8_t> restoredRLE(
                    unpacked.begin() + static_cast<long long>(pos),
                    unpacked.end()
            );

            vector<uint8_t> restoredMTF =
                    rleDecompress(restoredRLE);

            vector<uint8_t> restoredBWT =
                    mtfDecode(restoredMTF);

            vector<uint8_t> decoded =
                    bwtInverse(restoredBWT, primaryIndex);

            writeBinaryFile(
                    outDir + "\\" + baseName + "_BWT_MTF_RLE_HA_enc.ha",
                    encoded
            );

            writeBinaryFile(
                    outDir + "\\" + baseName + "_BWT_MTF_RLE_HA_dec" + ext,
                    decoded
            );
        }

        cout << "Done: "<< fileName << '\n';
    }

    return 0;
}