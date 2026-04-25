#include <iostream>
#include <fstream>
#include <vector>
#include <array>
#include <cstdint>
#include <string>
#include <algorithm>
#include <unordered_map>
#include <queue>
#include <bitset>
#include <stdexcept>
#include <iterator>
#include <numeric>
#include <cmath>

using namespace std;

#define LZSS_WINDOW_SIZE 16000
#define LZSS_MIN_MATCH 3
#define LZSS_MAX_MATCH 255
#define LZW_MAX_DICT_SIZE 65535

vector<uint8_t> readBinaryFile(const string& filePath) {
    ifstream file(filePath, ios::binary);
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + filePath);
    }

    return vector<uint8_t>((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
}

void writeBinaryFile(const string& filePath, const vector<uint8_t>& data) {
    ofstream file(filePath, ios::binary);
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + filePath);
    }

    if (!data.empty()) {
        file.write(reinterpret_cast<const char*>(data.data()), static_cast<streamsize>(data.size()));
    }
}

void readFileByBytes(const string& filePath, vector<uint8_t>& vec) {
    vec = readBinaryFile(filePath);
}

void writeByBytes(const string& filePath, const vector<uint8_t>& vec) {
    writeBinaryFile(filePath, vec);
}

vector<uint8_t> bwt_transform(const vector<uint8_t>& block, uint32_t& index) {
    const size_t n = block.size();
    if (n == 0) {
        index = 0;
        return {};
    }

    vector<size_t> indices(n);
    iota(indices.begin(), indices.end(), 0);

    sort(indices.begin(), indices.end(), [&block, n](size_t a, size_t b) {
        for (size_t i = 0; i < n; ++i) {
            uint8_t ca = block[(a + i) % n];
            uint8_t cb = block[(b + i) % n];
            if (ca != cb) {
                return ca < cb;
            }
        }
        return false;
    });

    auto it = find(indices.begin(), indices.end(), 0);
    index = static_cast<uint32_t>(distance(indices.begin(), it));

    vector<uint8_t> transformed;
    transformed.reserve(n);
    for (size_t i : indices) {
        transformed.push_back(block[(i + n - 1) % n]);
    }

    return transformed;
}

vector<uint8_t> bwt_inverse(const vector<uint8_t>& transformed, uint32_t index) {
    const size_t n = transformed.size();
    if (n == 0) {
        return {};
    }
    if (index >= n) {
        throw runtime_error("Некорректный индекс BWT");
    }

    vector<pair<uint8_t, size_t>> table;
    table.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        table.emplace_back(transformed[i], i);
    }

    stable_sort(table.begin(), table.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });

    vector<size_t> T(n);
    for (size_t i = 0; i < n; ++i) {
        T[table[i].second] = i;
    }

    vector<uint8_t> original(n);
    size_t current = index;
    for (size_t i = n; i-- > 0;) {
        original[i] = transformed[current];
        current = T[current];
    }

    return original;
}

void BWTcompress(const string& input_file, const string& output_file, size_t block_size) {
    if (block_size == 0) {
        throw invalid_argument("Размер блока должен быть положительным");
    }

    ifstream input(input_file, ios::binary);
    ofstream output(output_file, ios::binary);

    if (!input.is_open()) {
        throw runtime_error("Cannot open input file: " + input_file);
    }
    if (!output.is_open()) {
        throw runtime_error("Cannot open output file: " + output_file);
    }

    vector<uint8_t> block(block_size);

    while (true) {
        input.read(reinterpret_cast<char*>(block.data()), static_cast<streamsize>(block_size));
        streamsize bytes_read = input.gcount();
        if (bytes_read <= 0) {
            break;
        }

        vector<uint8_t> currentBlock(block.begin(), block.begin() + bytes_read);
        uint32_t index = 0;
        vector<uint8_t> transformed = bwt_transform(currentBlock, index);
        uint32_t size32 = static_cast<uint32_t>(bytes_read);

        output.write(reinterpret_cast<const char*>(&index), sizeof(index));
        output.write(reinterpret_cast<const char*>(&size32), sizeof(size32));
        output.write(reinterpret_cast<const char*>(transformed.data()), static_cast<streamsize>(transformed.size()));
    }
}

void BWTdecompress(const string& input_file, const string& output_file) {
    ifstream input(input_file, ios::binary);
    ofstream output(output_file, ios::binary);

    if (!input.is_open()) {
        throw runtime_error("Cannot open input file: " + input_file);
    }
    if (!output.is_open()) {
        throw runtime_error("Cannot open output file: " + output_file);
    }

    while (true) {
        uint32_t index = 0;
        uint32_t size32 = 0;

        input.read(reinterpret_cast<char*>(&index), sizeof(index));
        if (!input) {
            break;
        }

        input.read(reinterpret_cast<char*>(&size32), sizeof(size32));
        if (!input) {
            throw runtime_error("Поврежден заголовок BWT-блока");
        }

        vector<uint8_t> transformed(size32);
        input.read(reinterpret_cast<char*>(transformed.data()), static_cast<streamsize>(size32));
        if (input.gcount() != static_cast<streamsize>(size32)) {
            throw runtime_error("Повреждены данные BWT-блока");
        }

        vector<uint8_t> original = bwt_inverse(transformed, index);
        output.write(reinterpret_cast<const char*>(original.data()), static_cast<streamsize>(original.size()));
    }
}

void BWTcomp(const string& mode, const string& input_file, const string& output_file, size_t block_size) {
    if (mode == "compress") {
        BWTcompress(input_file, output_file, block_size);
    } else if (mode == "decompress") {
        BWTdecompress(input_file, output_file);
    } else {
        throw invalid_argument("Invalid mode. Use 'compress' or 'decompress'");
    }
}

void MTF(const vector<uint8_t>& vec, vector<uint8_t>& newVec) {
    array<uint8_t, 256> symbols{};
    iota(symbols.begin(), symbols.end(), 0);

    newVec.clear();
    newVec.reserve(vec.size());

    for (uint8_t value : vec) {
        size_t index = 0;
        while (symbols[index] != value) {
            ++index;
        }

        newVec.push_back(static_cast<uint8_t>(index));

        uint8_t found = symbols[index];
        while (index > 0) {
            symbols[index] = symbols[index - 1];
            --index;
        }
        symbols[0] = found;
    }
}

void MTFdecoder(const vector<uint8_t>& vec, vector<uint8_t>& oldVec) {
    array<uint8_t, 256> symbols{};
    iota(symbols.begin(), symbols.end(), 0);

    oldVec.clear();
    oldVec.reserve(vec.size());

    for (uint8_t index : vec) {
        uint8_t value = symbols[index];
        oldVec.push_back(value);

        while (index > 0) {
            symbols[index] = symbols[index - 1];
            --index;
        }
        symbols[0] = value;
    }
}

void compressRLE(const vector<uint8_t>& input, vector<uint8_t>& output) {
    output.clear();
    size_t in_pos = 0;

    while (in_pos < input.size()) {
        if (in_pos + 1 < input.size() && input[in_pos] == input[in_pos + 1]) {
            uint8_t current = input[in_pos];
            size_t run_length = 2;
            in_pos += 2;

            while (in_pos < input.size() && input[in_pos] == current && run_length < 128) {
                ++run_length;
                ++in_pos;
            }

            output.push_back(static_cast<uint8_t>(128 + run_length - 1));
            output.push_back(current);
        } else {
            vector<uint8_t> block;
            block.push_back(input[in_pos]);
            ++in_pos;

            while (in_pos < input.size() && block.size() < 128) {
                if (in_pos + 1 < input.size() && input[in_pos] == input[in_pos + 1]) {
                    break;
                }
                block.push_back(input[in_pos]);
                ++in_pos;
            }

            output.push_back(static_cast<uint8_t>(block.size() - 1));
            output.insert(output.end(), block.begin(), block.end());
        }
    }
}

void decompressRLE(const vector<uint8_t>& input, vector<uint8_t>& output) {
    output.clear();
    size_t in_pos = 0;

    while (in_pos < input.size()) {
        uint8_t flag = input[in_pos++];

        if (flag >= 128) {
            size_t count = static_cast<size_t>(flag - 128 + 1);
            if (in_pos >= input.size()) {
                throw runtime_error("Invalid RLE data: missing byte after run flag");
            }
            uint8_t b = input[in_pos++];
            output.insert(output.end(), count, b);
        } else {
            size_t count = static_cast<size_t>(flag + 1);
            if (in_pos + count > input.size()) {
                throw runtime_error("Invalid RLE data: literal block too short");
            }
            output.insert(output.end(), input.begin() + static_cast<long long>(in_pos), input.begin() + static_cast<long long>(in_pos + count));
            in_pos += count;
        }
    }
}

struct HuffmanNode {
    int symbol;
    uint64_t count;
    HuffmanNode* left;
    HuffmanNode* right;

    HuffmanNode(int s, uint64_t c) : symbol(s), count(c), left(nullptr), right(nullptr) {}
    HuffmanNode(HuffmanNode* l, HuffmanNode* r) : symbol(-1), count(l->count + r->count), left(l), right(r) {}
};

struct HuffmanNodeComparison {
    bool operator()(const HuffmanNode* a, const HuffmanNode* b) const {
        return a->count > b->count;
    }
};

void deleteHuffmanTree(HuffmanNode* node) {
    if (!node) {
        return;
    }
    deleteHuffmanTree(node->left);
    deleteHuffmanTree(node->right);
    delete node;
}

HuffmanNode* buildHuffmanTree(const array<uint32_t, 256>& frequencies) {
    priority_queue<HuffmanNode*, vector<HuffmanNode*>, HuffmanNodeComparison> pq;

    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            pq.push(new HuffmanNode(i, frequencies[i]));
        }
    }

    if (pq.empty()) {
        return nullptr;
    }

    if (pq.size() == 1) {
        HuffmanNode* only = pq.top();
        pq.pop();
        HuffmanNode* root = new HuffmanNode(-1, only->count);
        root->left = only;
        return root;
    }

    while (pq.size() > 1) {
        HuffmanNode* left = pq.top(); pq.pop();
        HuffmanNode* right = pq.top(); pq.pop();
        pq.push(new HuffmanNode(left, right));
    }

    return pq.top();
}

void buildHuffmanCodes(HuffmanNode* root, const string& code, array<string, 256>& codes) {
    if (!root) {
        return;
    }

    if (!root->left && !root->right && root->symbol >= 0) {
        codes[root->symbol] = code.empty() ? "0" : code;
        return;
    }

    buildHuffmanCodes(root->left, code + '0', codes);
    buildHuffmanCodes(root->right, code + '1', codes);
}

void HAencoder(const string& input, const string& output) {
    vector<uint8_t> data = readBinaryFile(input);
    array<uint32_t, 256> frequencies{};
    for (uint8_t b : data) {
        ++frequencies[b];
    }

    ofstream file(output, ios::binary);
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + output);
    }

    uint64_t originalSize = static_cast<uint64_t>(data.size());
    file.write(reinterpret_cast<const char*>(&originalSize), sizeof(originalSize));
    file.write(reinterpret_cast<const char*>(frequencies.data()), sizeof(uint32_t) * frequencies.size());

    if (data.empty()) {
        return;
    }

    HuffmanNode* root = buildHuffmanTree(frequencies);
    array<string, 256> codes;
    buildHuffmanCodes(root, "", codes);

    uint8_t currentByte = 0;
    int bitCount = 0;

    for (uint8_t b : data) {
        const string& code = codes[b];
        for (char bit : code) {
            currentByte = static_cast<uint8_t>((currentByte << 1) | (bit == '1' ? 1 : 0));
            ++bitCount;
            if (bitCount == 8) {
                file.put(static_cast<char>(currentByte));
                currentByte = 0;
                bitCount = 0;
            }
        }
    }

    if (bitCount > 0) {
        currentByte = static_cast<uint8_t>(currentByte << (8 - bitCount));
        file.put(static_cast<char>(currentByte));
    }

    deleteHuffmanTree(root);
}

void HAdecoder(const string& input, const string& output) {
    ifstream file(input, ios::binary);
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + input);
    }

    uint64_t originalSize = 0;
    array<uint32_t, 256> frequencies{};

    file.read(reinterpret_cast<char*>(&originalSize), sizeof(originalSize));
    if (!file) {
        throw runtime_error("Поврежден заголовок Huffman-файла");
    }

    file.read(reinterpret_cast<char*>(frequencies.data()), sizeof(uint32_t) * frequencies.size());
    if (!file) {
        throw runtime_error("Повреждена таблица частот Huffman-файла");
    }

    ofstream out(output, ios::binary);
    if (!out.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + output);
    }

    if (originalSize == 0) {
        return;
    }

    HuffmanNode* root = buildHuffmanTree(frequencies);
    if (!root) {
        throw runtime_error("Не удалось построить дерево Хаффмана");
    }

    if (root->left && !root->right && !root->left->left && !root->left->right) {
        vector<uint8_t> repeated(static_cast<size_t>(originalSize), static_cast<uint8_t>(root->left->symbol));
        out.write(reinterpret_cast<const char*>(repeated.data()), static_cast<streamsize>(repeated.size()));
        deleteHuffmanTree(root);
        return;
    }

    HuffmanNode* current = root;
    uint64_t written = 0;
    char ch = 0;

    while (file.get(ch) && written < originalSize) {
        uint8_t byte = static_cast<uint8_t>(ch);
        for (int i = 7; i >= 0 && written < originalSize; --i) {
            int bit = (byte >> i) & 1;
            current = (bit == 0) ? current->left : current->right;
            if (!current) {
                deleteHuffmanTree(root);
                throw runtime_error("Поврежден Huffman-поток");
            }
            if (!current->left && !current->right) {
                uint8_t symbol = static_cast<uint8_t>(current->symbol);
                out.put(static_cast<char>(symbol));
                ++written;
                current = root;
            }
        }
    }

    deleteHuffmanTree(root);

    if (written != originalSize) {
        throw runtime_error("Huffman-декодирование завершилось раньше времени");
    }
}

struct LZSSCode {
    bool isMatch;
    uint16_t offset;
    uint8_t length;
    uint8_t literal;
};

vector<LZSSCode> LZSSencode(const vector<uint8_t>& data, size_t windowSize = LZSS_WINDOW_SIZE,
                            size_t minMatch = LZSS_MIN_MATCH, size_t maxMatch = LZSS_MAX_MATCH) {
    vector<LZSSCode> codes;
    size_t i = 0;

    while (i < data.size()) {
        size_t bestLength = 0;
        size_t bestOffset = 0;
        size_t start = (i > windowSize) ? i - windowSize : 0;

        for (size_t j = start; j < i; ++j) {
            size_t length = 0;
            while (length < maxMatch && i + length < data.size() && data[j + length] == data[i + length]) {
                ++length;
                if (j + length >= i) {
                    // Разрешаем перекрытие, как в обычных LZ-алгоритмах.
                    continue;
                }
            }
            if (length > bestLength) {
                bestLength = length;
                bestOffset = i - j;
            }
        }

        if (bestLength >= minMatch) {
            codes.push_back({true, static_cast<uint16_t>(bestOffset), static_cast<uint8_t>(bestLength), 0});
            i += bestLength;
        } else {
            codes.push_back({false, 0, 0, data[i]});
            ++i;
        }
    }

    return codes;
}

vector<uint8_t> LZSSdecode(const vector<LZSSCode>& codes) {
    vector<uint8_t> output;

    for (const auto& code : codes) {
        if (!code.isMatch) {
            output.push_back(code.literal);
            continue;
        }

        if (code.offset == 0 || code.offset > output.size()) {
            throw runtime_error("Некорректный LZSS offset");
        }

        size_t start = output.size() - code.offset;
        for (size_t i = 0; i < code.length; ++i) {
            output.push_back(output[start + i]);
        }
    }

    return output;
}

void LZSScompressFile(const string& inputFile, const string& outputFile,
                      size_t windowSize = LZSS_WINDOW_SIZE,
                      size_t minMatch = LZSS_MIN_MATCH,
                      size_t maxMatch = LZSS_MAX_MATCH) {
    vector<uint8_t> data = readBinaryFile(inputFile);
    vector<LZSSCode> codes = LZSSencode(data, windowSize, minMatch, maxMatch);

    ofstream out(outputFile, ios::binary);
    if (!out.is_open()) {
        throw runtime_error("Не удалось создать файл: " + outputFile);
    }

    uint64_t originalSize = static_cast<uint64_t>(data.size());
    uint32_t codeCount = static_cast<uint32_t>(codes.size());
    out.write(reinterpret_cast<const char*>(&originalSize), sizeof(originalSize));
    out.write(reinterpret_cast<const char*>(&codeCount), sizeof(codeCount));

    for (const auto& code : codes) {
        uint8_t flag = code.isMatch ? 1 : 0;
        out.write(reinterpret_cast<const char*>(&flag), sizeof(flag));
        if (code.isMatch) {
            out.write(reinterpret_cast<const char*>(&code.offset), sizeof(code.offset));
            out.write(reinterpret_cast<const char*>(&code.length), sizeof(code.length));
        } else {
            out.write(reinterpret_cast<const char*>(&code.literal), sizeof(code.literal));
        }
    }
}

void LZSSdecompressFile(const string& inputFile, const string& outputFile) {
    ifstream in(inputFile, ios::binary);
    if (!in.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + inputFile);
    }

    uint64_t originalSize = 0;
    uint32_t codeCount = 0;
    in.read(reinterpret_cast<char*>(&originalSize), sizeof(originalSize));
    in.read(reinterpret_cast<char*>(&codeCount), sizeof(codeCount));
    if (!in) {
        throw runtime_error("Поврежден заголовок LZSS-файла");
    }

    vector<LZSSCode> codes;
    codes.reserve(codeCount);

    for (uint32_t i = 0; i < codeCount; ++i) {
        uint8_t flag = 0;
        in.read(reinterpret_cast<char*>(&flag), sizeof(flag));
        if (!in) {
            throw runtime_error("Поврежден поток LZSS");
        }

        if (flag == 1) {
            LZSSCode code{};
            code.isMatch = true;
            in.read(reinterpret_cast<char*>(&code.offset), sizeof(code.offset));
            in.read(reinterpret_cast<char*>(&code.length), sizeof(code.length));
            if (!in) {
                throw runtime_error("Поврежден токен LZSS match");
            }
            codes.push_back(code);
        } else {
            LZSSCode code{};
            code.isMatch = false;
            in.read(reinterpret_cast<char*>(&code.literal), sizeof(code.literal));
            if (!in) {
                throw runtime_error("Поврежден токен LZSS literal");
            }
            codes.push_back(code);
        }
    }

    vector<uint8_t> decoded = LZSSdecode(codes);
    if (decoded.size() != originalSize) {
        throw runtime_error("Размер после LZSS-декодирования не совпал с исходным");
    }

    writeBinaryFile(outputFile, decoded);
}

vector<uint16_t> LZWEncode(const vector<uint8_t>& data) {
    unordered_map<string, uint16_t> dictionary;
    dictionary.reserve(4096);

    for (int i = 0; i < 256; ++i) {
        dictionary[string(1, static_cast<char>(i))] = static_cast<uint16_t>(i);
    }

    vector<uint16_t> encoded;
    if (data.empty()) {
        return encoded;
    }

    uint16_t nextCode = 256;
    string current(1, static_cast<char>(data[0]));

    for (size_t i = 1; i < data.size(); ++i) {
        char c = static_cast<char>(data[i]);
        string extended = current + c;

        auto it = dictionary.find(extended);
        if (it != dictionary.end()) {
            current = extended;
        } else {
            encoded.push_back(dictionary[current]);
            if (nextCode < LZW_MAX_DICT_SIZE) {
                dictionary[extended] = nextCode++;
            }
            current = string(1, c);
        }
    }

    encoded.push_back(dictionary[current]);
    return encoded;
}

vector<uint8_t> LZWDecode(const vector<uint16_t>& encoded) {
    vector<uint8_t> decoded;
    if (encoded.empty()) {
        return decoded;
    }

    vector<string> dictionary;
    dictionary.reserve(LZW_MAX_DICT_SIZE);
    for (int i = 0; i < 256; ++i) {
        dictionary.push_back(string(1, static_cast<char>(i)));
    }

    uint16_t prevCode = encoded[0];
    if (prevCode >= dictionary.size()) {
        throw runtime_error("Некорректный первый код LZW");
    }

    string previous = dictionary[prevCode];
    decoded.insert(decoded.end(), previous.begin(), previous.end());

    for (size_t i = 1; i < encoded.size(); ++i) {
        uint16_t code = encoded[i];
        string entry;

        if (code < dictionary.size()) {
            entry = dictionary[code];
        } else if (code == dictionary.size()) {
            entry = previous + previous[0];
        } else {
            throw runtime_error("Некорректный код LZW");
        }

        decoded.insert(decoded.end(), entry.begin(), entry.end());

        if (dictionary.size() < LZW_MAX_DICT_SIZE) {
            dictionary.push_back(previous + entry[0]);
        }

        previous = entry;
    }

    return decoded;
}

void LZWcompressFile(const string& inputFile, const string& outputFile) {
    vector<uint8_t> data = readBinaryFile(inputFile);
    vector<uint16_t> encoded = LZWEncode(data);

    ofstream out(outputFile, ios::binary);
    if (!out.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + outputFile);
    }

    uint64_t originalSize = static_cast<uint64_t>(data.size());
    uint32_t codeCount = static_cast<uint32_t>(encoded.size());
    out.write(reinterpret_cast<const char*>(&originalSize), sizeof(originalSize));
    out.write(reinterpret_cast<const char*>(&codeCount), sizeof(codeCount));
    if (!encoded.empty()) {
        out.write(reinterpret_cast<const char*>(encoded.data()), static_cast<streamsize>(encoded.size() * sizeof(uint16_t)));
    }
}

void LZWdecompressFile(const string& inputFile, const string& outputFile) {
    ifstream in(inputFile, ios::binary);
    if (!in.is_open()) {
        throw runtime_error("Не удалось открыть файл: " + inputFile);
    }

    uint64_t originalSize = 0;
    uint32_t codeCount = 0;
    in.read(reinterpret_cast<char*>(&originalSize), sizeof(originalSize));
    in.read(reinterpret_cast<char*>(&codeCount), sizeof(codeCount));
    if (!in) {
        throw runtime_error("Поврежден заголовок LZW-файла");
    }

    vector<uint16_t> encoded(codeCount);
    if (codeCount > 0) {
        in.read(reinterpret_cast<char*>(encoded.data()), static_cast<streamsize>(codeCount * sizeof(uint16_t)));
        if (!in) {
            throw runtime_error("Поврежден поток кодов LZW");
        }
    }

    vector<uint8_t> decoded = LZWDecode(encoded);
    if (decoded.size() != originalSize) {
        throw runtime_error("Размер после LZW-декодирования не совпал с исходным");
    }

    writeBinaryFile(outputFile, decoded);
}

double calculate_entropy(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        throw runtime_error("Cannot open file: " + filename);
    }

    vector<size_t> frequencies(256, 0);
    size_t total_chars = 0;
    char ch = 0;

    while (file.get(ch)) {
        ++frequencies[static_cast<uint8_t>(ch)];
        ++total_chars;
    }

    if (total_chars == 0) {
        return 0.0;
    }

    double entropy = 0.0;
    for (size_t count : frequencies) {
        if (count > 0) {
            double probability = static_cast<double>(count) / static_cast<double>(total_chars);
            entropy -= probability * log2(probability);
        }
    }

    return entropy;
}

int main() {
    try {
        cout << "Compression toolkit compiled successfully.\n";
        cout << "Добавь вызовы нужных функций в main().\n";

        // Примеры:
        // HAencoder("input.bin", "input.ha");
        // HAdecoder("input.ha", "input_restored.bin");
        // LZSScompressFile("input.bin", "input.lzss");
        // LZSSdecompressFile("input.lzss", "input_restored.bin");
        // LZWcompressFile("input.bin", "input.lzw");
        // LZWdecompressFile("input.lzw", "input_restored.bin");
        // BWTcompress("input.bin", "input.bwt", 4096);
        // BWTdecompress("input.bwt", "input_restored.bin");
    }
    catch (const exception& e) {
        cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
