/*
 * Small software renderer for the assembly video.
 *
 *   render scene.bin frames.bin WIDTH HEIGHT > frames.rgb
 *
 * scene.bin  (written by make_video.py)
 *   uint32 objects; for each: uint32 triangles, float r g b (0..1),
 *   float kind (0 solid, 1 glass, 2 light: not shaded), then 9 floats per triangle.
 * frames.bin
 *   uint32 frames; for each: float eye[3], target[3], fov (degrees), ground z,
 *   then for each object: float tx ty tz alpha (alpha 0: not drawn).
 *
 * Each frame is written as WIDTH x HEIGHT RGB24 on the standard output, for
 * ffmpeg. Drawn at twice the size and averaged down; flat shading, one sun
 * with a shadow map, a ground plane, dark outlines where depth, part or
 * facet change.
 *
 * Build: gcc -O3 -march=native -ffast-math -o render render.c -lm
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SS 2          /* supersampling */
#define SHADOW 1536   /* shadow map size */

typedef struct { float x, y, z; } V3;
typedef struct {
  uint32_t n;
  float rgb[3], kind;
  V3 *v;        /* 3 per triangle, model position */
  V3 lo, hi;
} Object;
typedef struct { float tx, ty, tz, alpha; } Pose;

static V3 v3(float x, float y, float z) { V3 r = {x, y, z}; return r; }
static V3 add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static V3 sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static V3 mul(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 cross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static V3 norm(V3 a) { float l = sqrtf(dot(a, a)); return l > 1e-12f ? mul(a, 1.0f / l) : v3(0, 0, 1); }

static void die(const char *msg) { fprintf(stderr, "render: %s\n", msg); exit(1); }
static void need(void *p, size_t size, size_t n, FILE *f) { if (fread(p, size, n, f) != n) die("short file"); }

/* Buffers at the supersampled size */
static int W, H;
static float *depth;      /* distance along the view axis, large when empty */
static float *col;        /* rgb */
static float *nrm;        /* facet normal */
static int *ident;        /* object + 1, 0 = nothing */
static float *ldepth;     /* layer of a glass object */
static float *lcol;
static float *shadow;     /* depth from the sun */

/* Camera of the current frame */
static V3 eye, cam_r, cam_u, cam_f;
static float focal;       /* pixels */
/* Sun */
static V3 sun, sun_r, sun_u;
static float sh_cx, sh_cy, sh_scale, sh_far;

static inline int project(V3 p, float *sx, float *sy, float *sz) {
  V3 d = sub(p, eye);
  float z = dot(d, cam_f);
  if (z < 1.0f) return 0;
  *sx = W * 0.5f + focal * dot(d, cam_r) / z;
  *sy = H * 0.5f - focal * dot(d, cam_u) / z;
  *sz = z;
  return 1;
}

/* Fills one triangle in a depth/colour/normal/id set of buffers. 1/z is
   linear on the screen: interpolated, then inverted. */
static void fill(V3 a, V3 b, V3 c, const float rgb[3], V3 n, int id, float *zbuf, float *cbuf, float *nbuf, int *ibuf,
                 const float *limit) {
  float ax, ay, az, bx, by, bz, cx, cy, cz;
  if (!project(a, &ax, &ay, &az) || !project(b, &bx, &by, &bz) || !project(c, &cx, &cy, &cz)) return;
  float minx = fminf(ax, fminf(bx, cx)), maxx = fmaxf(ax, fmaxf(bx, cx));
  float miny = fminf(ay, fminf(by, cy)), maxy = fmaxf(ay, fmaxf(by, cy));
  int x0 = (int) floorf(minx), x1 = (int) ceilf(maxx), y0 = (int) floorf(miny), y1 = (int) ceilf(maxy);
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > W - 1) x1 = W - 1;
  if (y1 > H - 1) y1 = H - 1;
  if (x1 < x0 || y1 < y0) return;
  float den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
  if (fabsf(den) < 1e-9f) return;
  float inv = 1.0f / den;
  float ia = 1.0f / az, ib = 1.0f / bz, ic = 1.0f / cz;
  for (int y = y0; y <= y1; y++) {
    float py = y + 0.5f;
    for (int x = x0; x <= x1; x++) {
      float px = x + 0.5f;
      float w0 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) * inv;
      float w1 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) * inv;
      float w2 = 1.0f - w0 - w1;
      if (w0 < -1e-5f || w1 < -1e-5f || w2 < -1e-5f) continue;
      float z = 1.0f / (w0 * ia + w1 * ib + w2 * ic);
      int i = y * W + x;
      if (z >= zbuf[i] || (limit && z >= limit[i])) continue;
      zbuf[i] = z;
      cbuf[i * 3] = rgb[0], cbuf[i * 3 + 1] = rgb[1], cbuf[i * 3 + 2] = rgb[2];
      if (nbuf) nbuf[i * 3] = n.x, nbuf[i * 3 + 1] = n.y, nbuf[i * 3 + 2] = n.z;
      if (ibuf) ibuf[i] = id;
    }
  }
}

/* Depth of one triangle seen from the sun (orthographic) */
static void fill_shadow(V3 a, V3 b, V3 c) {
  float x[3], y[3], z[3];
  V3 p[3] = {a, b, c};
  for (int k = 0; k < 3; k++) {
    x[k] = (dot(p[k], sun_r) - sh_cx) * sh_scale + SHADOW * 0.5f;
    y[k] = (dot(p[k], sun_u) - sh_cy) * sh_scale + SHADOW * 0.5f;
    z[k] = sh_far - dot(p[k], sun);   /* small = close to the sun */
  }
  int x0 = (int) floorf(fminf(x[0], fminf(x[1], x[2]))), x1 = (int) ceilf(fmaxf(x[0], fmaxf(x[1], x[2])));
  int y0 = (int) floorf(fminf(y[0], fminf(y[1], y[2]))), y1 = (int) ceilf(fmaxf(y[0], fmaxf(y[1], y[2])));
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > SHADOW - 1) x1 = SHADOW - 1;
  if (y1 > SHADOW - 1) y1 = SHADOW - 1;
  float den = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2]);
  if (fabsf(den) < 1e-9f) return;
  float inv = 1.0f / den;
  for (int yy = y0; yy <= y1; yy++) {
    for (int xx = x0; xx <= x1; xx++) {
      float px = xx + 0.5f, py = yy + 0.5f;
      float w0 = ((y[1] - y[2]) * (px - x[2]) + (x[2] - x[1]) * (py - y[2])) * inv;
      float w1 = ((y[2] - y[0]) * (px - x[2]) + (x[0] - x[2]) * (py - y[2])) * inv;
      float w2 = 1.0f - w0 - w1;
      if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue;
      float d = w0 * z[0] + w1 * z[1] + w2 * z[2];
      float *s = &shadow[yy * SHADOW + xx];
      if (d < *s) *s = d;
    }
  }
}

/* 1 in the sun, 0 in the shade, soft at the edge */
static float lit(V3 p, float bias) {
  float x = (dot(p, sun_r) - sh_cx) * sh_scale + SHADOW * 0.5f;
  float y = (dot(p, sun_u) - sh_cy) * sh_scale + SHADOW * 0.5f;
  float d = sh_far - dot(p, sun) - bias;
  int xi = (int) x, yi = (int) y;
  if (xi < 2 || yi < 2 || xi > SHADOW - 3 || yi > SHADOW - 3) return 1.0f;
  float sum = 0;
  for (int dy = -2; dy <= 2; dy++)
    for (int dx = -2; dx <= 2; dx++) sum += d <= shadow[(yi + dy) * SHADOW + xi + dx] ? 1.0f : 0.0f;
  return sum / 25.0f;
}

int main(int argc, char **argv) {
  if (argc != 5) die("usage: render scene.bin frames.bin width height");
  int OW = atoi(argv[3]), OH = atoi(argv[4]);
  W = OW * SS, H = OH * SS;
  FILE *fs = fopen(argv[1], "rb"), *ff = fopen(argv[2], "rb");
  if (!fs || !ff) die("cannot open the scene or the frames");
  uint32_t nobj, nframes;
  need(&nobj, 4, 1, fs);
  Object *obj = calloc(nobj, sizeof(Object));
  for (uint32_t i = 0; i < nobj; i++) {
    need(&obj[i].n, 4, 1, fs);
    need(obj[i].rgb, 4, 3, fs);
    need(&obj[i].kind, 4, 1, fs);
    obj[i].v = malloc(sizeof(V3) * 3 * (obj[i].n ? obj[i].n : 1));
    need(obj[i].v, sizeof(V3), 3 * (size_t) obj[i].n, fs);
    obj[i].lo = v3(1e9f, 1e9f, 1e9f), obj[i].hi = v3(-1e9f, -1e9f, -1e9f);
    for (uint32_t k = 0; k < 3 * obj[i].n; k++) {
      V3 p = obj[i].v[k];
      obj[i].lo = v3(fminf(obj[i].lo.x, p.x), fminf(obj[i].lo.y, p.y), fminf(obj[i].lo.z, p.z));
      obj[i].hi = v3(fmaxf(obj[i].hi.x, p.x), fmaxf(obj[i].hi.y, p.y), fmaxf(obj[i].hi.z, p.z));
    }
  }
  need(&nframes, 4, 1, ff);
  size_t px = (size_t) W * H;
  depth = malloc(px * 4), col = malloc(px * 12), nrm = malloc(px * 12), ident = malloc(px * 4);
  ldepth = malloc(px * 4), lcol = malloc(px * 12);
  shadow = malloc((size_t) SHADOW * SHADOW * 4);
  float *final = malloc(px * 12);
  uint8_t *out = malloc((size_t) OW * OH * 3);
  Pose *pose = malloc(sizeof(Pose) * nobj);
  int *order = malloc(sizeof(int) * nobj);

  /* The sun: from the front left, high */
  sun = norm(v3(-0.45f, -0.62f, 0.95f));
  sun_r = norm(cross(v3(0, 0, 1), sun));
  sun_u = cross(sun, sun_r);

  for (uint32_t f = 0; f < nframes; f++) {
    float cam[8];
    need(cam, 4, 8, ff);
    need(pose, sizeof(Pose), nobj, ff);
    eye = v3(cam[0], cam[1], cam[2]);
    V3 target = v3(cam[3], cam[4], cam[5]);
    float ground = cam[7];
    cam_f = norm(sub(target, eye));
    cam_r = norm(cross(cam_f, v3(0, 0, 1)));
    cam_u = cross(cam_r, cam_f);
    focal = 0.5f * H / tanf(cam[6] * 0.5f * (float) M_PI / 180.0f);

    /* What the sun sees: bounds of everything drawn */
    float lo_r = 1e9f, hi_r = -1e9f, lo_u = 1e9f, hi_u = -1e9f, hi_s = -1e9f;
    for (uint32_t i = 0; i < nobj; i++) {
      if (pose[i].alpha <= 0.0f) continue;
      V3 t = v3(pose[i].tx, pose[i].ty, pose[i].tz);
      for (int k = 0; k < 8; k++) {
        V3 c = add(t, v3(k & 1 ? obj[i].hi.x : obj[i].lo.x, k & 2 ? obj[i].hi.y : obj[i].lo.y, k & 4 ? obj[i].hi.z : obj[i].lo.z));
        float r = dot(c, sun_r), u = dot(c, sun_u), s = dot(c, sun);
        lo_r = fminf(lo_r, r), hi_r = fmaxf(hi_r, r), lo_u = fminf(lo_u, u), hi_u = fmaxf(hi_u, u), hi_s = fmaxf(hi_s, s);
      }
    }
    sh_cx = (lo_r + hi_r) * 0.5f, sh_cy = (lo_u + hi_u) * 0.5f;
    sh_scale = (SHADOW - 8) / fmaxf(fmaxf(hi_r - lo_r, hi_u - lo_u), 1.0f);
    sh_far = hi_s + 1.0f;
    for (size_t i = 0; i < (size_t) SHADOW * SHADOW; i++) shadow[i] = 1e9f;
    for (size_t i = 0; i < px; i++) depth[i] = 1e9f, ident[i] = 0;

    /* Solid parts: shadow map, then the picture */
    for (uint32_t i = 0; i < nobj; i++) {
      if (pose[i].alpha < 0.99f || obj[i].kind == 1.0f) continue;
      V3 t = v3(pose[i].tx, pose[i].ty, pose[i].tz);
      for (uint32_t k = 0; k < obj[i].n; k++) {
        V3 a = add(obj[i].v[k * 3], t), b = add(obj[i].v[k * 3 + 1], t), c = add(obj[i].v[k * 3 + 2], t);
        if (obj[i].kind != 2.0f) fill_shadow(a, b, c);
        V3 n = norm(cross(sub(b, a), sub(c, a)));
        /* facets are seen from both sides: the normal faces the camera */
        if (dot(n, sub(eye, a)) < 0) n = mul(n, -1.0f);
        fill(a, b, c, obj[i].rgb, n, (int) i + 1, depth, col, nrm, ident, NULL);
      }
    }

    /* Light, shade, ground and sky */
    for (int y = 0; y < H; y++) {
      for (int x = 0; x < W; x++) {
        int i = y * W + x;
        float *o = &final[i * 3];
        V3 ray = norm(add(add(mul(cam_r, (x + 0.5f - W * 0.5f) / focal), mul(cam_u, -(y + 0.5f - H * 0.5f) / focal)), cam_f));
        if (ident[i]) {
          V3 n = v3(nrm[i * 3], nrm[i * 3 + 1], nrm[i * 3 + 2]);
          float t = depth[i] / dot(ray, cam_f);
          V3 p = add(eye, mul(ray, t));
          float kind = obj[ident[i] - 1].kind;
          float shade = 1.0f;
          if (kind != 2.0f) {
            float nl = dot(n, sun);
            float s = nl > 0 ? lit(add(p, mul(n, 0.35f)), 0.25f) : 0.0f;
            /* sky light from above, a little bounce from below, the sun */
            shade = 0.40f + 0.13f * (n.z * 0.5f + 0.5f) + 0.52f * fmaxf(nl, 0.0f) * s;
          }
          o[0] = col[i * 3] * shade, o[1] = col[i * 3 + 1] * shade, o[2] = col[i * 3 + 2] * shade;
        } else {
          /* sky, a soft gradient */
          float g = 0.5f + 0.5f * ray.z;
          float sky[3] = {0.80f + 0.12f * g, 0.84f + 0.10f * g, 0.89f + 0.08f * g};
          o[0] = sky[0], o[1] = sky[1], o[2] = sky[2];
          if (ray.z < -1e-4f) {
            float t = (ground - eye.z) / ray.z;
            V3 p = add(eye, mul(ray, t));
            float s = lit(p, 0.3f);
            float tone = 0.80f + 0.14f * s;
            /* the ground fades into the sky far away */
            float fade = fminf(1.0f, t / 2600.0f);
            fade = fade * fade;
            depth[i] = t * dot(ray, cam_f);
            for (int k = 0; k < 3; k++) o[k] = (tone * (k == 2 ? 1.02f : 1.0f)) * (1.0f - fade) + sky[k] * fade;
          }
        }
      }
    }

    /* Outlines: where the part, the depth or the facet changes */
    for (int y = 1; y < H - 1; y++) {
      for (int x = 1; x < W - 1; x++) {
        int i = y * W + x;
        if (!ident[i] && !ident[i + 1] && !ident[i + W]) continue;
        float edge = 0;
        const int nb[2] = {i + 1, i + W};
        for (int k = 0; k < 2; k++) {
          int j = nb[k];
          if (ident[i] != ident[j]) { edge = 1; break; }
          if (!ident[i]) continue;
          float dz = fabsf(depth[i] - depth[j]);
          if (dz > 0.012f * depth[i] + 0.6f) { edge = 1; break; }
          float nn = nrm[i * 3] * nrm[j * 3] + nrm[i * 3 + 1] * nrm[j * 3 + 1] + nrm[i * 3 + 2] * nrm[j * 3 + 2];
          if (nn < 0.75f) edge = fmaxf(edge, 0.55f);
        }
        if (edge > 0) {
          float k = 1.0f - 0.62f * edge;
          final[i * 3] *= k, final[i * 3 + 1] *= k, final[i * 3 + 2] *= k;
        }
      }
    }

    /* Glass and ghosted parts, the farthest first: only the nearest surface
       of each is drawn, mixed with what is behind */
    int nt = 0;
    for (uint32_t i = 0; i < nobj; i++)
      if (pose[i].alpha > 0.0f && (pose[i].alpha < 0.99f || obj[i].kind == 1.0f)) order[nt++] = (int) i;
    for (int a = 0; a < nt; a++)
      for (int b = a + 1; b < nt; b++) {
        V3 ca = add(mul(add(obj[order[a]].lo, obj[order[a]].hi), 0.5f), v3(pose[order[a]].tx, pose[order[a]].ty, pose[order[a]].tz));
        V3 cb = add(mul(add(obj[order[b]].lo, obj[order[b]].hi), 0.5f), v3(pose[order[b]].tx, pose[order[b]].ty, pose[order[b]].tz));
        if (dot(sub(cb, eye), cam_f) > dot(sub(ca, eye), cam_f)) { int tmp = order[a]; order[a] = order[b]; order[b] = tmp; }
      }
    for (int a = 0; a < nt; a++) {
      int i = order[a];
      float alpha = obj[i].kind == 1.0f ? fminf(pose[i].alpha, 0.30f) : pose[i].alpha;
      V3 t = v3(pose[i].tx, pose[i].ty, pose[i].tz);
      for (size_t k = 0; k < px; k++) ldepth[k] = 1e9f;
      for (uint32_t k = 0; k < obj[i].n; k++) {
        V3 p0 = add(obj[i].v[k * 3], t), p1 = add(obj[i].v[k * 3 + 1], t), p2 = add(obj[i].v[k * 3 + 2], t);
        V3 n = norm(cross(sub(p1, p0), sub(p2, p0)));
        if (dot(n, sub(eye, p0)) < 0) n = mul(n, -1.0f);
        float shade = 0.46f + 0.13f * (n.z * 0.5f + 0.5f) + 0.46f * fmaxf(dot(n, sun), 0.0f);
        float rgb[3] = {obj[i].rgb[0] * shade, obj[i].rgb[1] * shade, obj[i].rgb[2] * shade};
        fill(p0, p1, p2, rgb, n, 0, ldepth, lcol, NULL, NULL, depth);
      }
      for (int y = 1; y < H - 1; y++) {
        for (int x = 1; x < W - 1; x++) {
          int k = y * W + x;
          if (ldepth[k] > 1e8f) continue;
          /* the outline of the layer is drawn stronger: glass shows by its edges */
          int rim = ldepth[k + 1] > 1e8f || ldepth[k - 1] > 1e8f || ldepth[k + W] > 1e8f || ldepth[k - W] > 1e8f ||
                    fabsf(ldepth[k] - ldepth[k + 1]) > 0.012f * ldepth[k] + 0.6f ||
                    fabsf(ldepth[k] - ldepth[k + W]) > 0.012f * ldepth[k] + 0.6f;
          float m = rim ? fminf(1.0f, alpha + 0.35f) : alpha;
          float dark = rim ? 0.45f : 1.0f;
          for (int c = 0; c < 3; c++) final[k * 3 + c] = final[k * 3 + c] * (1.0f - m) + lcol[k * 3 + c] * dark * m;
        }
      }
    }

    /* Averaged down to the output size */
    for (int y = 0; y < OH; y++) {
      for (int x = 0; x < OW; x++) {
        float s[3] = {0, 0, 0};
        for (int dy = 0; dy < SS; dy++)
          for (int dx = 0; dx < SS; dx++) {
            const float *p = &final[((y * SS + dy) * W + x * SS + dx) * 3];
            s[0] += p[0], s[1] += p[1], s[2] += p[2];
          }
        for (int c = 0; c < 3; c++) {
          float v = s[c] / (SS * SS);
          out[(y * OW + x) * 3 + c] = (uint8_t) (255.0f * fminf(fmaxf(v, 0.0f), 1.0f) + 0.5f);
        }
      }
    }
    if (fwrite(out, 3, (size_t) OW * OH, stdout) != (size_t) OW * OH) die("cannot write a frame");
  }
  return 0;
}
