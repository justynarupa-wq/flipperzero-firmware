#include "storage_path.h"
#include <string.h>
bool h743_storage_path(const char* path, char* output, size_t capacity) {
    if(!path || !output || strncmp(path,"/ext",4)!=0 || (path[4] && path[4]!='/')) return false;
    const char* suffix=path+4;
    size_t length=strlen(suffix);
    if(length>250 || capacity<length+3 || strchr(suffix,':') || strchr(suffix,'\\')) return false;
    const char* component=suffix;
    while(*component) {
        if(*component++!='/') return false;
        const char* start=component;
        while(*component && *component!='/') ++component;
        size_t n=(size_t)(component-start);
        if(n==0 && *component) return false;
        if(n && (start[n-1]=='.' || start[n-1]==' ')) return false;
    }
    output[0]='0'; output[1]=':';
    memcpy(output+2,suffix,length+1);
    return true;
}
