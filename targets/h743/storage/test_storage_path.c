#include "storage_path.h"
#include <assert.h>
#include <string.h>
int main(void) {
    char out[256];
    assert(h743_storage_path("/ext",out,sizeof(out)) && strcmp(out,"0:")==0);
    assert(h743_storage_path("/ext/a/b.txt",out,sizeof(out)) && strcmp(out,"0:/a/b.txt")==0);
    assert(!h743_storage_path("/ext/../secret",out,sizeof(out)));
    assert(!h743_storage_path("/ext/x/.. /secret",out,sizeof(out)));
    assert(!h743_storage_path("/ext//a",out,sizeof(out)));
    assert(!h743_storage_path("/ext/a\\b",out,sizeof(out)));
    assert(!h743_storage_path("/external/a",out,sizeof(out)));
    assert(!h743_storage_path("/ext/a",out,4));
    return 0;
}
