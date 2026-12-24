#ifndef HUFFMAN_CORE_ONLY  
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <wchar.h>


/* =============================================================================
 *  PART 1 : HUFFMAN CODING ENGINE (pure C, no Windows dependency)
 * ============================================================================= */

#define HUF_SYMBOLS         256     /* every possible byte value 0..255          */
#define HUF_MAX_CODE_BYTES  32      /* 256 bits: deeper than any 256-leaf tree   */
#define HUF_FIXED_HEADER    18      /* signature + size + CRC + symbol count     */
#define HUF_ENTRY_SIZE      5       /* 1 byte symbol + 4 byte frequency          */
#define HUF_VERSION         1

/* Result codes returned by the compressor / decompressor */
typedef enum {
    HUF_OK = 0,
    HUF_ERR_MEMORY,         /* malloc / calloc failed                          */
    HUF_ERR_TOO_LARGE,      /* input bigger than the format supports           */
    HUF_ERR_NOT_HUF,        /* signature missing: not a .huf file              */
    HUF_ERR_VERSION,        /* unknown format version                          */
    HUF_ERR_TRUNCATED,      /* file ends before the expected data              */
    HUF_ERR_BAD_HEADER,     /* frequency table is inconsistent                 */
    HUF_ERR_CORRUPT_DATA,   /* encoded bit stream is damaged                   */
    HUF_ERR_CHECKSUM        /* decoded data fails the CRC-32 check             */
} HufStatus;

/* Node of the Huffman BINARY TREE */
typedef struct HuffNode {
    unsigned char       symbol;     /* byte value (meaningful for leaves only)   */
    unsigned long long  freq;       /* weight = number of occurrences            */
    int                 order;      /* tie-breaker so the tree is deterministic  */
    struct HuffNode    *left;       /* child reached with bit 0                  */
    struct HuffNode    *right;      /* child reached with bit 1                  */
} HuffNode;

/* MIN HEAP of node pointers, used as the PRIORITY QUEUE */
typedef struct {
    HuffNode  **items;
    int         size;
    int         capacity;
} MinHeap;

/* Huffman code of one symbol, packed into bits (bit i = bit (7 - i%8) of byte i/8) */
typedef struct {
    unsigned char bits[HUF_MAX_CODE_BYTES];
    int           length;           /* number of bits, 0 if the symbol is unused */
} HuffCode;


/* ---------------------------- Binary tree -------------------------------- */

static HuffNode *node_create(unsigned char symbol, unsigned long long freq, int order,
                             HuffNode *left, HuffNode *right)
{
    HuffNode *node = (HuffNode *)malloc(sizeof(HuffNode));
    if (node == NULL)
        return NULL;
    node->symbol = symbol;
    node->freq   = freq;
    node->order  = order;
    node->left   = left;
    node->right  = right;
    return node;
}

static int node_is_leaf(const HuffNode *node)
{
    return node->left == NULL && node->right == NULL;
}

/* Post-order traversal that releases every node of the tree */
static void tree_free(HuffNode *root)
{
    if (root == NULL)
        return;
    tree_free(root->left);
    tree_free(root->right);
    free(root);
}


/* ------------------------- Min heap / priority queue --------------------- */

/* Ordering rule: smaller frequency first; equal frequencies use 'order', which
 * makes compressor and decompressor build the identical tree. */
static int node_less(const HuffNode *a, const HuffNode *b)
{
    if (a->freq != b->freq)
        return a->freq < b->freq;
    return a->order < b->order;
}

static MinHeap *heap_create(int capacity)
{
    MinHeap *heap = (MinHeap *)malloc(sizeof(MinHeap));
    if (heap == NULL)
        return NULL;
    heap->items = (HuffNode **)malloc(sizeof(HuffNode *) * (size_t)capacity);
    if (heap->items == NULL) {
        free(heap);
        return NULL;
    }
    heap->size = 0;
    heap->capacity = capacity;
    return heap;
}

/* Frees the heap; if freeNodes is set, also frees the trees still inside it */
static void heap_destroy(MinHeap *heap, int freeNodes)
{
    int i;
    if (heap == NULL)
        return;
    if (freeNodes)
        for (i = 0; i < heap->size; i++)
            tree_free(heap->items[i]);
    free(heap->items);
    free(heap);
}

static void heap_swap(MinHeap *heap, int i, int j)
{
    HuffNode *tmp = heap->items[i];
    heap->items[i] = heap->items[j];
    heap->items[j] = tmp;
}

/* Move item i up while it is smaller than its parent */
static void heap_sift_up(MinHeap *heap, int i)
{
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!node_less(heap->items[i], heap->items[parent]))
            break;
        heap_swap(heap, i, parent);
        i = parent;
    }
}

/* Move item i down while a child is smaller than it */
static void heap_sift_down(MinHeap *heap, int i)
{
    for (;;) {
        int left = 2 * i + 1, right = 2 * i + 2, smallest = i;
        if (left < heap->size && node_less(heap->items[left], heap->items[smallest]))
            smallest = left;
        if (right < heap->size && node_less(heap->items[right], heap->items[smallest]))
            smallest = right;
        if (smallest == i)
            break;
        heap_swap(heap, i, smallest);
        i = smallest;
    }
}

static int heap_push(MinHeap *heap, HuffNode *node)
{
    if (heap->size >= heap->capacity)
        return 0;
    heap->items[heap->size] = node;
    heap_sift_up(heap, heap->size);
    heap->size++;
    return 1;
}

static HuffNode *heap_pop(MinHeap *heap)
{
    HuffNode *top;
    if (heap->size == 0)
        return NULL;
    top = heap->items[0];
    heap->size--;
    if (heap->size > 0) {
        heap->items[0] = heap->items[heap->size];
        heap_sift_down(heap, 0);
    }
    return top;
}


/* --------------------------- Huffman algorithm --------------------------- */

/* FREQUENCY COUNTING: how many times each byte value occurs */
static void count_frequencies(const unsigned char *data, size_t length,
                              unsigned long long freq[HUF_SYMBOLS])
{
    size_t i;
    memset(freq, 0, sizeof(unsigned long long) * HUF_SYMBOLS);
    for (i = 0; i < length; i++)
        freq[data[i]]++;
}

/* Builds the Huffman tree. *outRoot is NULL when every frequency is zero. */
static HufStatus build_huffman_tree(const unsigned long long freq[HUF_SYMBOLS], HuffNode **outRoot)
{
    MinHeap *heap;
    int s, nextOrder = HUF_SYMBOLS;     /* internal nodes are ordered after leaves */

    *outRoot = NULL;
    heap = heap_create(HUF_SYMBOLS);
    if (heap == NULL)
        return HUF_ERR_MEMORY;

    /* Step 1: one leaf per byte value that occurs */
    for (s = 0; s < HUF_SYMBOLS; s++) {
        if (freq[s] > 0) {
            HuffNode *leaf = node_create((unsigned char)s, freq[s], s, NULL, NULL);
            if (leaf == NULL) {
                heap_destroy(heap, 1);
                return HUF_ERR_MEMORY;
            }
            heap_push(heap, leaf);
        }
    }

    /* Step 2: repeatedly merge the two least frequent trees */
    while (heap->size > 1) {
        HuffNode *a = heap_pop(heap);
        HuffNode *b = heap_pop(heap);
        HuffNode *parent = node_create(0, a->freq + b->freq, nextOrder++, a, b);
        if (parent == NULL) {
            tree_free(a);
            tree_free(b);
            heap_destroy(heap, 1);
            return HUF_ERR_MEMORY;
        }
        heap_push(heap, parent);
    }

    /* Step 3: the last remaining tree is the Huffman tree */
    *outRoot = heap_pop(heap);
    heap_destroy(heap, 0);
    return HUF_OK;
}

/* Depth-first walk: left edge appends 0, right edge appends 1 (BITWISE ops) */
static void generate_codes(const HuffNode *node, unsigned char path[HUF_MAX_CODE_BYTES],
                           int depth, HuffCode codes[HUF_SYMBOLS])
{
    unsigned char mask;

    if (node_is_leaf(node)) {
        memcpy(codes[node->symbol].bits, path, HUF_MAX_CODE_BYTES);
        codes[node->symbol].length = depth;
        return;
    }
    mask = (unsigned char)(0x80 >> (depth & 7));

    path[depth >> 3] &= (unsigned char)~mask;          /* bit 0 for the left child  */
    generate_codes(node->left, path, depth + 1, codes);

    path[depth >> 3] |= mask;                           /* bit 1 for the right child */
    generate_codes(node->right, path, depth + 1, codes);
}

/* Builds the tree for 'freq' and fills the code table.
 * Special case: with only one distinct symbol the tree is a single leaf, so the
 * symbol is given the 1-bit code "0". */
static HufStatus huffman_build_codes(const unsigned long long freq[HUF_SYMBOLS],
                                     HuffCode codes[HUF_SYMBOLS], int *uniqueCount)
{
    HuffNode *root;
    unsigned char path[HUF_MAX_CODE_BYTES];
    HufStatus status;
    int s, unique = 0;

    memset(codes, 0, sizeof(HuffCode) * HUF_SYMBOLS);
    for (s = 0; s < HUF_SYMBOLS; s++)
        if (freq[s] > 0)
            unique++;
    if (uniqueCount != NULL)
        *uniqueCount = unique;

    status = build_huffman_tree(freq, &root);
    if (status != HUF_OK)
        return status;
    if (root != NULL) {
        if (node_is_leaf(root)) {
            codes[root->symbol].length = 1;             /* bits[] already zero = "0" */
        } else {
            memset(path, 0, sizeof(path));
            generate_codes(root, path, 0, codes);
        }
    }
    tree_free(root);
    return HUF_OK;
}

/* Total number of encoded bits = sum of (frequency x code length) */
static unsigned long long huffman_total_bits(const unsigned long long freq[HUF_SYMBOLS],
                                             const HuffCode codes[HUF_SYMBOLS])
{
    unsigned long long total = 0;
    int s;
    for (s = 0; s < HUF_SYMBOLS; s++)
        total += freq[s] * (unsigned long long)codes[s].length;
    return total;
}


/* ------------------------- Byte order and CRC-32 ------------------------- */

static void put_u16(unsigned char *p, unsigned int v)
{
    p[0] = (unsigned char)(v & 0xFFu);
    p[1] = (unsigned char)((v >> 8) & 0xFFu);
}

static void put_u32(unsigned char *p, unsigned int v)
{
    int i;
    for (i = 0; i < 4; i++)
        p[i] = (unsigned char)((v >> (8 * i)) & 0xFFu);
}

static void put_u64(unsigned char *p, unsigned long long v)
{
    int i;
    for (i = 0; i < 8; i++)
        p[i] = (unsigned char)((v >> (8 * i)) & 0xFFu);
}

static unsigned int get_u16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static unsigned int get_u32(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

static unsigned long long get_u64(const unsigned char *p)
{
    unsigned long long v = 0;
    int i;
    for (i = 7; i >= 0; i--)
        v = (v << 8) | p[i];
    return v;
}

/* Standard CRC-32 (polynomial 0xEDB88320), table driven */
static unsigned int crc32_compute(const unsigned char *data, size_t length)
{
    static unsigned int table[256];
    static int ready = 0;
    unsigned int crc = 0xFFFFFFFFu;
    size_t i;

    if (!ready) {
        unsigned int n, k, c;
        for (n = 0; n < 256; n++) {
            c = n;
            for (k = 0; k < 8; k++)
                c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[n] = c;
        }
        ready = 1;
    }
    for (i = 0; i < length; i++)
        crc = table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}


/* ------------------------------ Compression ------------------------------ */

/* Compresses 'in' into a newly allocated .huf image (*out, *outLen).
 * The caller frees *out. Works for empty input (header only). */
static HufStatus huffman_compress(const unsigned char *in, size_t inLen,
                                  unsigned char **out, size_t *outLen)
{
    unsigned long long freq[HUF_SYMBOLS];
    unsigned long long totalBits, dataBytes, bitPos;
    HuffCode *codes;
    unsigned char *buf, *p, *data;
    size_t headerLen, i;
    int s, b, unique = 0;
    HufStatus status;

    *out = NULL;
    *outLen = 0;
    if ((unsigned long long)inLen > 0xFFFFFFFFull)   /* frequencies are stored in 4 bytes */
        return HUF_ERR_TOO_LARGE;

    count_frequencies(in, inLen, freq);

    codes = (HuffCode *)malloc(sizeof(HuffCode) * HUF_SYMBOLS);
    if (codes == NULL)
        return HUF_ERR_MEMORY;
    status = huffman_build_codes(freq, codes, &unique);
    if (status != HUF_OK) {
        free(codes);
        return status;
    }

    totalBits = huffman_total_bits(freq, codes);
    dataBytes = (totalBits + 7) / 8;
    headerLen = HUF_FIXED_HEADER + (size_t)unique * HUF_ENTRY_SIZE;
    if (dataBytes > (unsigned long long)((size_t)-1 - headerLen)) {
        free(codes);
        return HUF_ERR_TOO_LARGE;
    }

    buf = (unsigned char *)calloc(headerLen + (size_t)dataBytes, 1);   /* zero-filled */
    if (buf == NULL) {
        free(codes);
        return HUF_ERR_MEMORY;
    }

    /* Header */
    buf[0] = 'H';
    buf[1] = 'U';
    buf[2] = 'F';
    buf[3] = HUF_VERSION;
    put_u64(buf + 4, (unsigned long long)inLen);
    put_u32(buf + 12, crc32_compute(in, inLen));
    put_u16(buf + 16, (unsigned int)unique);
    p = buf + HUF_FIXED_HEADER;
    for (s = 0; s < HUF_SYMBOLS; s++) {
        if (freq[s] > 0) {
            p[0] = (unsigned char)s;
            put_u32(p + 1, (unsigned int)freq[s]);
            p += HUF_ENTRY_SIZE;
        }
    }

    /* Encoded bit stream: append the code of every input byte, MSB first */
    data = buf + headerLen;
    bitPos = 0;
    for (i = 0; i < inLen; i++) {
        const HuffCode *code = &codes[in[i]];
        for (b = 0; b < code->length; b++) {
            if (code->bits[b >> 3] & (0x80 >> (b & 7)))
                data[(size_t)(bitPos >> 3)] |= (unsigned char)(0x80 >> (bitPos & 7));
            bitPos++;
        }
    }

    free(codes);
    *out = buf;
    *outLen = headerLen + (size_t)dataBytes;
    return HUF_OK;
}


/* ----------------------------- Decompression ----------------------------- */

/* Validates and decodes a .huf image into a newly allocated buffer.
 * The caller frees *out (it is always non-NULL on success, even for 0 bytes). */
static HufStatus huffman_decompress(const unsigned char *in, size_t inLen,
                                    unsigned char **out, size_t *outLen)
{
    unsigned long long freq[HUF_SYMBOLS];
    unsigned long long origSize, sum = 0, totalBits, needBytes, bitPos, produced;
    unsigned int storedCrc;
    HuffCode *codes = NULL;
    HuffNode *root = NULL;
    unsigned char *result = NULL;
    const unsigned char *data;
    size_t headerLen, dataLen;
    int count, k, prevSymbol = -1;
    HufStatus status = HUF_OK;

    *out = NULL;
    *outLen = 0;

    /* 1. Header checks */
    if (inLen < 4 || in[0] != 'H' || in[1] != 'U' || in[2] != 'F')
        return HUF_ERR_NOT_HUF;
    if (in[3] != HUF_VERSION)
        return HUF_ERR_VERSION;
    if (inLen < HUF_FIXED_HEADER)
        return HUF_ERR_TRUNCATED;

    origSize  = get_u64(in + 4);
    storedCrc = get_u32(in + 12);
    count     = (int)get_u16(in + 16);
    if (count > HUF_SYMBOLS)
        return HUF_ERR_BAD_HEADER;
    headerLen = HUF_FIXED_HEADER + (size_t)count * HUF_ENTRY_SIZE;
    if (inLen < headerLen)
        return HUF_ERR_TRUNCATED;

    /* 2. Read the frequency table (symbols must be strictly increasing) */
    memset(freq, 0, sizeof(freq));
    for (k = 0; k < count; k++) {
        const unsigned char *entry = in + HUF_FIXED_HEADER + (size_t)k * HUF_ENTRY_SIZE;
        unsigned int f = get_u32(entry + 1);
        if ((int)entry[0] <= prevSymbol || f == 0)
            return HUF_ERR_BAD_HEADER;
        prevSymbol = entry[0];
        freq[entry[0]] = f;
        sum += f;
    }
    if (sum != origSize)
        return HUF_ERR_BAD_HEADER;
    if (origSize != (unsigned long long)(size_t)origSize)
        return HUF_ERR_TOO_LARGE;

    /* 3. Rebuild the same codes to know how long the bit stream must be */
    codes = (HuffCode *)malloc(sizeof(HuffCode) * HUF_SYMBOLS);
    if (codes == NULL)
        return HUF_ERR_MEMORY;
    status = huffman_build_codes(freq, codes, NULL);
    if (status != HUF_OK)
        goto cleanup;
    totalBits = huffman_total_bits(freq, codes);
    needBytes = (totalBits + 7) / 8;
    dataLen = inLen - headerLen;
    if ((unsigned long long)dataLen < needBytes) {
        status = HUF_ERR_TRUNCATED;
        goto cleanup;
    }
    if ((unsigned long long)dataLen > needBytes) {     /* extra bytes = damaged file */
        status = HUF_ERR_CORRUPT_DATA;
        goto cleanup;
    }
    data = in + headerLen;

    /* 4. Rebuild the Huffman tree */
    status = build_huffman_tree(freq, &root);
    if (status != HUF_OK)
        goto cleanup;

    result = (unsigned char *)malloc(origSize > 0 ? (size_t)origSize : 1);
    if (result == NULL) {
        status = HUF_ERR_MEMORY;
        goto cleanup;
    }

    /* 5. Decode: walk the tree bit by bit, emit a byte at every leaf */
    bitPos = 0;
    produced = 0;
    if (root != NULL && node_is_leaf(root)) {
        /* Single distinct symbol: every code is the single bit 0 */
        for (produced = 0; produced < origSize; produced++) {
            if (data[(size_t)(bitPos >> 3)] & (0x80 >> (bitPos & 7))) {
                status = HUF_ERR_CORRUPT_DATA;
                goto cleanup;
            }
            bitPos++;
            result[(size_t)produced] = root->symbol;
        }
    } else if (root != NULL) {
        const HuffNode *node = root;
        while (produced < origSize) {
            int bit;
            if (bitPos >= needBytes * 8) {             /* ran out of bits */
                status = HUF_ERR_CORRUPT_DATA;
                goto cleanup;
            }
            bit = (data[(size_t)(bitPos >> 3)] >> (7 - (int)(bitPos & 7))) & 1;
            bitPos++;
            node = bit ? node->right : node->left;
            if (node_is_leaf(node)) {
                result[(size_t)produced++] = node->symbol;
                node = root;
            }
        }
    }

    /* 6. Padding bits after the last code must be zero */
    for (; bitPos < needBytes * 8; bitPos++) {
        if (data[(size_t)(bitPos >> 3)] & (0x80 >> (bitPos & 7))) {
            status = HUF_ERR_CORRUPT_DATA;
            goto cleanup;
        }
    }

    /* 7. Integrity check */
    if (crc32_compute(result, (size_t)origSize) != storedCrc) {
        status = HUF_ERR_CHECKSUM;
        goto cleanup;
    }

    *out = result;
    *outLen = (size_t)origSize;
    result = NULL;                                      /* ownership moved to caller */

cleanup:
    free(result);
    tree_free(root);
    free(codes);
    return status;
}


#ifndef HUFFMAN_CORE_ONLY
/* =============================================================================
 *  PART 2 : SIMPLE WINDOWS GUI (Win32 API)
 * ============================================================================= */
#include <shellapi.h>

enum { ID_FILE = 101, ID_RESTORE, ID_TEXT, ID_CODES };

#define PATH_CAP    1024
#define MAX_INPUT   (256u * 1024u * 1024u)
#define SHOW_LIMIT  30000
#define HUF_FILTER  L"Compressed files (*.huf)\0*.huf\0All files\0*.*\0"
#define ALL_FILTER  L"All files\0*.*\0"
#define INFO        RGB(60, 70, 85)
#define GOOD        RGB(20, 120, 65)
#define BAD         RGB(185, 30, 30)

static HWND g_main, g_box, g_msg, g_codes;
static HFONT g_font, g_big;
static int g_dpi = 96;
static COLORREF g_color = INFO;
static unsigned long long g_freq[HUF_SYMBOLS];   /* for "Show codes" */

static int S(int v) { return MulDiv(v, g_dpi, 96); }

/* Show a message at the bottom of the window */
static void say(COLORREF color, const wchar_t *fmt, ...)
{
    wchar_t text[PATH_CAP + 400];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(text, PATH_CAP + 399, fmt, ap);
    va_end(ap);
    text[PATH_CAP + 399] = 0;
    g_color = color;
    SetWindowTextW(g_msg, text);
    InvalidateRect(g_msg, NULL, TRUE);
    UpdateWindow(g_msg);
}

static void fail(const wchar_t *why)
{
    say(BAD, L"%ls", why);
    MessageBoxW(g_main, why, L"Something went wrong", MB_OK | MB_ICONWARNING);
}

/* ------------------------------- Files ----------------------------------- */

static unsigned char *read_file(const wchar_t *path, size_t *len, unsigned int limit)
{
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    LARGE_INTEGER size;
    unsigned char *buf = NULL;
    DWORD got = 0;

    if (h == INVALID_HANDLE_VALUE) {
        fail(L"The file could not be opened. Close other programs using it and try again.");
        return NULL;
    }
    if (!GetFileSizeEx(h, &size))
        fail(L"The file could not be read.");
    else if (size.QuadPart > (LONGLONG)limit)
        fail(L"This file is too big. The limit is 256 MB.");
    else if ((buf = (unsigned char *)malloc((size_t)size.QuadPart + 1)) == NULL)
        fail(L"Not enough memory to open this file.");
    else if (!ReadFile(h, buf, (DWORD)size.QuadPart, &got, NULL) || got != (DWORD)size.QuadPart) {
        free(buf);
        buf = NULL;
        fail(L"The file could not be read.");
    } else
        *len = got;
    CloseHandle(h);
    return buf;
}

/* Writes a temporary file first, so a failed save never destroys an old file */
static int write_file(const wchar_t *path, const unsigned char *data, size_t len)
{
    wchar_t part[PATH_CAP + 8];
    DWORD done = 0;
    int ok = 0;
    HANDLE h;

    _snwprintf(part, PATH_CAP + 7, L"%ls.part", path);
    part[PATH_CAP + 7] = 0;
    h = CreateFileW(part, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        ok = WriteFile(h, data, (DWORD)len, &done, NULL) && done == (DWORD)len;
        if (!CloseHandle(h))
            ok = 0;
        if (ok)
            ok = MoveFileExW(part, path, MOVEFILE_REPLACE_EXISTING);
        if (!ok)
            DeleteFileW(part);
    }
    if (!ok)
        fail(L"The file could not be saved. Check free disk space or choose another folder.");
    return ok;
}

static int ask(int save, const wchar_t *filter, const wchar_t *ext, wchar_t *path)
{
    OPENFILENAMEW o;
    ZeroMemory(&o, sizeof(o));
    o.lStructSize = sizeof(o);
    o.hwndOwner   = g_main;
    o.lpstrFilter = filter;
    o.lpstrFile   = path;
    o.nMaxFile    = PATH_CAP;
    o.lpstrDefExt = ext;
    o.Flags = OFN_HIDEREADONLY | OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    return save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o);
}

static int is_huf(const wchar_t *p)
{
    size_t n = wcslen(p);
    return n >= 4 && _wcsicmp(p + n - 4, L".huf") == 0;
}

/* ------------------------------- Actions --------------------------------- */

static void pack(const unsigned char *data, size_t len, const wchar_t *src, wchar_t *out)
{
    unsigned char *packed;
    size_t n;

    if (!ask(1, HUF_FILTER, L"huf", out)) {
        say(INFO, L"Cancelled. Nothing was saved.");
        return;
    }
    if (src != NULL && _wcsicmp(src, out) == 0) {
        fail(L"Choose a different name, so your original file is not replaced.");
        return;
    }
    say(INFO, L"Working...");
    if (huffman_compress(data, len, &packed, &n) != HUF_OK) {
        fail(L"Not enough memory to compress this.");
        return;
    }
    if (write_file(out, packed, n)) {
        count_frequencies(data, len, g_freq);
        EnableWindow(g_codes, len > 0);
        if (n < len)
            say(GOOD, L"Done! %.1f%% smaller (%lu bytes to %lu bytes).\nSaved as %ls",
                100.0 * (double)(len - n) / (double)len, (unsigned long)len, (unsigned long)n, out);
        else
            say(INFO, L"Saved, but not smaller (%lu bytes to %lu bytes). This is normal for tiny files, "
                      L"photos, videos and ZIP files.\n%ls", (unsigned long)len, (unsigned long)n, out);
    }
    free(packed);
}

static void compress_file(const wchar_t *src)
{
    wchar_t out[PATH_CAP];
    size_t len;
    unsigned char *data = read_file(src, &len, MAX_INPUT);

    if (data == NULL)
        return;
    _snwprintf(out, PATH_CAP - 1, L"%ls.huf", src);      /* keeps the old extension */
    out[PATH_CAP - 1] = 0;
    pack(data, len, src, out);
    free(data);
}

/* Show restored text in the box, only if the box is empty */
static void show_text(const unsigned char *p, size_t len)
{
    static wchar_t wide[SHOW_LIMIT], out[2 * SHOW_LIMIT + 1];
    int n, i, j = 0;

    if (len == 0 || len > SHOW_LIMIT || GetWindowTextLengthW(g_box) || memchr(p, 0, len))
        return;
    n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (LPCSTR)p, (int)len, wide, SHOW_LIMIT);
    for (i = 0; i < n; i++) {
        if (wide[i] == L'\n' && (i == 0 || wide[i - 1] != L'\r'))
            out[j++] = L'\r';
        out[j++] = wide[i];
    }
    out[j] = 0;
    SetWindowTextW(g_box, out);
}

static void restore_file(const wchar_t *src)
{
    wchar_t out[PATH_CAP];
    const wchar_t *name = wcsrchr(src, L'\\');
    unsigned char *data, *plain;
    size_t n, len;
    HufStatus st;

    data = read_file(src, &n, MAX_INPUT + 2048);         /* .huf has a small header */
    if (data == NULL)
        return;
    say(INFO, L"Working...");
    st = huffman_decompress(data, n, &plain, &len);
    free(data);
    if (st != HUF_OK) {
        fail(st == HUF_ERR_NOT_HUF ? L"This is not a .huf file made by this program." :
             st == HUF_ERR_MEMORY  ? L"Not enough memory to restore this file." :
                                     L"This .huf file is damaged or unsupported, so it cannot be restored.");
        return;
    }
    count_frequencies(plain, len, g_freq);
    EnableWindow(g_codes, len > 0);
    show_text(plain, len);

    name = name ? name + 1 : src;
    _snwprintf(out, PATH_CAP - 1, L"%.*lsrestored_%ls", (int)(name - src), src, name);
    out[PATH_CAP - 1] = 0;
    if (is_huf(out))
        out[wcslen(out) - 4] = 0;
    if (wcschr(out + (name - src), L'.') == NULL && wcslen(out) + 5 < PATH_CAP)
        wcscat(out, L".txt");

    if (!ask(1, ALL_FILTER, NULL, out))
        say(INFO, L"Cancelled. The restored file was not saved.");
    else if (write_file(out, plain, len))
        say(GOOD, L"Done! Your file is back, exactly as before.\nSaved as %ls", out);
    free(plain);
}

static void compress_text(void)
{
    int w = GetWindowTextLengthW(g_box), n;
    wchar_t *wide, out[PATH_CAP] = L"my_text.txt.huf";
    unsigned char *bytes;

    if (w == 0) {
        say(BAD, L"Type or paste some text in the box first.");
        return;
    }
    wide = (wchar_t *)malloc(((size_t)w + 1) * sizeof(wchar_t));
    bytes = (unsigned char *)malloc((size_t)w * 4);
    if (wide != NULL && bytes != NULL) {
        w = GetWindowTextW(g_box, wide, w + 1);
        n = WideCharToMultiByte(CP_UTF8, 0, wide, w, (LPSTR)bytes, w * 4, NULL, NULL);
        pack(bytes, (size_t)n, NULL, out);
    } else
        fail(L"Not enough memory for this text.");
    free(wide);
    free(bytes);
}

/* The 15 most common characters and their Huffman codes */
static void show_codes(void)
{
    HuffCode codes[HUF_SYMBOLS];
    char used[HUF_SYMBOLS] = {0};
    wchar_t text[6000], name[16];
    int i, s, best, b, pos;

    if (huffman_build_codes(g_freq, codes, NULL) != HUF_OK)
        return;
    pos = _snwprintf(text, 6000, L"Characters used more often get shorter codes.\n\n");
    for (i = 0; i < 15; i++) {
        for (best = -1, s = 0; s < HUF_SYMBOLS; s++)
            if (g_freq[s] && !used[s] && (best < 0 || g_freq[s] > g_freq[best]))
                best = s;
        if (best < 0)
            break;
        used[best] = 1;
        if (best == ' ')                    wcscpy(name, L"space");
        else if (best == '\n')              wcscpy(name, L"new line");
        else if (best > 32 && best < 127) { name[0] = (wchar_t)best; name[1] = 0; }
        else                                _snwprintf(name, 16, L"byte %d", best);
        pos += _snwprintf(text + pos, 6000 - pos, L"%ls   (%lu times)   code: ",
                          name, (unsigned long)g_freq[best]);
        for (b = 0; b < codes[best].length; b++)
            text[pos++] = (codes[best].bits[b >> 3] & (0x80 >> (b & 7))) ? L'1' : L'0';
        text[pos++] = L'\n';
    }
    text[pos] = 0;
    MessageBoxW(g_main, text, L"Huffman codes", MB_OK);
}

/* ------------------------------- Window ---------------------------------- */

static HWND add(const wchar_t *cls, const wchar_t *text, DWORD style,
                int x, int y, int w, int h, int id, HFONT font)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h),
                             g_main, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}

static void draw_button(const DRAWITEMSTRUCT *d)
{
    RECT r = d->rcItem;
    wchar_t t[64];
    HBRUSH b = CreateSolidBrush((d->itemState & ODS_DISABLED) ? RGB(170, 178, 190) :
                                (d->itemState & ODS_SELECTED) ? RGB(20, 70, 160) : RGB(35, 100, 210));
    FillRect(d->hDC, &r, b);
    DeleteObject(b);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, RGB(255, 255, 255));
    SelectObject(d->hDC, d->CtlID <= ID_RESTORE ? g_big : g_font);
    GetWindowTextW(d->hwndItem, t, 64);
    DrawTextW(d->hDC, t, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (d->itemState & ODS_FOCUS) {
        InflateRect(&r, -S(3), -S(3));
        DrawFocusRect(d->hDC, &r);
    }
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    wchar_t path[PATH_CAP] = L"";

    switch (msg) {
    case WM_CREATE: {
        const DWORD btn = BS_OWNERDRAW | WS_TABSTOP;
        g_main = hwnd;
        add(L"STATIC", L"Make a file smaller, or get it back", 0, 24, 16, 512, 30, 0, g_big);
        add(L"STATIC", L"Click a button, or drag a file onto this window.", 0, 24, 48, 512, 22, 0, g_font);
        add(L"BUTTON", L"Compress a file", btn, 24, 82, 248, 56, ID_FILE, g_font);
        add(L"BUTTON", L"Restore a .huf file", btn, 288, 82, 248, 56, ID_RESTORE, g_font);
        add(L"STATIC", L"Or type or paste text here:", 0, 24, 156, 512, 22, 0, g_font);
        g_box = add(L"EDIT", L"", WS_BORDER | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL |
                    ES_WANTRETURN, 24, 180, 512, 130, 0, g_font);
        SendMessageW(g_box, EM_SETLIMITTEXT, 0, 0);
        add(L"BUTTON", L"Compress this text", btn, 24, 320, 248, 38, ID_TEXT, g_font);
        g_codes = add(L"BUTTON", L"Show codes", btn | WS_DISABLED, 288, 320, 248, 38, ID_CODES, g_font);
        g_msg = add(L"STATIC", L"Ready.", SS_NOPREFIX, 24, 372, 512, 60, 0, g_font);
        DragAcceptFiles(hwnd, TRUE);
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(wp) != BN_CLICKED)
            break;
        if (LOWORD(wp) == ID_FILE && ask(0, ALL_FILTER, NULL, path))
            compress_file(path);
        else if (LOWORD(wp) == ID_RESTORE && ask(0, HUF_FILTER, NULL, path))
            restore_file(path);
        else if (LOWORD(wp) == ID_TEXT)
            compress_text();
        else if (LOWORD(wp) == ID_CODES)
            show_codes();
        return 0;
    case WM_DROPFILES: {
        UINT got = DragQueryFileW((HDROP)wp, 0, path, PATH_CAP);
        DragFinish((HDROP)wp);
        if (got) {
            if (is_huf(path)) restore_file(path);
            else              compress_file(path);
        }
        return 0;
    }
    case WM_DRAWITEM:
        draw_button((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wp, (HWND)lp == g_msg ? g_color : RGB(25, 35, 50));
        SetBkColor((HDC)wp, RGB(255, 255, 255));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

typedef BOOL (WINAPI *SetDpiAwareFn)(void);

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    SetDpiAwareFn aware;
    WNDCLASSW wc;
    RECT r;
    MSG msg;
    HDC screen;

    (void)prev;
    (void)cmd;
    aware = (SetDpiAwareFn)(void (*)(void))GetProcAddress(GetModuleHandleW(L"user32.dll"),
                                                          "SetProcessDPIAware");
    if (aware)
        aware();
    screen = GetDC(NULL);
    g_dpi = GetDeviceCaps(screen, LOGPIXELSY);
    ReleaseDC(NULL, screen);

    g_font = CreateFontW(-S(15), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 5, 0, L"Segoe UI");
    g_big  = CreateFontW(-S(20), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 5, 0, L"Segoe UI");

    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc   = window_proc;
    wc.hInstance     = inst;
    wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = L"SimpleHuffman";
    RegisterClassW(&wc);

    SetRect(&r, 0, 0, S(560), S(440));
    AdjustWindowRect(&r, style, FALSE);
    if (!CreateWindowExW(0, wc.lpszClassName, L"File Compressor (Huffman Coding)", style,
                         CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                         NULL, NULL, inst, NULL))
        return 1;
    ShowWindow(g_main, show);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        /* Without this, pressing Esc in the text box closes the program */
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE)
            continue;
        if (msg.message == WM_KEYDOWN && msg.wParam == 'A' && msg.hwnd == g_box &&
            (GetKeyState(VK_CONTROL) & 0x8000)) {
            SendMessageW(g_box, EM_SETSEL, 0, -1);
            continue;
        }
        if (IsDialogMessageW(g_main, &msg))
            continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    DeleteObject(g_font);
    DeleteObject(g_big);
    return (int)msg.wParam;
}

#endif /* HUFFMAN_CORE_ONLY */
