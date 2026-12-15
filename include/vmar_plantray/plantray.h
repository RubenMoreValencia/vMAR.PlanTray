#ifndef VMAR_PLANTRAY_PLANTRAY_H
#define VMAR_PLANTRAY_PLANTRAY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Experimental C23 API: caller-owned data, no allocation, no global state. */
typedef enum {
    VMAR_PLANTRAY_OK = 0,
    VMAR_PLANTRAY_ERR_ARGUMENT = 1,
    VMAR_PLANTRAY_ERR_DIMENSION = 2,
    VMAR_PLANTRAY_ERR_NONFINITE = 3,
    VMAR_PLANTRAY_ERR_TIME = 4,
    VMAR_PLANTRAY_ERR_WORKSPACE = 5,
    VMAR_PLANTRAY_ERR_OVERFLOW = 6,
    VMAR_PLANTRAY_ERR_INFEASIBLE = 7,
    VMAR_PLANTRAY_ERR_NUMERICAL = 8,
    VMAR_PLANTRAY_ERR_UNCERTAIN = 9
} vmar_plantray_status;

typedef enum {
    VMAR_PLANTRAY_VIOLATION_NONE = 0,
    VMAR_PLANTRAY_VIOLATION_POSITION = 1,
    VMAR_PLANTRAY_VIOLATION_VELOCITY = 2,
    VMAR_PLANTRAY_VIOLATION_ACCELERATION = 3,
    VMAR_PLANTRAY_VIOLATION_OBSTACLE = 4,
    VMAR_PLANTRAY_VIOLATION_UNCERTAIN = 5
} vmar_plantray_violation;

typedef struct {
    size_t n;
    const double *q0;
    const double *v0;
    const double *a0;
    const double *q1;
    const double *v1;
    const double *a1;
    double duration;
} vmar_plantray_quintic_boundary;

/* Optional componentwise constraints. NULL disables that constraint family.
 * q_lower and q_upper must be supplied together. Absolute limits are positive. */
typedef struct {
    const double *q_lower;
    const double *q_upper;
    const double *velocity_abs_max;
    const double *acceleration_abs_max;
} vmar_plantray_limits;

/* A closed axis-aligned forbidden box in the caller's n-dimensional planning
 * coordinates. This is a coordinate-space primitive, not a robot collision model. */
typedef struct {
    const double *lower;
    const double *upper;
} vmar_plantray_box;

typedef struct {
    vmar_plantray_violation first_violation;
    size_t sample_index;
    size_t coordinate_index;
    size_t obstacle_index;
    size_t samples_checked;
    size_t intervals_checked;
    size_t subdivisions;
    double violation_time;
    double max_abs_position;
    double max_abs_velocity;
    double max_abs_acceleration;
    double unresolved_time_start;
    double unresolved_time_end;
} vmar_plantray_report;

/* Return workspace requirement in doubles (4*n), with overflow detection. */
vmar_plantray_status vmar_plantray_workspace_required(size_t n,
                                                       size_t *doubles);

/* Continuous checker workspace requirement in doubles (6*n), with overflow
 * detection. */
vmar_plantray_status vmar_plantray_interval_workspace_required(
    size_t n, size_t *doubles);

/* Evaluate the unique quintic polynomial matching q, dq and ddq at both ends.
 * t is in [0, duration]. Four output vectors are required and must not overlap
 * inputs or one another. On API/numerical error, outputs remain unchanged. */
vmar_plantray_status vmar_plantray_quintic_evaluate(
    const vmar_plantray_quintic_boundary *boundary,
    double t,
    double *q,
    double *dq,
    double *ddq,
    double *jerk);

/* Check a fixed-duration quintic reference on an evenly spaced time grid that
 * includes both endpoints. Feasibility is sampled, not continuously certified.
 * workspace must provide at least 4*n doubles. A detected violation returns
 * ERR_INFEASIBLE and a populated report; API errors leave report unchanged. */
vmar_plantray_status vmar_plantray_quintic_check_sampled(
    const vmar_plantray_quintic_boundary *boundary,
    const vmar_plantray_limits *limits,
    const vmar_plantray_box *obstacles,
    size_t obstacle_count,
    size_t sample_count,
    double *workspace,
    size_t workspace_doubles,
    vmar_plantray_report *report);

/* Check the whole quintic over [0, duration] using outward-rounded Bernstein
 * enclosures for position, velocity and acceleration. Adaptive bisection is
 * controlled by max_depth and a total interval budget max_intervals. Returns:
 * OK only when all declared constraints and coordinate-space boxes are proven;
 * ERR_INFEASIBLE when an evaluated point violates a constraint; ERR_UNCERTAIN
 * when the bounds remain inconclusive at a resource limit. Boxes are not a
 * physical robot collision model. workspace must provide 6*n doubles. */
vmar_plantray_status vmar_plantray_quintic_check_interval(
    const vmar_plantray_quintic_boundary *boundary,
    const vmar_plantray_limits *limits,
    const vmar_plantray_box *obstacles,
    size_t obstacle_count,
    size_t max_depth,
    size_t max_intervals,
    double *workspace,
    size_t workspace_doubles,
    vmar_plantray_report *report);

const char *vmar_plantray_status_string(vmar_plantray_status status);

#ifdef __cplusplus
}
#endif

#endif
