// Adapted from Grafkom Warp Jump v3. See README for provenance.
#include "raylib.h"
#include <math.h>
#define SCR_W 1280
#define SCR_H 720
typedef struct { float x,y; } V2;
/* ═══════════════════════════════════════════════════════
 *  FUNGSI TRANSFORMASI 2D
 *
 *  Matriks Translasi:         Matriks Rotasi:
 *  | 1  0  tx |               | cos θ  -sin θ  0 |
 *  | 0  1  ty |               | sin θ   cos θ  0 |
 *  | 0  0   1 |               |   0       0    1 |
 *
 *  Matriks Scale:             Matriks Shear:
 *  | sx  0   0 |              |  1   shx  0 |
 *  |  0  sy  0 |              | shy   1   0 |
 *  |  0   0  1 |              |  0    0   1 |
 * ═══════════════════════════════════════════════════════ */

/* Translasi: P' = P + T */
static inline V2 Trans(V2 p, float tx, float ty) {
    return (V2){ p.x + tx, p.y + ty };
}

/* Rotasi: P'x = x·cosθ − y·sinθ,  P'y = x·sinθ + y·cosθ */
static inline V2 Rot(V2 p, float deg) {
    float r = deg * PI / 180.0f;
    return (V2){ p.x*cosf(r) - p.y*sinf(r),
                 p.x*sinf(r) + p.y*cosf(r) };
}

/* Scale: P'x = sx·x,  P'y = sy·y */
static inline V2 Scl(V2 p, float sx, float sy) {
    return (V2){ p.x * sx, p.y * sy };
}

/* Shear horizontal: P'x = x + shx·y */
static inline V2 ShrX(V2 p, float shx) {
    return (V2){ p.x + shx * p.y, p.y };
}

/* Refleksi terhadap sumbu-Y: P'x = -x */
static inline V2 ReflY(V2 p) {
    return (V2){ -p.x, p.y };
}

/* Pipeline transformasi lengkap untuk satu titik lokal kereta */
static V2 ApplyTrain(V2 local, float sx, float sy, float shx) {
    local = Scl(local, sx, sy);
    local = ShrX(local, shx);
    return local;
}

/* Konversi ke Vector2 raylib */
static inline Vector2 V(V2 p) { return (Vector2){ p.x, p.y }; }

/* ═══════════════════════════════════════════════════════
 *  GAMBAR QUAD DARI 4 TITIK (2 segitiga)
 *  Urutan: TL → TR → BR → BL  (CCW di screen-space Y-down)
 * ═══════════════════════════════════════════════════════ */
static void DrawQuad4(V2 tl, V2 tr, V2 br, V2 bl, Color c) {
    /* Segitiga 1 */
    DrawTriangle(V(tl), V(bl), V(br), c);
    /* Segitiga 2 */
    DrawTriangle(V(tl), V(br), V(tr), c);
}

/* ═══════════════════════════════════════════════════════
 *  GAMBAR RECT DENGAN TRANSFORMASI PENUH
 *  (x,y) = sudut kiri-atas dalam koordinat lokal kereta
 *  ox,oy = offset translasi akhir ke layar
 * ═══════════════════════════════════════════════════════ */
static void DrawRectT(float x, float y, float w, float h,
                      float ox, float oy,
                      float sx, float sy, float shx,
                      Color fill, Color outline)
{
    /* 4 sudut dalam lokal space */
    V2 corners[4] = { {x,y}, {x+w,y}, {x+w,y+h}, {x,y+h} };

    /* Terapkan transformasi scale + shear ke setiap sudut */
    for (int i = 0; i < 4; i++) {
        corners[i] = ApplyTrain(corners[i], sx, sy, shx);
        corners[i].x += ox;
        corners[i].y += oy;
    }

    /* Gambar quad berisi */
    DrawQuad4(corners[0], corners[1], corners[2], corners[3], fill);

    /* Gambar outline (4 sisi) */
    for (int i = 0; i < 4; i++) {
        int j = (i+1) % 4;
        DrawLineEx(V(corners[i]), V(corners[j]), 1.5f, outline);
    }
}

/* ═══════════════════════════════════════════════════════
 *  GAMBAR SEGITIGA ARBITRARY DENGAN TRANSFORMASI
 * ═══════════════════════════════════════════════════════ */
static void DrawTriT(V2 a, V2 b, V2 c,
                     float ox, float oy,
                     float sx, float sy, float shx,
                     Color fill)
{
    V2 pts[3] = {a, b, c};
    for (int i = 0; i < 3; i++) {
        pts[i] = ApplyTrain(pts[i], sx, sy, shx);
        pts[i].x += ox; pts[i].y += oy;
    }
    float cross = (b.x-a.x)*(c.y-a.y) - (b.y-a.y)*(c.x-a.x);
    DrawTriangle(V(pts[0]), V(pts[cross>0?2:1]), V(pts[cross>0?1:2]), fill);
}

/* ═══════════════════════════════════════════════════════
 *  GAMBAR LINGKARAN DENGAN TRANSFORMASI
 *  → Lingkaran menjadi ellipse saat sy != sx
 * ═══════════════════════════════════════════════════════ */
static void DrawCircT(float cx, float cy, float r,
                      float ox, float oy,
                      float sx, float sy, float shx,
                      Color fill, Color outline)
{
    V2 c = {cx, cy};
    c = ApplyTrain(c, sx, sy, shx);
    c.x += ox; c.y += oy;

    int rx = (int)(r * fabsf(sx));
    int ry = (int)(r * fabsf(sy));
    if (rx < 1) rx = 1;
    if (ry < 1) ry = 1;

    DrawEllipse((int)c.x, (int)c.y, rx, ry, fill);
    DrawEllipseLines((int)c.x, (int)c.y, rx, ry, outline);
}

/* ═══════════════════════════════════════════════════════
 *  KERETA LUAR ANGKASA (ASTRAL EXPRESS)
 *  Berdasarkan sketsa: gerbong kiri + sambungan + lokomotif kanan
 *
 *  Koordinat LOKAL (sebelum transformasi), origin di tengah kereta:
 *
 *      ←  Gerbong  →← Sambung →←    Lokomotif    →
 *      [-440 .. -170][-170..-90][-90 .. +230]
 *
 * ═══════════════════════════════════════════════════════ */
static void DrawTrain(float ox, float oy, float sx, float sy, float shx)
{
    /* ── Palet Warna ── */
    Color BODY   = (Color){210, 212, 215, 255};  /* abu terang */
    Color DARK   = (Color){ 70,  72,  80, 255};  /* abu gelap  */
    Color MED    = (Color){140, 142, 150, 255};  /* abu sedang */
    Color WIN    = (Color){180, 220, 245, 210};  /* jendela    */
    Color WHEEL  = (Color){ 45,  45,  50, 255};  /* roda       */
    Color RROD   = (Color){220,  50,  50, 255};  /* batang merah */
    Color OL     = (Color){ 25,  25,  30, 255};  /* outline    */

    /* ════════════════════════════════
     *  GERBONG PENUMPANG (sisi kiri)
     * ════════════════════════════════ */

    /* Badan utama gerbong */
    DrawRectT(-440, -58, 270, 78, ox, oy, sx, sy, shx, BODY, OL);

    /* Atap melengkung atas gerbong (persegi + dome atas) */
    DrawRectT(-440, -90, 270, 35, ox, oy, sx, sy, shx, MED, OL);

    /* Puncak atap dome (ellipse) */
    DrawCircT(-305, -90, 14, ox, oy, sx, sy, shx, MED, OL);

    /* Sirip kiri atas (segitiga) */
    DrawTriT((V2){-440,-90}, (V2){-475,-68}, (V2){-440,-48},
             ox, oy, sx, sy, shx, DARK);

    /* Sirip kiri bawah */
    DrawTriT((V2){-440, 8}, (V2){-475, 20}, (V2){-440, 20},
             ox, oy, sx, sy, shx, DARK);

    /* 3 Jendela gerbong */
    DrawRectT(-428, -50, 58, 42, ox, oy, sx, sy, shx, WIN, OL);
    DrawRectT(-355, -50, 58, 42, ox, oy, sx, sy, shx, WIN, OL);
    DrawRectT(-282, -50, 58, 42, ox, oy, sx, sy, shx, WIN, OL);

    /* Pintu gerbong */
    DrawRectT(-208, -48, 32, 68, ox, oy, sx, sy, shx, DARK, OL);
    /* Gagang pintu (lingkaran kecil) */
    DrawCircT(-178, -14, 4, ox, oy, sx, sy, shx, MED, OL);

    /* 2 Roda gerbong */
    DrawCircT(-370, 25, 25, ox, oy, sx, sy, shx, WHEEL, MED);
    DrawCircT(-225, 25, 25, ox, oy, sx, sy, shx, WHEEL, MED);
    DrawCircT(-370, 25, 10, ox, oy, sx, sy, shx, MED, OL);
    DrawCircT(-225, 25, 10, ox, oy, sx, sy, shx, MED, OL);

    /* ════════════════════════════════
     *  SAMBUNGAN ACCORDION (bellows)
     *  Zigzag antara -170 s/d -90
     * ════════════════════════════════ */
    DrawRectT(-172, -58, 85, 78, ox, oy, sx, sy, shx,
              (Color){90,92,100,180}, (Color){50,52,58,255});

    /* Garis-garis zigzag accordion */
    {
        int n = 7;
        float ax0 = -168, ax1 = -92;
        float dxStep = (ax1 - ax0) / n;
        for (int i = 0; i < n; i++) {
            float ax = ax0 + i * dxStep;
            float bx = ax + dxStep;
            float ay = (i % 2 == 0) ? -58.0f :  20.0f;
            float by = (i % 2 == 0) ?  20.0f : -58.0f;

            V2 pa = ApplyTrain((V2){ax, ay}, sx, sy, shx);
            V2 pb = ApplyTrain((V2){bx, by}, sx, sy, shx);
            pa.x += ox; pa.y += oy;
            pb.x += ox; pb.y += oy;
            DrawLineEx(V(pa), V(pb), 2.0f, DARK);
        }
    }

    /* ════════════════════════════════
     *  LOKOMOTIF (sisi kanan)
     * ════════════════════════════════ */

    /* Rangka bawah lokomotif */
    DrawRectT(-90, -12, 320, 32, ox, oy, sx, sy, shx, DARK, OL);

    /* Badan boiler (silinder panjang) */
    DrawRectT(-88, -55, 245, 47, ox, oy, sx, sy, shx, BODY, OL);

    /* Kubah depan boiler (setengah lingkaran) */
    DrawCircT(157, -32, 27, ox, oy, sx, sy, shx, MED, OL);

    /* Kabin masinis */
    DrawRectT(-90, -98, 90, 88, ox, oy, sx, sy, shx, BODY, OL);

    /* Jendela kabin */
    DrawRectT(-78, -86, 62, 34, ox, oy, sx, sy, shx, WIN, OL);

    /* Atap kabin */
    DrawRectT(-95, -105, 100, 12, ox, oy, sx, sy, shx, DARK, OL);

    /* Sayap atap lokomotif (trapesium) */
    DrawTriT((V2){-95,-105}, (V2){  5,-105}, (V2){ 18,-90},
             ox, oy, sx, sy, shx, DARK);
    DrawTriT((V2){-95,-105}, (V2){ 18, -90}, (V2){-95,-95},
             ox, oy, sx, sy, shx, DARK);

    /* Deflector belakang (sirip kanan boiler) */
    DrawTriT((V2){155,-55}, (V2){195,-80}, (V2){195,-55},
             ox, oy, sx, sy, shx, DARK);

    /* Cerobong asap — batang */
    DrawRectT(35, -83, 32, 30, ox, oy, sx, sy, shx, DARK, OL);
    /* Kepala cerobong (trapesium atas) */
    DrawTriT((V2){ 25,-96}, (V2){ 78,-96}, (V2){ 67,-83},
             ox, oy, sx, sy, shx, DARK);
    DrawTriT((V2){ 25,-96}, (V2){ 67,-83}, (V2){ 35,-83},
             ox, oy, sx, sy, shx, DARK);

    /* Cowcatcher / plow (segitiga kanan depan) */
    DrawTriT((V2){200, -5}, (V2){200, 20}, (V2){265, 38},
             ox, oy, sx, sy, shx, DARK);
    DrawTriT((V2){155,-55}, (V2){200, -5}, (V2){265, 38},
             ox, oy, sx, sy, shx, DARK);

    /* 3 Roda penggerak besar */
    DrawCircT( 10, 30, 28, ox, oy, sx, sy, shx, WHEEL, MED);
    DrawCircT( 85, 30, 28, ox, oy, sx, sy, shx, WHEEL, MED);
    DrawCircT(160, 30, 28, ox, oy, sx, sy, shx, WHEEL, MED);

    /* Detail tengah roda */
    DrawCircT( 10, 30, 11, ox, oy, sx, sy, shx, MED, OL);
    DrawCircT( 85, 30, 11, ox, oy, sx, sy, shx, MED, OL);
    DrawCircT(160, 30, 11, ox, oy, sx, sy, shx, MED, OL);

    /* Batang penghubung roda (connecting rod) */
    {
        V2 p1 = ApplyTrain((V2){ 10, 30}, sx, sy, shx);
        V2 p2 = ApplyTrain((V2){160, 30}, sx, sy, shx);
        p1.x += ox; p1.y += oy;
        p2.x += ox; p2.y += oy;
        DrawLineEx(V(p1), V(p2), 6.0f * sy, RROD);
    }

    /* Roda kecil depan (pilot wheel) */
    DrawCircT(195, 25, 14, ox, oy, sx, sy, shx, WHEEL, MED);
}

/* ═══════════════════════════════════════════════════════
 *  PORTAL WARP
 *  Dibangun dari cincin-cincin segitiga yang berputar
 * ═══════════════════════════════════════════════════════ */
static void DrawWarpPortal(float cx, float cy, float radius,
                            float rotAngle, float intensity)
{
    const int N_RING = 9;
    const int N_SEG  = 14;   /* segitiga per ring */

    /* Gambar dari ring terluar ke dalam */
    for (int ring = N_RING - 1; ring >= 0; ring--) {
        float rInner = radius * ((float)(ring)   / N_RING);
        float rOuter = radius * ((float)(ring+1) / N_RING);

        float t = (float)ring / (N_RING - 1);   /* 0 = dalam, 1 = luar */

        for (int i = 0; i < N_SEG; i++) {
            float a0 = (360.0f * i       / N_SEG + rotAngle) * PI / 180.0f;
            float a1 = (360.0f * (i+1.0f)/ N_SEG + rotAngle) * PI / 180.0f;

            Vector2 pi0 = { cx + rInner * cosf(a0), cy + rInner * sinf(a0) };
            Vector2 pi1 = { cx + rInner * cosf(a1), cy + rInner * sinf(a1) };
            Vector2 po0 = { cx + rOuter * cosf(a0), cy + rOuter * sinf(a0) };
            Vector2 po1 = { cx + rOuter * cosf(a1), cy + rOuter * sinf(a1) };

            /* Warna: ungu/violet di luar, hitam di dalam */
            unsigned char r_ch = (unsigned char)(150 * t * intensity * (i%2==0?1.0f:0.6f));
            unsigned char g_ch = (unsigned char)(82*t*t);
            unsigned char b_ch = (unsigned char)(220 * t * intensity + 30 * (1-t));
            unsigned char a_ch = (unsigned char)(200 * intensity);

            Color c = { r_ch, g_ch, b_ch, a_ch };

            DrawTriangle(pi0, po1, po0, c);
            DrawTriangle(pi0, pi1, po1, c);
        }
    }

    /* Inti hitam */
    DrawCircle((int)cx, (int)cy, (int)(radius * 0.28f), BLACK);

    /* Glow luar (beberapa lingkaran transparan) */
    for (int g = 0; g < 4; g++) {
        float gr  = radius + 4 + g * 8;
        unsigned char ga = (unsigned char)(100 - g * 22);
        DrawCircleLines((int)cx, (int)cy, (int)gr,
                        (Color){180, 50, 255, ga});
    }

    /* Kilat/petir kecil di sekitar portal */
    {
        float t2 = rotAngle * PI / 180.0f;
        for (int b = 0; b < 5; b++) {
            float ang = t2 * 0.7f + b * 1.256f;
            float r0  = radius * 0.9f;
            float r1  = radius * 1.15f;
            Vector2 bA = { cx + r0 * cosf(ang), cy + r0 * sinf(ang) };
            Vector2 bB = { cx + r1 * cosf(ang + 0.15f), cy + r1 * sinf(ang + 0.15f) };
            DrawLineEx(bA, bB, 1.5f, (Color){220, 180, 255, (unsigned char)(180*intensity)});
        }
    }
}

/* ═══════════════════════════════════════════════════════
 *  WARP TUNNEL (STATE_WARP) — efek layar penuh
 * ═══════════════════════════════════════════════════════ */
static void DrawWarpTunnel(float timer, float dt)
{
    (void)dt;

    /* Cincin-cincin mendekat (efek kedalaman) */
    int N = 18;
    for (int i = 0; i < N; i++) {
        float phase   = fmodf(timer * 2.8f + (float)i / N, 1.0f);
        float ringR   = 520.0f * phase;
        float alpha   = 255.0f * phase * (1.0f - phase * phase);

        unsigned char rv = (unsigned char)(130 + 120 * phase);
        unsigned char bv = (unsigned char)(255);
        DrawCircleLines(SCR_W/2, SCR_H/2, ringR,
                        (Color){rv, 0, bv, (unsigned char)alpha});
    }

    /* Garis kecepatan radial */
    for (int i = 0; i < 48; i++) {
        float ang   = (float)i * (PI * 2.0f / 48);
        float phase = fmodf(timer * 3.0f + (float)i * 0.08f, 1.0f);
        float r0    = 60.0f  + 260.0f * phase;
        float r1    = r0 + 55.0f + 40.0f * phase;

        Vector2 p0 = { SCR_W/2 + r0 * cosf(ang), SCR_H/2 + r0 * sinf(ang) };
        Vector2 p1 = { SCR_W/2 + r1 * cosf(ang), SCR_H/2 + r1 * sinf(ang) };

        unsigned char la = (unsigned char)(180 * (1.0f - phase));
        DrawLineEx(p0, p1, 1.8f, (Color){200, 120, 255, la});
    }

    /* Vignette tengah (gelap di pinggir, cerah di tengah) */
    DrawCircle(SCR_W/2, SCR_H/2, 70, (Color){10, 0, 20, 220});
    DrawCircleGradient(SCR_W/2, SCR_H/2, 72, BLACK, (Color){0,0,0,0});
}

/* ═══════════════════════════════════════════════════════
 *  PLANET
 * ═══════════════════════════════════════════════════════ */
static void DrawPlanet(float cx, float cy, float r, Color baseCol)
{
    DrawCircle((int)cx, (int)cy, (int)r, baseCol);

    /* Highlight sedikit (sisi kiri atas lebih terang) */
    Color hlCol = { (unsigned char)fminf(255, baseCol.r+40),
                    (unsigned char)fminf(255, baseCol.g+40),
                    (unsigned char)fminf(255, baseCol.b+40), 200 };
    DrawCircle((int)(cx - r*0.25f), (int)(cy - r*0.25f), (int)(r*0.55f), hlCol);

    /* Outline */
    DrawCircleLines((int)cx, (int)cy, (int)r, (Color){baseCol.r/2, baseCol.g/2, baseCol.b/2+30, 200});

    /* Atmosfer */
    for (int g = 1; g <= 3; g++) {
        DrawCircleLines((int)cx, (int)cy, (int)(r + g*4),
                        (Color){baseCol.r/3, baseCol.g/3, baseCol.b, (unsigned char)(80/g)});
    }

    /* Cincin planet (ellipse miring) */
    DrawEllipseLines((int)cx, (int)cy, (int)(r*1.9f), (int)(r*0.28f),
                     (Color){180, 190, 220, 160});
}
