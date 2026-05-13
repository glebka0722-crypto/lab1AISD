#include "ha.h"

#include <array>
#include <cstddef>
#include <memory>
#include <queue>
#include <string>
#include <vector>

using namespace std;

namespace {
    struct Node {
        uint8_t symbol{};
        uint64_t freq{};
        unique_ptr<Node> left;
        unique_ptr<Node> right;

        Node(uint8_t s, uint64_t f) : symbol(s), freq(f) {}

        Node(unique_ptr<Node> l, unique_ptr<Node> r)
                : freq((l ? l->freq : 0) + (r ? r->freq : 0)),
                  left(move(l)),
                  right(move(r)) {}

        bool isLeaf() const {
            return !left && !right;
        }
    };

    struct QueueItem {
        uint64_t freq{};
        unique_ptr<Node> node;

        QueueItem(uint64_t f, unique_ptr<Node> n)
                : freq(f), node(move(n)) {}
    };

    struct Compare {
        bool operator()(const QueueItem& a, const QueueItem& b) const {
            return a.freq > b.freq;
        }
    };

    using CodeTable = array<string, 256>;

    void buildCodes(const Node* node, const string& prefix, CodeTable& table) {
        if (!node) {
            return;
        }

        if (node->isLeaf()) {
            table[node->symbol] = prefix.empty() ? "0" : prefix;
            return;
        }

        buildCodes(node->left.get(), prefix + "0", table);
        buildCodes(node->right.get(), prefix + "1", table);
    }

    unique_ptr<Node> buildTree(const array<uint64_t, 256>& freq) {
        priority_queue<QueueItem, vector<QueueItem>, Compare> pq;

        for (size_t i = 0; i < freq.size(); ++i) {
            if (freq[i] > 0) {
                pq.emplace(freq[i], make_unique<Node>(static_cast<uint8_t>(i), freq[i]));
            }
        }

        if (pq.empty()) {
            return nullptr;
        }

        while (pq.size() > 1) {
            auto left = move(const_cast<QueueItem&>(pq.top()).node);
            pq.pop();

            auto right = move(const_cast<QueueItem&>(pq.top()).node);
            pq.pop();

            auto merged = make_unique<Node>(move(left), move(right));
            pq.emplace(merged->freq, move(merged));
        }

        auto root = move(const_cast<QueueItem&>(pq.top()).node);
        pq.pop();

        return root;
    }

    void writeUint64(vector<uint8_t>& out, uint64_t value) {
        for (int i = 0; i < 8; ++i) {
            out.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xFF));
        }
    }

    uint64_t readUint64(const vector<uint8_t>& in, size_t& pos) {
        uint64_t value = 0;

        for (int i = 0; i < 8; ++i) {
            value |= static_cast<uint64_t>(in[pos++]) << (i * 8);
        }

        return value;
    }
}

vector<uint8_t> huffmanCompress(const vector<uint8_t>& input) {
    array<uint64_t, 256> freq{};

    for (uint8_t byte : input) {
        ++freq[byte];
    }

    auto root = buildTree(freq);

    CodeTable codes{};
    buildCodes(root.get(), "", codes);

    vector<uint8_t> output;

    for (uint64_t f : freq) {
        writeUint64(output, f);
    }

    uint8_t currentByte = 0;
    int bitCount = 0;

    for (uint8_t byte : input) {
        const string& code = codes[byte];

        for (char bit : code) {
            currentByte <<= 1;

            if (bit == '1') {
                currentByte |= 1;
            }

            ++bitCount;

            if (bitCount == 8) {
                output.push_back(currentByte);
                currentByte = 0;
                bitCount = 0;
            }
        }
    }

    if (bitCount > 0) {
        currentByte <<= (8 - bitCount);
        output.push_back(currentByte);
    }

    return output;
}

vector<uint8_t> huffmanDecompress(const vector<uint8_t>& input) {
    size_t pos = 0;

    array<uint64_t, 256> freq{};
    uint64_t totalSymbols = 0;

    for (size_t i = 0; i < 256; ++i) {
        freq[i] = readUint64(input, pos);
        totalSymbols += freq[i];
    }

    auto root = buildTree(freq);

    vector<uint8_t> output;
    output.reserve(static_cast<size_t>(totalSymbols));

    if (!root) {
        return output;
    }

    if (root->isLeaf()) {
        output.assign(static_cast<size_t>(totalSymbols), root->symbol);
        return output;
    }

    const Node* current = root.get();

    while (pos < input.size() && output.size() < totalSymbols) {
        uint8_t byte = input[pos++];

        for (int bit = 7; bit >= 0 && output.size() < totalSymbols; --bit) {
            bool isOne = ((byte >> bit) & 1U) != 0;

            current = isOne ? current->right.get() : current->left.get();

            if (current->isLeaf()) {
                output.push_back(current->symbol);
                current = root.get();
            }
        }
    }

    return output;
}