#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>

// IEEE CRC32, compatible with the browser implementation. Error detection,
// not authentication. The protected bytes are the complete ASCII prefix.
inline uint32_t upCrc32(const char* p, size_t n) {
    uint32_t crc = 0xffffffffu;
    for (size_t i=0;i<n;++i) {
        crc ^= static_cast<uint8_t>(p[i]);
        for (unsigned bit=0;bit<8;++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u-(crc & 1u)));
    }
    return crc ^ 0xffffffffu;
}
inline int upFormat(char* out, size_t len, const char* source, uint64_t code,
                    uint64_t delta, uint64_t us, uint32_t seq, uint32_t lost, uint64_t boot) {
    int n = snprintf(out,len,"%s: 0x%llx (+%llu.%03llu mS) [UP1 seq=%lu us=%llu dropped=%lu boot=%016llx",
        source,(unsigned long long)code,(unsigned long long)(delta/1000),(unsigned long long)(delta%1000),
        (unsigned long)seq,(unsigned long long)us,(unsigned long)lost,(unsigned long long)boot);
    if(n<0 || (size_t)n>=len)return -1;
    const uint32_t crc=upCrc32(out,(size_t)n);
    int m=snprintf(out+n,len-(size_t)n," crc=%08lx]\r\n",(unsigned long)crc);
    return m<0 || (size_t)m>=len-(size_t)n ? -1 : n+m;
}
