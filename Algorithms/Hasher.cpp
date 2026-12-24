
#include "Hasher.h"

#include <sstream>
#include <iomanip>
#include <cstdint>

using namespace std;

// --------------------------------------------------
// SHA-1
// --------------------------------------------------

string Hasher::sha1(const string& data) {

    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xEFCDAB89;
    uint32_t h2 = 0x98BADCFE;
    uint32_t h3 = 0x10325476;
    uint32_t h4 = 0xC3D2E1F0;

    string message = data;

    uint64_t originalLength =
        static_cast<uint64_t>(message.size()) * 8;

    // Padding
    message.push_back(static_cast<char>(0x80));

    while (message.size() % 64 != 56) {
        message.push_back('\0');
    }

    // Append original length (64-bit big-endian)
    for (int i = 7; i >= 0; i--) {
        message.push_back(
            static_cast<char>(
                (originalLength >> (i * 8)) & 0xFF
                )
        );
    }

    // Process blocks
    for (size_t block = 0;
        block < message.size();
        block += 64) {

        uint32_t w[80] = {};

        // First 16 words
        for (int i = 0; i < 16; i++) {

            size_t index = block + i * 4;

            w[i] =
                (static_cast<uint32_t>(
                    static_cast<unsigned char>(message[index])
                    ) << 24) |

                (static_cast<uint32_t>(
                    static_cast<unsigned char>(message[index + 1])
                    ) << 16) |

                (static_cast<uint32_t>(
                    static_cast<unsigned char>(message[index + 2])
                    ) << 8) |

                static_cast<uint32_t>(
                    static_cast<unsigned char>(message[index + 3])
                    );
        }

        // Extend words
        for (int i = 16; i < 80; i++) {

            uint32_t value =
                w[i - 3] ^
                w[i - 8] ^
                w[i - 14] ^
                w[i - 16];

            w[i] =
                (value << 1) |
                (value >> 31);
        }

        uint32_t a = h0;
        uint32_t b = h1;
        uint32_t c = h2;
        uint32_t d = h3;
        uint32_t e = h4;

        // Main SHA-1 loop
        for (int i = 0; i < 80; i++) {

            uint32_t f;
            uint32_t k;

            if (i < 20) {

                f = (b & c) | ((~b) & d);
                k = 0x5A827999;

            }
            else if (i < 40) {

                f = b ^ c ^ d;
                k = 0x6ED9EBA1;

            }
            else if (i < 60) {

                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;

            }
            else {

                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }

            uint32_t temp =
                ((a << 5) | (a >> 27)) +
                f + e + k + w[i];

            e = d;
            d = c;
            c = (b << 30) | (b >> 2);
            b = a;
            a = temp;
        }

        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }

    // Convert result to hexadecimal
    stringstream result;

    result << hex << setfill('0')
        << setw(8) << h0
        << setw(8) << h1
        << setw(8) << h2
        << setw(8) << h3
        << setw(8) << h4;

    return result.str();
}

// --------------------------------------------------
// Append length-prefixed field
// --------------------------------------------------

void Hasher::appendField(
    string& data,
    const string& field
) {

    data += to_string(field.size());
    data += ':';
    data += field;
}

// --------------------------------------------------
// Blob Hash
// --------------------------------------------------

string Hasher::hashBlob(const string& content) {

    string input;

    input = "blob ";
    input += to_string(content.size());
    input += '\0';
    input += content;

    return sha1(input);
}

// --------------------------------------------------
// Commit Hash
// --------------------------------------------------

string Hasher::hashCommit(const Commit& commit) {

    string content;

    // Parent commits
    appendField(content, commit.getParentCommitId());

    appendField(
        content,
        commit.getSecondParentCommitId()
    );

    // Author information
    appendField(content, commit.getAuthorName());
    appendField(content, commit.getAuthorEmail());

    // Timestamp
    appendField(
        content,
        to_string(commit.getTimestamp())
    );

    // Commit message
    appendField(content, commit.getMessage());

    // Number of files
    appendField(
        content,
        to_string(commit.getFileCount())
    );

    // Get files in sorted order
    int count = commit.getFileCount();

    if (count > 0) {

        string* keys = new string[count];
        TrackedFile* values = new TrackedFile[count];

        commit.getFiles().copyInOrder(keys, values);

        for (int i = 0; i < count; i++) {

            appendField(content, keys[i]);

            appendField(
                content,
                values[i].getContentHash()
            );
        }

        delete[] keys;
        delete[] values;
    }

    // Commit header
    string input = "commit ";

    input += to_string(content.size());
    input += '\0';
    input += content;

    return sha1(input);
}
