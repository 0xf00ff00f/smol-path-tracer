// TODO: instead of defining workgroup size here use specialization constants
__kernel __attribute__((reqd_work_group_size(32, 1, 1))) void vector_add(__global const float *a,
                                                                         __global const float *b,
                                                                         __global float *c,
                                                                         const unsigned int count)
{
    unsigned int i = get_global_id(0);
    if (i < count) {
        c[i] = a[i] + b[i];
    }
}
