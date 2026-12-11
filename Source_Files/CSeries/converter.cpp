/*
 *  converter.cpp
 *
 *  Created by みちあき on 08/06/24.
 *  Modified by Logue 2026/12/12
 */
#include <algorithm>
#include <cstring>
#include <SDL2/SDL_stdinc.h>
#include "converter.h"

// All character set conversion goes through SDL_iconv_string(). Shift_JIS and
// MacRoman need SDL built with system iconv (see vcpkg/ports/sdl2).

namespace
{
    const char *const kSJIS = "SHIFT-JIS";
    const char *const kMacRoman = "MACINTOSH";
    const char *const kUTF8 = "UTF-8";
    const char *const kUCS2LE = "UCS-2LE";

    // Converts len bytes from one encoding to another. SDL_iconv_string() skips
    // bytes it cannot convert and NUL-terminates its result with four zero bytes;
    // unit_size is the size of one code unit of tocode, used to find that end.
    // Returns false when SDL cannot convert between the two encodings at all.
    bool convert(const char *tocode, const char *fromcode, const char *in, size_t len,
                 std::string &out, size_t unit_size = 1)
    {
        out.clear();
        if (len == 0)
        {
            return true;
        }
        char *result = SDL_iconv_string(tocode, fromcode, in, len);
        if (!result)
        {
            return false;
        }
        size_t n = 0;
        for (;;)
        {
            bool zero = true;
            for (size_t k = 0; k < unit_size; ++k)
            {
                if (result[n + k] != '\0')
                {
                    zero = false;
                    break;
                }
            }
            if (zero)
            {
                break;
            }
            n += unit_size;
        }
        out.assign(result, n);
        SDL_free(result);
        return true;
    }

    // SDL_iconv_string() does not report invalid input, so check the byte
    // structure here to decide whether text is Shift_JIS or MacRoman.
    bool is_valid_sjis(const char *str, size_t len)
    {
        const unsigned char *p = reinterpret_cast<const unsigned char *>(str);
        for (size_t i = 0; i < len; ++i)
        {
            unsigned char c = p[i];
            if (c < 0x80 || (c >= 0xa1 && c <= 0xdf))
            {
                continue; // ASCII or half-width katakana
            }
            if (!isJChar(c) || i + 1 >= len)
            {
                return false;
            }
            unsigned char c2 = p[++i];
            if (c2 < 0x40 || c2 == 0x7f || c2 > 0xfc)
            {
                return false;
            }
        }
        return true;
    }

    // Classic Mac text: Shift_JIS, or MacRoman if it is not valid Shift_JIS.
    std::string mac_text_to_utf8(const char *str, size_t len)
    {
        std::string out;
        if (is_valid_sjis(str, len) && convert(kUTF8, kSJIS, str, len, out))
        {
            return out;
        }
        if (convert(kUTF8, kMacRoman, str, len, out))
        {
            return out;
        }
        return std::string(str, len);
    }

    size_t sjis_char_length(const char *in)
    {
        if (isJChar(static_cast<unsigned char>(in[0])) && in[1] != '\0')
        {
            return 2;
        }
        return 1;
    }
}

// Shift_JIS to UTF8
std::string sjis2utf8(const std::string &input)
{
    std::string out;
    convert(kUTF8, kSJIS, input.data(), input.size(), out);
    return out;
}

// Shift_JIS (or MacRoman) to UTF8, dropping a trailing Mac line end
std::string sjis2utf8(const char *str, size_t len)
{
    std::string text = mac_text_to_utf8(str, len);
    if (!text.empty() && text.back() == MAC_LINE_END)
    {
        text.pop_back();
    }
    return text;
}

// UTF8 to Shift_JIS
std::string utf82sjis(const std::string &input)
{
    std::string out;
    convert(kSJIS, kUTF8, input.data(), input.size(), out);
    return out;
}

// UTF8 to Unicode (UCS-2LE)
std::string utf82utf16(const std::string &input)
{
    std::string out;
    convert(kUCS2LE, kUTF8, input.data(), input.size(), out, 2);
    return out;
}

// Unicode (UCS-2LE) to UTF8
std::string utf162utf8(const std::string &input)
{
    std::string out;
    convert(kUTF8, kUCS2LE, input.data(), input.size(), out);
    return out;
}

// Convert one Shift_JIS (or MacRoman) character to UTF-8. dst must hold at
// least 4 bytes; it is NUL-terminated when the character takes fewer.
void sjisChar(const char *in, int *step, char *dst)
{
    if (*in == MAC_LINE_END)
    {
        if (step)
        {
            *step += 1;
        }
        *dst = MAC_LINE_END;
        return;
    }
    size_t len = sjis_char_length(in);
    if (step)
    {
        *step += static_cast<int>(len);
    }
    std::string utf8 = mac_text_to_utf8(in, len);
    size_t n = std::min<size_t>(utf8.size(), 4);
    memcpy(dst, utf8.data(), n);
    if (n < 4)
    {
        dst[n] = '\0';
    }
}

// Convert one Shift_JIS (or MacRoman) character to a UCS-2 code unit.
uint16 sjisChar(char *in, int *step)
{
    if (*in == MAC_LINE_END)
    {
        if (step)
        {
            *step += 1;
        }
        return MAC_LINE_END;
    }
    size_t len = sjis_char_length(in);
    if (step)
    {
        *step += static_cast<int>(len);
    }
    std::string ucs2 = utf82utf16(mac_text_to_utf8(in, len));
    if (ucs2.size() < 2)
    {
        return 0;
    }
    return static_cast<uint16>(static_cast<unsigned char>(ucs2[0]) |
                               (static_cast<unsigned char>(ucs2[1]) << 8));
}

// str is UTF-8
std::vector<std::string> line_wrap(TTF_Font *t, const std::string &str, int size)
{
    std::vector<std::string> ret;
    std::string now;
    utf8_iter it(str);
    int w = 0;
    while (!it.end())
    {
        char32_t c = it.code();
        int w2;
        std::string tmp = it.utf8();
        TTF_SizeUTF8(t, tmp.c_str(), &w2, nullptr);
        if (c >= 0x3040 && c <= 0x9fef ||
            c >= 0x20000 && c <= 0x2ebe0)
        {
            // fetch next letter
            int w2;
            if (w + w2 < size)
            {
                now += tmp;
                w += w2;
            }
            else
            {
                ret.push_back(now);
                now = tmp;
                w = 0;
            }
        }
        else if (isspace(c))
        {
            // don't care overflow
            now += it.utf8();
        }
        else
        {
            // fetch next word
            std::string tmp;
            while (!it.end())
            {
                char32_t c = it.code();
                if (isspace(c) ||
                    c >= 0x3040 && c <= 0x9fef ||
                    c >= 0x20000 && c <= 0x2ebe0)
                {
                    break;
                }
                else
                {
                    tmp += it.utf8();
                }
            }
            TTF_SizeUTF8(t, tmp.c_str(), &w2, 0);
            if (w > size)
            {
                ret.push_back(now);
                now = tmp;
            }
            else
            {
                now += tmp;
            }
        }
    }
    return ret;
}