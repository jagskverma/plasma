#include <math.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C"
#endif
void fair_brain(const float *genes, size_t glen, const float *input, size_t ilen,
                float *out, size_t olen, size_t n) {
    if (n > glen / 192 || n > ilen / 24 || n > olen / 8) return;
    for (size_t i = 0; i < n; ++i) {
        for (size_t row = 0; row < 8; ++row) {
            float sum = 0;
            for (size_t j = 0; j < 24; ++j)
                sum += genes[i*192 + row*24 + j] * input[i*24 + j];
            out[i*8 + row] = sum / (1.f + fabsf(sum));
        }
    }
}
