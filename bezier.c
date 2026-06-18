#include <math.h>
#include <stdio.h>

#define IMAGE_HEIGHT 1080
#define IMAGE_WIDTH  1920

struct point_f {
    float x_;
    float y_;
};

struct color {
    float r_, g_, b_;
};

/* Кубическая кривая Безье: 4 контрольные точки + цвет */
struct cube_bezier_curve {
    struct color  curve_color_;
    struct point_f point_[4];
};

struct point_f get_bezier_point(float t, const struct cube_bezier_curve *curve);
struct color   get_color(const struct point_f *point,
                         const struct point_f  bezier_curve_points[],
                         const struct color   *bezier_curve_color,
                         int segments);

int main()
{
    int SEGMENTS = 200;
    struct point_f bezier_curve_point_segments[200];

    /*
     * Уникальная S-образная кривая Безье.
     * Контрольные точки подобраны так, чтобы кривая делала
     * плавный S-изгиб через всё изображение снизу-слева
     * наверх-вправо, с двумя промежуточными «рычагами».
     *
     * Цвет кривой: насыщенный фиолетово-синий (0.18, 0.12, 0.82).
     * Фон:         мягкий тёмно-синий (0.05, 0.07, 0.20).
     * sigma = 0.08 — узкая, чёткая светящаяся полоса.
     */
    struct cube_bezier_curve curve = {
        {0.18f, 0.12f, 0.82f},           /* цвет кривой */
        {
            {0.05f, 0.90f},              /* P0 — старт: левый низ */
            {0.85f, 0.75f},              /* P1 — правый нижний рычаг */
            {0.15f, 0.25f},              /* P2 — левый верхний рычаг */
            {0.95f, 0.10f}               /* P3 — финиш: правый верх */
        }
    };

    /* Предварительно вычисляем точки кривой */
    for (int i = 0; i < SEGMENTS; ++i) {
        float t = (float)i / (SEGMENTS - 1);
        bezier_curve_point_segments[i] = get_bezier_point(t, &curve);
    }

    printf("P3\n%d %d\n255\n", IMAGE_WIDTH, IMAGE_HEIGHT);
    for (int j = 0; j < IMAGE_HEIGHT; ++j) {
        for (int i = 0; i < IMAGE_WIDTH; ++i) {
            struct point_f point = {
                (float)i / IMAGE_WIDTH,
                (float)j / IMAGE_HEIGHT
            };
            struct color pixel_color = get_color(
                &point,
                bezier_curve_point_segments,
                &curve.curve_color_,
                SEGMENTS
            );

            int ri = (int)(pixel_color.r_ * 255.999f);
            int gi = (int)(pixel_color.g_ * 255.999f);
            int bi = (int)(pixel_color.b_ * 255.999f);
            printf("%d %d %d\n", ri, gi, bi);
        }
    }
    return 0;
}

/* Формула кубической кривой Безье */
struct point_f get_bezier_point(float t, const struct cube_bezier_curve *curve)
{
    float a  = 1.0f - t;
    float a2 = a * a;
    float a3 = a2 * a;
    float t2 = t * t;
    float t3 = t2 * t;

    struct point_f point;
    point.x_ = a3 * curve->point_[0].x_
              + 3.0f * a2 * t  * curve->point_[1].x_
              + 3.0f * a  * t2 * curve->point_[2].x_
              +        t3      * curve->point_[3].x_;
    point.y_ = a3 * curve->point_[0].y_
              + 3.0f * a2 * t  * curve->point_[1].y_
              + 3.0f * a  * t2 * curve->point_[2].y_
              +        t3      * curve->point_[3].y_;
    return point;
}

float distance(const struct point_f *u, const struct point_f *v)
{
    float dx = u->x_ - v->x_;
    float dy = u->y_ - v->y_;
    return sqrtf(dx * dx + dy * dy);
}

struct color get_color(const struct point_f *point,
                       const struct point_f  bezier_curve_points[],
                       const struct color   *bezier_curve_color,
                       int segments)
{
    /* Находим минимальное расстояние до кривой */
    float dist = 2.0f;
    for (int i = 0; i < segments; ++i) {
        float d = distance(point, &bezier_curve_points[i]);
        if (d < dist) dist = d;
    }

    /* Тёмно-синий фон */
    struct color background = {0.05f, 0.07f, 0.20f};

    /* Узкая светящаяся полоса */
    float sigma  = 0.08f;
    float weight = expf(-dist * dist / (2.0f * sigma * sigma));

    /* Дополнительное свечение вокруг кривой */
    float glow_sigma  = 0.20f;
    float glow_weight = 0.35f * expf(-dist * dist / (2.0f * glow_sigma * glow_sigma));

    struct color pixel_color = {
        background.r_ * (1.0f - weight - glow_weight)
            + bezier_curve_color->r_ * weight
            + 0.40f * glow_weight,
        background.g_ * (1.0f - weight - glow_weight)
            + bezier_curve_color->g_ * weight
            + 0.35f * glow_weight,
        background.b_ * (1.0f - weight - glow_weight)
            + bezier_curve_color->b_ * weight
            + 0.90f * glow_weight
    };

    /* Ограничиваем значения [0, 1] */
    if (pixel_color.r_ > 1.0f) pixel_color.r_ = 1.0f;
    if (pixel_color.g_ > 1.0f) pixel_color.g_ = 1.0f;
    if (pixel_color.b_ > 1.0f) pixel_color.b_ = 1.0f;

    return pixel_color;
}
