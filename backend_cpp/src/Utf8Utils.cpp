#include "Utf8Utils.hpp"

#include <cctype>
#include <cstddef>

namespace searcher {

std::string normalizePolishNfc(const std::string &text) {
    std::string out;
    out.reserve(text.size());

    for(size_t i = 0; i < text.size(); i++) {
        if(i + 2 < text.size()) {
            const unsigned char b0 = static_cast<unsigned char>(text[i]);
            const unsigned char b1 = static_cast<unsigned char>(text[i + 1]);
            const unsigned char b2 = static_cast<unsigned char>(text[i + 2]);

            if(b1 == 0xCC && b2 == 0x81) {
                switch (b0) {
                case 'c': out += "\xC4\x87"; i += 2; continue;  // ć
                case 'C': out += "\xC4\x86"; i += 2; continue;  // Ć
                case 'n': out += "\xC5\x84"; i += 2; continue;  // ń
                case 'N': out += "\xC5\x83"; i += 2; continue;  // Ń
                case 'o': out += "\xC3\xB3"; i += 2; continue;  // ó
                case 'O': out += "\xC3\x93"; i += 2; continue;  // Ó
                case 's': out += "\xC5\x9B"; i += 2; continue;  // ś
                case 'S': out += "\xC5\x9A"; i += 2; continue;  // Ś
                case 'z': out += "\xC5\xBA"; i += 2; continue;  // ź
                case 'Z': out += "\xC5\xB9"; i += 2; continue;  // Ź
                default: break;
                }
            }

            else if(b1 == 0xCC && b2 == 0x87) {
                if (b0 == 'z') { out += "\xC5\xBC"; i += 2; continue; }  // ż
                if (b0 == 'Z') { out += "\xC5\xBB"; i += 2; continue; }  // Ż
            }

            else if(b1 == 0xCC && b2 == 0xAB) {
                if (b0 == 'a') { out += "\xC4\x85"; i += 2; continue; }  // ą
                if (b0 == 'A') { out += "\xC4\x84"; i += 2; continue; }  // Ą
                if (b0 == 'e') { out += "\xC4\x99"; i += 2; continue; }  // ę
                if (b0 == 'E') { out += "\xC4\x98"; i += 2; continue; }  // Ę
            }
        }

        out.push_back(text[i]);
    }

    return out;
}

std::string toLowerUtf8(const std::string &text) {
    std::string normalized = normalizePolishNfc(text);
    std::string out;
    out.reserve(normalized.size());

    for(size_t i = 0; i < normalized.size(); i++) {
        const unsigned char b0 = static_cast<unsigned char>(normalized[i]);

        if(b0 < 0x80) {
            out.push_back(static_cast<char>(std::tolower(b0)));
            continue;
        }

        if(i + 1 < normalized.size()) {
            const unsigned char b1 = static_cast<unsigned char>(normalized[i + 1]);

            if (b0 == 0xC3 && b1 == 0x93) {
                out += "\xC3\xB3"; i += 1; continue;  // Ó -> ó
            }
            if (b0 == 0xC4) {
                if (b1 == 0x84) { out += "\xC4\x85"; i += 1; continue; }  // Ą -> ą
                if (b1 == 0x86) { out += "\xC4\x87"; i += 1; continue; }  // Ć -> ć
                if (b1 == 0x98) { out += "\xC4\x99"; i += 1; continue; }  // Ę -> ę
            }
            if (b0 == 0xC5) {
                if (b1 == 0x81) { out += "\xC5\x82"; i += 1; continue; }  // Ł -> ł
                if (b1 == 0x83) { out += "\xC5\x84"; i += 1; continue; }  // Ń -> ń
                if (b1 == 0x9A) { out += "\xC5\x9B"; i += 1; continue; }  // Ś -> ś
                if (b1 == 0xB9) { out += "\xC5\xBA"; i += 1; continue; }  // Ź -> ź
                if (b1 == 0xBB) { out += "\xC5\xBC"; i += 1; continue; }  // Ż -> ż
            }
        }

        out.push_back(normalized[i]);
    }

    return out;
}



}