#include "vmar_plantray/plantray.h"

#include <math.h>
#include <stdint.h>

static int finite_vector(const double *x, size_t n) {
    if (x == NULL) return 0;
    for (size_t i = 0; i < n; ++i) {
        if (!isfinite(x[i])) return 0;
    }
    return 1;
}

static vmar_plantray_status validate_boundary(
    const vmar_plantray_quintic_boundary *b) {
    if (b == NULL) return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (b->n == 0) return VMAR_PLANTRAY_ERR_DIMENSION;
    if (!isfinite(b->duration) || b->duration <= 0.0)
        return VMAR_PLANTRAY_ERR_TIME;
    if (!finite_vector(b->q0, b->n) || !finite_vector(b->v0, b->n) ||
        !finite_vector(b->a0, b->n) || !finite_vector(b->q1, b->n) ||
        !finite_vector(b->v1, b->n) || !finite_vector(b->a1, b->n))
        return VMAR_PLANTRAY_ERR_NONFINITE;
    return VMAR_PLANTRAY_OK;
}

static void coefficients(const vmar_plantray_quintic_boundary *b, size_t i,
                         double c[6]) {
    const double t = b->duration;
    const double t2 = t * t;
    const double c0 = b->q0[i];
    const double c1 = b->v0[i] * t;
    const double c2 = 0.5 * b->a0[i] * t2;
    const double a = b->q1[i] - (c0 + c1 + c2);
    const double v = b->v1[i] * t - (c1 + 2.0 * c2);
    const double acc = b->a1[i] * t2 - 2.0 * c2;
    c[0] = c0;
    c[1] = c1;
    c[2] = c2;
    c[3] = 10.0 * a - 4.0 * v + 0.5 * acc;
    c[4] = -15.0 * a + 7.0 * v - acc;
    c[5] = 6.0 * a - 3.0 * v + 0.5 * acc;
}

static void evaluate_one(const double c[6], double t, double duration,
                         double out[4]) {
    const double s = t / duration;
    const double s2 = s * s;
    const double s3 = s2 * s;
    const double s4 = s3 * s;
    const double s5 = s4 * s;
    const double d = duration;
    out[0] = c[0] + c[1] * s + c[2] * s2 + c[3] * s3 + c[4] * s4 + c[5] * s5;
    out[1] = (c[1] + 2.0 * c[2] * s + 3.0 * c[3] * s2 +
              4.0 * c[4] * s3 + 5.0 * c[5] * s4) / d;
    out[2] = (2.0 * c[2] + 6.0 * c[3] * s + 12.0 * c[4] * s2 +
              20.0 * c[5] * s3) / (d * d);
    out[3] = (6.0 * c[3] + 24.0 * c[4] * s + 60.0 * c[5] * s2) /
             (d * d * d);
}

typedef struct { double lo, hi; } interval;

static interval interval_point(double x) { return (interval){x, x}; }

static int interval_add(interval a, interval b, interval *out) {
    const double lo = nextafter(a.lo + b.lo, -INFINITY);
    const double hi = nextafter(a.hi + b.hi, INFINITY);
    if (!isfinite(lo) || !isfinite(hi)) return 0;
    *out = (interval){lo, hi};
    return 1;
}

static int interval_multiply(interval a, interval b, interval *out) {
    const double p[4] = {a.lo * b.lo, a.lo * b.hi,
                         a.hi * b.lo, a.hi * b.hi};
    double lo = p[0], hi = p[0];
    for (size_t i = 0; i < 4; ++i) {
        if (!isfinite(p[i])) return 0;
        if (p[i] < lo) lo = p[i];
        if (p[i] > hi) hi = p[i];
    }
    lo = nextafter(lo, -INFINITY);
    hi = nextafter(hi, INFINITY);
    if (!isfinite(lo) || !isfinite(hi)) return 0;
    *out = (interval){lo, hi};
    return 1;
}

static int interval_divide_positive(interval a, double divisor,
                                    interval *out) {
    const double lo = nextafter(a.lo / divisor, -INFINITY);
    const double hi = nextafter(a.hi / divisor, INFINITY);
    if (!isfinite(lo) || !isfinite(hi)) return 0;
    *out = (interval){lo, hi};
    return 1;
}

static double binomial(size_t n, size_t k) {
    if (k > n) return 0.0;
    if (k > n - k) k = n - k;
    double value = 1.0;
    for (size_t i = 1; i <= k; ++i)
        value = value * (double)(n - k + i) / (double)i;
    return value;
}

static int interval_powers(double x, size_t degree, interval powers[6]) {
    powers[0] = interval_point(1.0);
    const interval base = interval_point(x);
    for (size_t i = 1; i <= degree; ++i)
        if (!interval_multiply(powers[i - 1U], base, &powers[i])) return 0;
    return 1;
}

/* Enclose a power-basis polynomial on [s0,s1]. The affine transform to the
 * local power basis and its conversion to Bernstein coefficients use outward
 * rounded interval operations. The Bernstein convex-hull property then bounds
 * every value on the closed interval. */
static int polynomial_range(const interval coefficients_in[6], size_t degree,
                            double s0, double s1, double *range_lo,
                            double *range_hi) {
    interval s0_power[6], width_power[6];
    if (!interval_powers(s0, degree, s0_power)) return 0;
    const interval width = {
        nextafter(s1 - s0, -INFINITY), nextafter(s1 - s0, INFINITY)
    };
    if (!isfinite(width.lo) || width.lo <= 0.0 || !isfinite(width.hi)) return 0;
    width_power[0] = interval_point(1.0);
    for (size_t i = 1; i <= degree; ++i)
        if (!interval_multiply(width_power[i - 1U], width,
                               &width_power[i])) return 0;

    interval local[6];
    for (size_t k = 0; k <= degree; ++k) {
        interval sum = interval_point(0.0);
        for (size_t j = k; j <= degree; ++j) {
            interval term, scaled;
            if (!interval_multiply(coefficients_in[j],
                                   interval_point(binomial(j, k)), &scaled) ||
                !interval_multiply(scaled, s0_power[j - k], &term) ||
                !interval_add(sum, term, &sum)) return 0;
        }
        if (!interval_multiply(sum, width_power[k], &local[k])) return 0;
    }

    double lo = INFINITY, hi = -INFINITY;
    for (size_t i = 0; i <= degree; ++i) {
        interval bernstein = interval_point(0.0);
        for (size_t k = 0; k <= i; ++k) {
            interval ratio = interval_point(1.0);
            if (k != 0) {
                const double r = binomial(i, k) / binomial(degree, k);
                ratio = (interval){nextafter(r, -INFINITY),
                                   nextafter(r, INFINITY)};
            }
            interval term;
            if (!interval_multiply(local[k], ratio, &term) ||
                !interval_add(bernstein, term, &bernstein)) return 0;
        }
        if (bernstein.lo < lo) lo = bernstein.lo;
        if (bernstein.hi > hi) hi = bernstein.hi;
    }
    *range_lo = lo;
    *range_hi = hi;
    return 1;
}

static int quintic_ranges(const vmar_plantray_quintic_boundary *b, size_t i,
                          double s0, double s1, double *qlo, double *qhi,
                          double *vlo, double *vhi, double *alo, double *ahi) {
    double c[6];
    coefficients(b, i, c);
    interval qcoef[6], vcoef[6], acoef[6];
    for (size_t j = 0; j < 6; ++j) {
        if (!isfinite(c[j])) return -1;
        qcoef[j] = interval_point(c[j]);
        vcoef[j] = interval_point(0.0);
        acoef[j] = interval_point(0.0);
    }
    for (size_t j = 1; j <= 5; ++j) {
        interval scaled;
        if (!interval_multiply(qcoef[j], interval_point((double)j), &scaled) ||
            !interval_divide_positive(scaled, b->duration, &vcoef[j - 1U]))
            return 0;
    }
    for (size_t j = 2; j <= 5; ++j) {
        interval scaled;
        const double factor = (double)(j * (j - 1U));
        if (!interval_multiply(qcoef[j], interval_point(factor), &scaled) ||
            !interval_divide_positive(scaled, b->duration, &scaled) ||
            !interval_divide_positive(scaled, b->duration, &acoef[j - 2U]))
            return 0;
    }
    if (!polynomial_range(qcoef, 5, s0, s1, qlo, qhi) ||
        !polynomial_range(vcoef, 4, s0, s1, vlo, vhi) ||
        !polynomial_range(acoef, 3, s0, s1, alo, ahi)) return 0;
    return 1;
}

vmar_plantray_status vmar_plantray_workspace_required(size_t n,
                                                       size_t *doubles) {
    if (doubles == NULL) return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (n == 0) return VMAR_PLANTRAY_ERR_DIMENSION;
    if (n > SIZE_MAX / 4U) return VMAR_PLANTRAY_ERR_OVERFLOW;
    *doubles = 4U * n;
    return VMAR_PLANTRAY_OK;
}

vmar_plantray_status vmar_plantray_interval_workspace_required(
    size_t n, size_t *doubles) {
    if (doubles == NULL) return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (n == 0) return VMAR_PLANTRAY_ERR_DIMENSION;
    if (n > SIZE_MAX / 6U) return VMAR_PLANTRAY_ERR_OVERFLOW;
    *doubles = 6U * n;
    return VMAR_PLANTRAY_OK;
}

vmar_plantray_status vmar_plantray_quintic_evaluate(
    const vmar_plantray_quintic_boundary *boundary, double t,
    double *q, double *dq, double *ddq, double *jerk) {
    vmar_plantray_status status = validate_boundary(boundary);
    if (status != VMAR_PLANTRAY_OK) return status;
    if (q == NULL || dq == NULL || ddq == NULL || jerk == NULL)
        return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (!isfinite(t)) return VMAR_PLANTRAY_ERR_NONFINITE;
    if (t < 0.0 || t > boundary->duration) return VMAR_PLANTRAY_ERR_TIME;

    for (size_t i = 0; i < boundary->n; ++i) {
        double c[6], value[4];
        coefficients(boundary, i, c);
        evaluate_one(c, t, boundary->duration, value);
        for (size_t j = 0; j < 6; ++j)
            if (!isfinite(c[j])) return VMAR_PLANTRAY_ERR_NUMERICAL;
        for (size_t j = 0; j < 4; ++j)
            if (!isfinite(value[j])) return VMAR_PLANTRAY_ERR_NUMERICAL;
    }
    for (size_t i = 0; i < boundary->n; ++i) {
        double c[6], value[4];
        coefficients(boundary, i, c);
        evaluate_one(c, t, boundary->duration, value);
        q[i] = value[0];
        dq[i] = value[1];
        ddq[i] = value[2];
        jerk[i] = value[3];
    }
    return VMAR_PLANTRAY_OK;
}

static vmar_plantray_status validate_limits(const vmar_plantray_limits *limits,
                                             size_t n) {
    if (limits == NULL) return VMAR_PLANTRAY_OK;
    if ((limits->q_lower == NULL) != (limits->q_upper == NULL))
        return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (limits->q_lower != NULL &&
        (!finite_vector(limits->q_lower, n) || !finite_vector(limits->q_upper, n)))
        return VMAR_PLANTRAY_ERR_NONFINITE;
    if (limits->velocity_abs_max != NULL &&
        !finite_vector(limits->velocity_abs_max, n))
        return VMAR_PLANTRAY_ERR_NONFINITE;
    if (limits->acceleration_abs_max != NULL &&
        !finite_vector(limits->acceleration_abs_max, n))
        return VMAR_PLANTRAY_ERR_NONFINITE;
    for (size_t i = 0; i < n; ++i) {
        if (limits->q_lower != NULL && limits->q_lower[i] > limits->q_upper[i])
            return VMAR_PLANTRAY_ERR_ARGUMENT;
        if (limits->velocity_abs_max != NULL && limits->velocity_abs_max[i] <= 0.0)
            return VMAR_PLANTRAY_ERR_ARGUMENT;
        if (limits->acceleration_abs_max != NULL && limits->acceleration_abs_max[i] <= 0.0)
            return VMAR_PLANTRAY_ERR_ARGUMENT;
    }
    return VMAR_PLANTRAY_OK;
}

static vmar_plantray_status validate_obstacles(const vmar_plantray_box *boxes,
                                                size_t count, size_t n) {
    if (count > 0 && boxes == NULL) return VMAR_PLANTRAY_ERR_ARGUMENT;
    for (size_t b = 0; b < count; ++b) {
        if (!finite_vector(boxes[b].lower, n) || !finite_vector(boxes[b].upper, n))
            return VMAR_PLANTRAY_ERR_NONFINITE;
        for (size_t i = 0; i < n; ++i)
            if (boxes[b].lower[i] > boxes[b].upper[i])
                return VMAR_PLANTRAY_ERR_ARGUMENT;
    }
    return VMAR_PLANTRAY_OK;
}

typedef struct {
    const vmar_plantray_quintic_boundary *boundary;
    const vmar_plantray_limits *limits;
    const vmar_plantray_box *obstacles;
    size_t obstacle_count;
    size_t max_depth;
    size_t max_intervals;
    double *workspace;
    vmar_plantray_report *report;
} interval_check_context;

static void set_interval_event(vmar_plantray_report *r,
                               vmar_plantray_violation kind, size_t coordinate,
                               size_t obstacle, double time) {
    if (r->first_violation != VMAR_PLANTRAY_VIOLATION_NONE) return;
    r->first_violation = kind;
    r->coordinate_index = coordinate;
    r->obstacle_index = obstacle;
    r->violation_time = time;
}

static int point_violation(interval_check_context *ctx, double s,
                           size_t *coordinate, size_t *obstacle,
                           vmar_plantray_violation *kind) {
    const vmar_plantray_quintic_boundary *b = ctx->boundary;
    const double time = s * b->duration;
    for (size_t i = 0; i < b->n; ++i) {
        double c[6], value[4];
        coefficients(b, i, c);
        for (size_t j = 0; j < 6; ++j)
            if (!isfinite(c[j])) return -1;
        evaluate_one(c, time, b->duration, value);
        for (size_t j = 0; j < 4; ++j)
            if (!isfinite(value[j])) return -1;
        if (ctx->limits != NULL) {
            if (ctx->limits->q_lower != NULL &&
                (value[0] < ctx->limits->q_lower[i] ||
                 value[0] > ctx->limits->q_upper[i])) {
                *coordinate = i;
                *kind = VMAR_PLANTRAY_VIOLATION_POSITION;
                return 1;
            }
            if (ctx->limits->velocity_abs_max != NULL &&
                fabs(value[1]) > ctx->limits->velocity_abs_max[i]) {
                *coordinate = i;
                *kind = VMAR_PLANTRAY_VIOLATION_VELOCITY;
                return 1;
            }
            if (ctx->limits->acceleration_abs_max != NULL &&
                fabs(value[2]) > ctx->limits->acceleration_abs_max[i]) {
                *coordinate = i;
                *kind = VMAR_PLANTRAY_VIOLATION_ACCELERATION;
                return 1;
            }
        }
    }
    for (size_t bidx = 0; bidx < ctx->obstacle_count; ++bidx) {
        int inside = 1;
        for (size_t i = 0; i < b->n; ++i) {
            double c[6], value[4];
            coefficients(b, i, c);
            evaluate_one(c, time, b->duration, value);
            if (!isfinite(value[0])) return -1;
            if (value[0] < ctx->obstacles[bidx].lower[i] ||
                value[0] > ctx->obstacles[bidx].upper[i]) {
                inside = 0;
                break;
            }
        }
        if (inside) {
            *coordinate = 0;
            *obstacle = bidx;
            *kind = VMAR_PLANTRAY_VIOLATION_OBSTACLE;
            return 1;
        }
    }
    return 0;
}

static double max_abs(double lo, double hi) {
    const double a = fabs(lo), b = fabs(hi);
    return a > b ? a : b;
}

static vmar_plantray_status check_interval_node(interval_check_context *ctx,
                                                double s0, double s1,
                                                size_t depth) {
    vmar_plantray_report *report = ctx->report;
    const vmar_plantray_quintic_boundary *b = ctx->boundary;
    if (report->intervals_checked >= ctx->max_intervals) {
        report->first_violation = VMAR_PLANTRAY_VIOLATION_UNCERTAIN;
        report->unresolved_time_start = s0 * b->duration;
        report->unresolved_time_end = s1 * b->duration;
        return VMAR_PLANTRAY_ERR_UNCERTAIN;
    }
    report->intervals_checked += 1U;

    const size_t n = b->n;
    double *qlo = ctx->workspace;
    double *qhi = qlo + n;
    double *vlo = qhi + n;
    double *vhi = vlo + n;
    double *alo = vhi + n;
    double *ahi = alo + n;
    int ranges_ok = 1;
    for (size_t i = 0; i < n; ++i) {
        const int result = quintic_ranges(b, i, s0, s1,
                                          &qlo[i], &qhi[i], &vlo[i], &vhi[i],
                                          &alo[i], &ahi[i]);
        if (result < 0) return VMAR_PLANTRAY_ERR_NUMERICAL;
        if (result == 0) ranges_ok = 0;
        if (result == 0) break;
    }
    if (!ranges_ok) {
        report->first_violation = VMAR_PLANTRAY_VIOLATION_UNCERTAIN;
        report->unresolved_time_start = s0 * b->duration;
        report->unresolved_time_end = s1 * b->duration;
        return VMAR_PLANTRAY_ERR_UNCERTAIN;
    }

    int proven = 1;
    for (size_t i = 0; i < n; ++i) {
        if (ctx->limits != NULL) {
            if (ctx->limits->q_lower != NULL &&
                (qlo[i] < ctx->limits->q_lower[i] ||
                 qhi[i] > ctx->limits->q_upper[i])) proven = 0;
            if (ctx->limits->velocity_abs_max != NULL &&
                (vlo[i] < -ctx->limits->velocity_abs_max[i] ||
                 vhi[i] > ctx->limits->velocity_abs_max[i])) proven = 0;
            if (ctx->limits->acceleration_abs_max != NULL &&
                (alo[i] < -ctx->limits->acceleration_abs_max[i] ||
                 ahi[i] > ctx->limits->acceleration_abs_max[i])) proven = 0;
        }
    }

    for (size_t obstacle = 0; obstacle < ctx->obstacle_count; ++obstacle) {
        int separated = 0;
        for (size_t i = 0; i < n; ++i) {
            if (qhi[i] < ctx->obstacles[obstacle].lower[i] ||
                qlo[i] > ctx->obstacles[obstacle].upper[i]) {
                separated = 1;
                break;
            }
        }
        if (!separated) proven = 0;
    }
    if (proven) {
        for (size_t i = 0; i < n; ++i) {
            const double mq = max_abs(qlo[i], qhi[i]);
            const double mv = max_abs(vlo[i], vhi[i]);
            const double ma = max_abs(alo[i], ahi[i]);
            if (mq > report->max_abs_position) report->max_abs_position = mq;
            if (mv > report->max_abs_velocity) report->max_abs_velocity = mv;
            if (ma > report->max_abs_acceleration) report->max_abs_acceleration = ma;
        }
        return VMAR_PLANTRAY_OK;
    }

    const double midpoint = s0 + (s1 - s0) * 0.5;
    size_t coordinate = 0, obstacle = 0;
    vmar_plantray_violation kind = VMAR_PLANTRAY_VIOLATION_NONE;
    const int violation = point_violation(ctx, midpoint, &coordinate,
                                          &obstacle, &kind);
    if (violation < 0) return VMAR_PLANTRAY_ERR_NUMERICAL;
    if (violation > 0) {
        set_interval_event(report, kind, coordinate, obstacle,
                           midpoint * b->duration);
        return VMAR_PLANTRAY_ERR_INFEASIBLE;
    }

    if (depth >= ctx->max_depth || midpoint <= s0 || midpoint >= s1) {
        report->first_violation = VMAR_PLANTRAY_VIOLATION_UNCERTAIN;
        report->unresolved_time_start = s0 * b->duration;
        report->unresolved_time_end = s1 * b->duration;
        return VMAR_PLANTRAY_ERR_UNCERTAIN;
    }
    report->subdivisions += 1U;
    vmar_plantray_status status = check_interval_node(ctx, s0, midpoint,
                                                      depth + 1U);
    if (status != VMAR_PLANTRAY_OK) return status;
    return check_interval_node(ctx, midpoint, s1, depth + 1U);
}

vmar_plantray_status vmar_plantray_quintic_check_interval(
    const vmar_plantray_quintic_boundary *boundary,
    const vmar_plantray_limits *limits,
    const vmar_plantray_box *obstacles, size_t obstacle_count,
    size_t max_depth, size_t max_intervals,
    double *workspace, size_t workspace_doubles,
    vmar_plantray_report *report) {
    vmar_plantray_status status = validate_boundary(boundary);
    if (status != VMAR_PLANTRAY_OK) return status;
    if (report == NULL) return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (max_depth == 0 || max_depth > 52 || max_intervals == 0)
        return VMAR_PLANTRAY_ERR_ARGUMENT;
    size_t required = 0;
    status = vmar_plantray_interval_workspace_required(boundary->n, &required);
    if (status != VMAR_PLANTRAY_OK) return status;
    if (workspace == NULL || workspace_doubles < required)
        return VMAR_PLANTRAY_ERR_WORKSPACE;
    status = validate_limits(limits, boundary->n);
    if (status != VMAR_PLANTRAY_OK) return status;
    status = validate_obstacles(obstacles, obstacle_count, boundary->n);
    if (status != VMAR_PLANTRAY_OK) return status;

    vmar_plantray_report local = {
        .first_violation = VMAR_PLANTRAY_VIOLATION_NONE,
        .sample_index = 0,
        .coordinate_index = 0,
        .obstacle_index = 0,
        .samples_checked = 0,
        .intervals_checked = 0,
        .subdivisions = 0,
        .violation_time = 0.0,
        .max_abs_position = 0.0,
        .max_abs_velocity = 0.0,
        .max_abs_acceleration = 0.0,
        .unresolved_time_start = 0.0,
        .unresolved_time_end = 0.0
    };
    interval_check_context context = {
        .boundary = boundary,
        .limits = limits,
        .obstacles = obstacles,
        .obstacle_count = obstacle_count,
        .max_depth = max_depth,
        .max_intervals = max_intervals,
        .workspace = workspace,
        .report = &local
    };
    status = check_interval_node(&context, 0.0, 1.0, 0);
    *report = local;
    return status;
}

static void set_first_violation(vmar_plantray_report *r,
                                vmar_plantray_violation kind, size_t sample,
                                size_t coordinate, size_t obstacle,
                                double time) {
    if (r->first_violation != VMAR_PLANTRAY_VIOLATION_NONE) return;
    r->first_violation = kind;
    r->sample_index = sample;
    r->coordinate_index = coordinate;
    r->obstacle_index = obstacle;
    r->violation_time = time;
}

vmar_plantray_status vmar_plantray_quintic_check_sampled(
    const vmar_plantray_quintic_boundary *boundary,
    const vmar_plantray_limits *limits,
    const vmar_plantray_box *obstacles, size_t obstacle_count,
    size_t sample_count, double *workspace, size_t workspace_doubles,
    vmar_plantray_report *report) {
    vmar_plantray_status status = validate_boundary(boundary);
    if (status != VMAR_PLANTRAY_OK) return status;
    if (report == NULL) return VMAR_PLANTRAY_ERR_ARGUMENT;
    if (sample_count < 2) return VMAR_PLANTRAY_ERR_DIMENSION;
    size_t required = 0;
    status = vmar_plantray_workspace_required(boundary->n, &required);
    if (status != VMAR_PLANTRAY_OK) return status;
    if (workspace == NULL || workspace_doubles < required)
        return VMAR_PLANTRAY_ERR_WORKSPACE;
    status = validate_limits(limits, boundary->n);
    if (status != VMAR_PLANTRAY_OK) return status;
    status = validate_obstacles(obstacles, obstacle_count, boundary->n);
    if (status != VMAR_PLANTRAY_OK) return status;

    vmar_plantray_report local = {
        .first_violation = VMAR_PLANTRAY_VIOLATION_NONE,
        .sample_index = 0,
        .coordinate_index = 0,
        .obstacle_index = 0,
        .samples_checked = 0,
        .intervals_checked = 0,
        .subdivisions = 0,
        .violation_time = 0.0,
        .max_abs_position = 0.0,
        .max_abs_velocity = 0.0,
        .max_abs_acceleration = 0.0,
        .unresolved_time_start = 0.0,
        .unresolved_time_end = 0.0
    };
    double *q = workspace;
    double *dq = workspace + boundary->n;
    double *ddq = workspace + 2U * boundary->n;
    double *jerk = workspace + 3U * boundary->n;

    for (size_t k = 0; k < sample_count; ++k) {
        const double fraction = (double)k / (double)(sample_count - 1U);
        const double t = fraction * boundary->duration;
        status = vmar_plantray_quintic_evaluate(boundary, t, q, dq, ddq, jerk);
        if (status != VMAR_PLANTRAY_OK) return status;
        local.samples_checked += 1U;
        for (size_t i = 0; i < boundary->n; ++i) {
            const double aq = fabs(q[i]);
            const double av = fabs(dq[i]);
            const double aa = fabs(ddq[i]);
            if (aq > local.max_abs_position) local.max_abs_position = aq;
            if (av > local.max_abs_velocity) local.max_abs_velocity = av;
            if (aa > local.max_abs_acceleration) local.max_abs_acceleration = aa;
            if (limits != NULL && limits->q_lower != NULL &&
                (q[i] < limits->q_lower[i] || q[i] > limits->q_upper[i]))
                set_first_violation(&local, VMAR_PLANTRAY_VIOLATION_POSITION,
                                    k, i, 0, t);
            if (limits != NULL && limits->velocity_abs_max != NULL &&
                av > limits->velocity_abs_max[i])
                set_first_violation(&local, VMAR_PLANTRAY_VIOLATION_VELOCITY,
                                    k, i, 0, t);
            if (limits != NULL && limits->acceleration_abs_max != NULL &&
                aa > limits->acceleration_abs_max[i])
                set_first_violation(&local, VMAR_PLANTRAY_VIOLATION_ACCELERATION,
                                    k, i, 0, t);
        }
        for (size_t b = 0; b < obstacle_count; ++b) {
            int inside = 1;
            size_t coordinate = 0;
            for (size_t i = 0; i < boundary->n; ++i) {
                if (q[i] < obstacles[b].lower[i] || q[i] > obstacles[b].upper[i]) {
                    inside = 0;
                    break;
                }
                coordinate = i;
            }
            if (inside)
                set_first_violation(&local, VMAR_PLANTRAY_VIOLATION_OBSTACLE,
                                    k, coordinate, b, t);
        }
    }
    *report = local;
    return local.first_violation == VMAR_PLANTRAY_VIOLATION_NONE
        ? VMAR_PLANTRAY_OK : VMAR_PLANTRAY_ERR_INFEASIBLE;
}

const char *vmar_plantray_status_string(vmar_plantray_status status) {
    switch (status) {
    case VMAR_PLANTRAY_OK: return "ok";
    case VMAR_PLANTRAY_ERR_ARGUMENT: return "invalid argument";
    case VMAR_PLANTRAY_ERR_DIMENSION: return "invalid dimension";
    case VMAR_PLANTRAY_ERR_NONFINITE: return "non-finite input";
    case VMAR_PLANTRAY_ERR_TIME: return "invalid time";
    case VMAR_PLANTRAY_ERR_WORKSPACE: return "insufficient workspace";
    case VMAR_PLANTRAY_ERR_OVERFLOW: return "size overflow";
    case VMAR_PLANTRAY_ERR_INFEASIBLE: return "constraint violation found";
    case VMAR_PLANTRAY_ERR_NUMERICAL: return "non-finite numerical result";
    case VMAR_PLANTRAY_ERR_UNCERTAIN: return "feasibility could not be certified";
    default: return "unknown status";
    }
}
