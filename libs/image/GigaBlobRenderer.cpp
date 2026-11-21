/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaBlobRenderer.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace {

inline float clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

const float Far = 1e20f;

// One box-blur pass along rows: each pixel becomes the average of the 2r+1
// pixels around it (a running sum, so the cost does not grow with r).
void boxRows(float *buf, int w, int h, int r, std::vector<float> &row)
{
    const float inv = 1.0f / float(2 * r + 1);
    row.resize(size_t(w) * 4);

    for (int y = 0; y < h; y++) {
        float *line = buf + size_t(y) * w * 4;
        std::copy(line, line + size_t(w) * 4, row.begin());

        float s[4] = {0, 0, 0, 0};
        for (int x = 0; x <= r && x < w; x++) {
            for (int c = 0; c < 4; c++) s[c] += row[size_t(x) * 4 + c];
        }
        for (int x = 0; x < w; x++) {
            for (int c = 0; c < 4; c++) line[size_t(x) * 4 + c] = s[c] * inv;
            const int add = x + r + 1;
            const int sub = x - r;
            if (add < w) {
                for (int c = 0; c < 4; c++) s[c] += row[size_t(add) * 4 + c];
            }
            if (sub >= 0) {
                for (int c = 0; c < 4; c++) s[c] -= row[size_t(sub) * 4 + c];
            }
        }
    }
}

// The same along columns. Walks row by row (one running sum per column) so
// memory is read in order.
void boxColumns(float *buf, int w, int h, int r, std::vector<float> &copy, std::vector<float> &sums)
{
    const float inv = 1.0f / float(2 * r + 1);
    const size_t stride = size_t(w) * 4;
    copy.assign(buf, buf + stride * h);
    sums.assign(stride, 0.0f);

    for (int y = 0; y <= r && y < h; y++) {
        const float *src = copy.data() + stride * y;
        for (size_t i = 0; i < stride; i++) sums[i] += src[i];
    }
    for (int y = 0; y < h; y++) {
        float *dst = buf + stride * y;
        for (size_t i = 0; i < stride; i++) dst[i] = sums[i] * inv;
        const int add = y + r + 1;
        const int sub = y - r;
        if (add < h) {
            const float *src = copy.data() + stride * add;
            for (size_t i = 0; i < stride; i++) sums[i] += src[i];
        }
        if (sub >= 0) {
            const float *src = copy.data() + stride * sub;
            for (size_t i = 0; i < stride; i++) sums[i] -= src[i];
        }
    }
}

/**
 * 1D squared distance transform (Felzenszwalb & Huttenlocher, "Distance
 * Transforms of Sampled Functions"): d[q] = min_p (q - p)^2 + f[p], in O(n).
 * The lower envelope of the parabolas rooted at each p is built left to right.
 */
void distance1D(const float *f, float *d, int n, std::vector<int> &v, std::vector<float> &z)
{
    v.resize(n);
    z.resize(n + 1);
    int k = 0;
    int first = -1;
    for (int q = 0; q < n; q++) {
        if (f[q] < Far) { first = q; break; }
    }
    if (first < 0) {
        std::fill(d, d + n, Far);
        return;
    }
    v[0] = first;
    z[0] = -std::numeric_limits<float>::infinity();
    z[1] = std::numeric_limits<float>::infinity();
    for (int q = first + 1; q < n; q++) {
        if (f[q] >= Far) continue; // not a seed: contributes nothing
        // where the parabola at q crosses the last one of the envelope;
        // drop envelope parabolas that the new one hides (z[0] = -inf stops it)
        int p = v[k];
        float s = ((f[q] + float(q) * q) - (f[p] + float(p) * p)) / (2.0f * (q - p));
        while (s <= z[k]) {
            k--;
            p = v[k];
            s = ((f[q] + float(q) * q) - (f[p] + float(p) * p)) / (2.0f * (q - p));
        }
        k++;
        v[k] = q;
        z[k] = s;
        z[k + 1] = std::numeric_limits<float>::infinity();
    }
    k = 0;
    for (int q = 0; q < n; q++) {
        while (z[k + 1] < q) k++;
        const float dq = float(q - v[k]);
        d[q] = dq * dq + f[v[k]];
    }
}

/// Euclidean distance (in pixels) from every pixel to the nearest pixel where
/// @p seed is true. Rows first, then columns. Pixels outside the buffer are
/// never seeds.
void distanceTransform(const std::vector<char> &seed, int w, int h, std::vector<float> &out)
{
    const size_t n = size_t(w) * h;
    out.resize(n);
    std::vector<float> f(std::max(w, h)), d(std::max(w, h));
    std::vector<int> v;
    std::vector<float> z;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) f[x] = seed[size_t(y) * w + x] ? 0.0f : Far;
        distance1D(f.data(), d.data(), w, v, z);
        for (int x = 0; x < w; x++) out[size_t(y) * w + x] = d[x];
    }
    for (int x = 0; x < w; x++) {
        for (int y = 0; y < h; y++) f[y] = out[size_t(y) * w + x];
        distance1D(f.data(), d.data(), h, v, z);
        for (int y = 0; y < h; y++) out[size_t(y) * w + x] = d[y] >= Far ? Far : std::sqrt(d[y]);
    }
}

// Anti-aliased threshold of the alpha field @p f (4 floats per pixel, alpha at
// index 3) at pixel index i: 0 outside, 1 inside, a ramp of about @p width
// pixels across the edge. The slope comes from the neighbors, so the edge is
// equally sharp for a hard and a soft brush.
inline float edgeAt(const float *f, int w, size_t i, float t, float width)
{
    const float v = f[i * 4 + 3];
    const float gx = 0.5f * (f[(i + 1) * 4 + 3] - f[(i - 1) * 4 + 3]);
    const float gy = 0.5f * (f[(i + w) * 4 + 3] - f[(i - w) * 4 + 3]);
    const float g = std::sqrt(gx * gx + gy * gy);
    const float ramp = std::max(g * width, 1e-4f);
    return clamp01((v - t) / ramp + 0.5f);
}

} // namespace

GigaBlobRenderer::Settings GigaBlobRenderer::scaledForLevelOfDetail(const Settings &s, int lod)
{
    if (lod <= 0) return s;
    Settings r = s;
    const float scale = 1.0f / float(1 << lod);
    r.mergeDistance = s.mergeDistance * scale;
    // the edge stays about one screen pixel wide; it is not scaled
    return r;
}

float GigaBlobRenderer::closingRadius(const Settings &s)
{
    // a gap of up to mergeDistance fills: grow each side by half of it
    return 0.5f * std::min(std::max(s.mergeDistance, 0.0f), MaxMergeDistance);
}

int GigaBlobRenderer::neckColorRadius(const Settings &s)
{
    const float R = closingRadius(s);
    // three box passes reach 3r: far enough to find a stroke from anywhere in a neck
    return R < 0.25f ? 0 : int(std::ceil(R * 0.5f)) + 1;
}

int GigaBlobRenderer::colorBlendRadius(const Settings &s)
{
    const float R = closingRadius(s);
    const float r = R * clamp01(s.colorBlend);
    return r < 0.5f ? 0 : int(std::lround(r));
}

int GigaBlobRenderer::roundingRadius(const Settings &s)
{
    const float R = closingRadius(s);
    // Small and fixed: enough to blunt the sharp tip of a forming neck, never
    // enough to wipe out a thin neck between small dabs.
    return R < 0.25f ? 0 : (R < 6.0f ? 1 : 2);
}

int GigaBlobRenderer::margin(const Settings &s)
{
    const float R = closingRadius(s);
    const int closing = R > 0.0f
        ? int(std::ceil(2.0f * R + std::max(s.edgeSoftness, 0.25f))) + 3 * roundingRadius(s)
        : 0;
    const int color = 3 * std::max(neckColorRadius(s), colorBlendRadius(s));
    // +1 for the edge slope, +1 spare
    return std::max(closing, color) + 2;
}

float GigaBlobRenderer::threshold(const Settings &s)
{
    return 0.5f - 0.35f * clamp01(s.blobAmount);
}

void GigaBlobRenderer::blur3(float *buf, int w, int h, int r)
{
    if (r <= 0 || w <= 0 || h <= 0) return;
    std::vector<float> row, copy, sums;
    for (int pass = 0; pass < 3; pass++) {
        boxRows(buf, w, h, r, row);
        boxColumns(buf, w, h, r, copy, sums);
    }
}

void GigaBlobRenderer::render(const float *src, int w, int h,
                              float *dst, int outX, int outY, int outW, int outH,
                              const Settings &s)
{
    if (outW <= 0 || outH <= 0) return;

    const size_t n = size_t(w) * h;
    const float R = closingRadius(s);
    const int rNeck = neckColorRadius(s);
    const int rC = colorBlendRadius(s);
    const float t = threshold(s);
    const float width = std::max(s.edgeSoftness, 0.25f);

    // P = premultiplied copy of the strokes
    std::vector<float> P(n * 4);
    for (size_t i = 0; i < n; i++) {
        const float a = clamp01(src[i * 4 + 3]);
        P[i * 4 + 0] = src[i * 4 + 0] * a;
        P[i * 4 + 1] = src[i * 4 + 1] * a;
        P[i * 4 + 2] = src[i * 4 + 2] * a;
        P[i * 4 + 3] = a;
    }

    // Gooey joins: a "closing" of the shape. Grow the shape by R (every pixel
    // closer than R to a stroke), then shrink it back by R (keep only pixels
    // farther than R from anything the growing did not reach). Gaps narrower
    // than 2R fill with a rounded neck; everything else keeps its shape.
    std::vector<float> dOut;
    std::vector<float> closed; // rounded closing (alpha at index 3), if any
    if (R > 0.0f) {
        std::vector<char> seed(n);
        for (size_t i = 0; i < n; i++) seed[i] = P[i * 4 + 3] > t;
        std::vector<float> dIn;
        distanceTransform(seed, w, h, dIn);
        for (size_t i = 0; i < n; i++) seed[i] = !(dIn[i] <= R);
        distanceTransform(seed, w, h, dOut);

        // A neck that is just forming starts as a sharp spike. Round it off:
        // blur the closed shape a little and threshold it again at one half
        // (this smooths the outline the way surface tension would). Stored as a
        // 4-channel buffer only because blur3 works on those.
        const int rRound = roundingRadius(s);
        if (rRound > 0) {
            std::vector<float> c(n * 4, 0.0f);
            for (size_t i = 0; i < n; i++) c[i * 4 + 3] = clamp01(dOut[i] - R + 0.5f);
            blur3(c.data(), w, h, rRound);
            closed.swap(c);
        }
    }

    // colors: N = wide spread that reaches into the necks, C = narrow blend
    std::vector<float> N, C;
    if (rNeck > 0) {
        N = P;
        blur3(N.data(), w, h, rNeck);
    }
    if (rC > 0) {
        C = P;
        blur3(C.data(), w, h, rC);
    }

    for (int oy = 0; oy < outH; oy++) {
        const int y = oy + outY;
        for (int ox = 0; ox < outW; ox++) {
            const int x = ox + outX;
            float *out = dst + (size_t(oy) * outW + ox) * 4;

            // the edge needs one neighbor on each side
            if (x < 1 || y < 1 || x >= w - 1 || y >= h - 1) {
                out[0] = out[1] = out[2] = out[3] = 0.0f;
                continue;
            }

            const size_t i = size_t(y) * w + x;

            // the strokes themselves, with their own anti-aliased edge
            float alpha = edgeAt(P.data(), w, i, t, width);
            if (R > 0.0f) {
                // the closing, anti-aliased by its distance; moved half a pixel
                // inward so its pixel-stepped edge hides under the strokes' own edge
                const float joined = closed.empty()
                    ? clamp01((dOut[i] - R) / width)
                    : edgeAt(closed.data(), w, i, 0.5f, width);
                alpha = std::max(alpha, joined);
            }

            if (alpha <= 0.0f) {
                out[0] = out[1] = out[2] = out[3] = 0.0f;
                continue;
            }

            // color: the narrow blend or the stroke's own where there is one,
            // else the wide spread of the strokes around the neck
            const float *col = nullptr;
            if (rC > 0 && C[i * 4 + 3] > 1e-3f) {
                col = &C[i * 4];
            } else if (P[i * 4 + 3] > 1e-3f) {
                col = &P[i * 4];
            } else if (rNeck > 0 && N[i * 4 + 3] > 1e-7f) {
                col = &N[i * 4];
            } else if (rC > 0 && C[i * 4 + 3] > 1e-7f) {
                col = &C[i * 4];
            } else if (P[i * 4 + 3] > 1e-7f) {
                col = &P[i * 4];
            }

            if (!col) {
                out[0] = out[1] = out[2] = out[3] = 0.0f;
                continue;
            }

            const float inv = 1.0f / col[3];
            out[0] = col[0] * inv;
            out[1] = col[1] * inv;
            out[2] = col[2] * inv;
            out[3] = alpha;
        }
    }
}
