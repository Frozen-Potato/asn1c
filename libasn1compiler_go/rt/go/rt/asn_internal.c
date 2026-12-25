#include <asn_internal.h>

#ifdef ASN_DEBUG_INDENT_VARIABLE
/* Debug aid (ASN_EMIT_DEBUG=1): one definition, not thread-aware. */
int asn_debug_indent;
#endif

ssize_t
asn__format_to_callback(int (*cb)(const void *, size_t, void *key), void *key,
                        const char *fmt, ...) {
    char scratch[64];
    char *buf = scratch;
    size_t buf_size = sizeof(scratch);
    int wrote;
    int cb_ret;

    do {
        va_list args;
        va_start(args, fmt);

        wrote = vsnprintf(buf, buf_size, fmt, args);
        if(wrote < (ssize_t)buf_size) {
            if(wrote < 0) {
                if(buf != scratch) FREEMEM(buf);
		va_end(args);
                return -1;
            }
            break;
        }

        buf_size <<= 1;
        if(buf == scratch) {
            buf = MALLOC(buf_size);
            if(!buf) { va_end(args); return -1; }
        } else {
            void *p = REALLOC(buf, buf_size);
            if(!p) {
                FREEMEM(buf);
		va_end(args);
                return -1;
            }
            buf = p;
        }
    } while(1);

    cb_ret = cb(buf, wrote, key);
    if(buf != scratch) FREEMEM(buf);
    if(cb_ret < 0) {
        return -1;
    }

    return wrote;
}

void *
asn__struct_new(void **sptr, size_t size) {
    *sptr = CALLOC(1, size);
    return *sptr;
}

int
asn__buf_resize(uint8_t **buf, size_t size) {
    uint8_t *p = (uint8_t *)REALLOC(*buf, size);
    if(!p) return -1;
    *buf = p;
    return 0;
}

int
asn__buf_renew(uint8_t **buf, size_t size) {
    FREEMEM(*buf);
    *buf = (uint8_t *)MALLOC(size);
    return *buf ? 0 : -1;
}

int
asn__buf_assign(uint8_t **buf, const void *from, size_t size) {
    uint8_t *p = (uint8_t *)MALLOC(size + 1);
    if(!p) return -1;
    if(size) memcpy(p, from, size);
    ASN__NUL_TERMINATE(p, size);
    FREEMEM(*buf);
    *buf = p;
    return 0;
}
