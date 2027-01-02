#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

struct oc_pair {
    uint8_t fo[4];
    uint8_t fn[4];
    uint8_t vo[4];
    uint8_t vn[4];
};

static const struct oc_pair pairs[] = {
    {{0x27,0xef,0x63,0x80}, {0x28,0xb5,0xd0,0x00}, {0x00,0x00,0x01,0x40}, {0x00,0x00,0x00,0xe1}},
    {{0x22,0xfc,0xe8,0xc0}, {0x26,0xfb,0x78,0x00}, {0x00,0x00,0x01,0x00}, {0x00,0x00,0x00,0xd1}},
    {{0x1f,0x4a,0xdd,0x40}, {0x25,0xd9,0x70,0x00}, {0x00,0x00,0x00,0xe0}, {0x00,0x00,0x00,0xc1}},
    {{0x1d,0x34,0xce,0x80}, {0x24,0x89,0xc8,0x00}, {0x00,0x00,0x00,0xc0}, {0x00,0x00,0x00,0x81}},
    {{0x1a,0x52,0x48,0x00}, {0x1e,0x84,0x60,0x00}, {0x00,0x00,0x00,0x90}, {0x00,0x00,0x00,0x41}},
    {{0x17,0xd7,0x84,0x00}, {0x1a,0x56,0xb0,0x00}, {0x00,0x00,0x00,0x80}, {0x00,0x00,0x00,0x10}}
};

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("fopen read"); return 1; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = malloc(sz);
    if (!buf) return 1;
    if (fread(buf, 1, sz, f) != (size_t)sz) return 1;
    fclose(f);

    int patched_opp = 0, patched_freq = 0;
    for (int p = 0; p < 6; p++) {
        uint8_t needle[8] = {0,0,0,0, pairs[p].fo[0], pairs[p].fo[1], pairs[p].fo[2], pairs[p].fo[3]};
        for (long i = 0; i <= sz - 48; i++) {
            if (memcmp(buf + i, needle, 8) == 0) {
                for (int w = 8; w <= 36; w++) {
                    if (memcmp(buf + i + w, pairs[p].vo, 4) == 0) {
                        memcpy(buf + i + w, pairs[p].vn, 4);
                        patched_opp++;
                        break;
                    }
                }
            }
        }
    }

    for (int p = 0; p < 6; p++) {
        for (long i = 0; i <= sz - 4; i++) {
            if (memcmp(buf + i, pairs[p].fo, 4) == 0) {
                memcpy(buf + i, pairs[p].fn, 4);
                patched_freq++;
            }
        }
    }

    printf("Patched %d OPP voltage pairs and %d frequency entries.\n", patched_opp, patched_freq);
    if (patched_freq == 0) return 2;

    f = fopen(argv[1], "wb");
    if (!f) { perror("fopen write"); return 1; }
    fwrite(buf, 1, sz, f);
    fclose(f);
    free(buf);
    return 0;
}
