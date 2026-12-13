#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include "wire_protocol.h"

inline bool sdLogName(const char* s) {
    if (!s || strlen(s)!=12 || memcmp(s,"POST",4) || strcmp(s+8,".TXT")) return false;
    unsigned number=0;
    for(unsigned i=4;i<8;++i) { if(s[i]<'0'||s[i]>'9')return false; number=number*10+(s[i]-'0'); }
    return number!=0;
}
inline bool sdTokenHex(const char* s,size_t n) {
    if(!s||strlen(s)!=n)return false;
    for(size_t i=0;i<n;++i)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;
    return true;
}
inline bool sdUint(const char* s,uint64_t& n) {
    n=0; if(!s||!*s)return false;
    for(;*s;++s){if(*s<'0'||*s>'9')return false;unsigned d=*s-'0';if(n>(UINT64_MAX-d)/10)return false;n=n*10+d;}
    return true;
}
inline int sdHex(char* out,size_t cap,const uint8_t* data,size_t len) {
    static const char h[]="0123456789abcdef";
    if(cap==0||len>(cap-1)/2)return -1;
    for(size_t i=0;i<len;i++){out[2*i]=h[data[i]>>4];out[2*i+1]=h[data[i]&15];}
    out[2*len]=0;return (int)(2*len);
}
inline int sdFinish(char* buffer,size_t cap,size_t n) {
    if(n>=cap)return -1;
    uint32_t crc=upCrc32(buffer,n);
    int k=snprintf(buffer+n,cap-n," crc=%08lx\r\n",(unsigned long)crc);
    return k<0||(size_t)k>=cap-n?-1:(int)n+k;
}
