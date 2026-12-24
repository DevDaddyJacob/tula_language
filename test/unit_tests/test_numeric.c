#include "unity.h"
#include "unity_memory.h"
#include "common/numeric.h"

void setUp(void)
{
    UnityMalloc_StartTest();
}

void tearDown(void)
{
	UnityMalloc_EndTest();
}


/* -------------------------------------------------------------------------
 * str_to_int8
 * ------------------------------------------------------------------------- */

void test_str_to_int8_valid_positive(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int8("100", &out));
    TEST_ASSERT_EQUAL_INT8(100, out);
}

void test_str_to_int8_valid_negative(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int8("-100", &out));
    TEST_ASSERT_EQUAL_INT8(-100, out);
}

void test_str_to_int8_boundary_max(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int8("127", &out));
    TEST_ASSERT_EQUAL_INT8(INT8_MAX, out);
}

void test_str_to_int8_boundary_min(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int8("-128", &out));
    TEST_ASSERT_EQUAL_INT8(INT8_MIN, out);
}

void test_str_to_int8_exceeds_max(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_EXCEEDS_MAX, str_to_int8("128", &out));
}

void test_str_to_int8_exceeds_min(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_EXCEEDS_MIN, str_to_int8("-129", &out));
}

void test_str_to_int8_exceeds_range(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_RANGE,
        str_to_int8("99999999999999999999", &out)
    );
}

void test_str_to_int8_invalid_non_numeric(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_int8("abc", &out));
}

void test_str_to_int8_invalid_empty(void) {
    int8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_int8("", &out));
}


/* -------------------------------------------------------------------------
 * str_to_uint8
 * ------------------------------------------------------------------------- */

void test_str_to_uint8_valid(void) {
    uint8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint8("200", &out));
    TEST_ASSERT_EQUAL_UINT8(200, out);
}

void test_str_to_uint8_boundary_zero(void) {
    uint8_t out = 1;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint8("0", &out));
    TEST_ASSERT_EQUAL_UINT8(0, out);
}

void test_str_to_uint8_boundary_max(void) {
    uint8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint8("255", &out));
    TEST_ASSERT_EQUAL_UINT8(UINT8_MAX, out);
}

void test_str_to_uint8_exceeds_max(void) {
    uint8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_EXCEEDS_MAX, str_to_uint8("256", &out));
}

void test_str_to_uint8_exceeds_range(void) {
    uint8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_RANGE,
        str_to_uint8("99999999999999999999", &out)
    );
}

void test_str_to_uint8_invalid_non_numeric(void) {
    uint8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_uint8("xyz", &out));
}

void test_str_to_uint8_invalid_empty(void) {
    uint8_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_uint8("", &out));
}


/* -------------------------------------------------------------------------
 * str_to_int16
 * ------------------------------------------------------------------------- */

void test_str_to_int16_valid(void) {
    int16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int16("30000", &out));
    TEST_ASSERT_EQUAL_INT16(30000, out);
}

void test_str_to_int16_boundary_max(void) {
    int16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int16("32767", &out));
    TEST_ASSERT_EQUAL_INT16(INT16_MAX, out);
}

void test_str_to_int16_boundary_min(void) {
    int16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int16("-32768", &out));
    TEST_ASSERT_EQUAL_INT16(INT16_MIN, out);
}

void test_str_to_int16_exceeds_max(void) {
    int16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_EXCEEDS_MAX, str_to_int16("32768", &out));
}

void test_str_to_int16_exceeds_min(void) {
    int16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_EXCEEDS_MIN, str_to_int16("-32769", &out));
}

void test_str_to_int16_invalid_non_numeric(void) {
    int16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_int16("nope", &out));
}


/* -------------------------------------------------------------------------
 * str_to_uint16
 * ------------------------------------------------------------------------- */

void test_str_to_uint16_valid(void) {
    uint16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint16("60000", &out));
    TEST_ASSERT_EQUAL_UINT16(60000, out);
}

void test_str_to_uint16_boundary_max(void) {
    uint16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint16("65535", &out));
    TEST_ASSERT_EQUAL_UINT16(UINT16_MAX, out);
}

void test_str_to_uint16_exceeds_max(void) {
    uint16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_EXCEEDS_MAX, str_to_uint16("65536", &out));
}

void test_str_to_uint16_invalid_non_numeric(void) {
    uint16_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_uint16("nope", &out));
}


/* -------------------------------------------------------------------------
 * str_to_int32
 * ------------------------------------------------------------------------- */

void test_str_to_int32_valid(void) {
    int32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int32("2000000000", &out));
    TEST_ASSERT_EQUAL_INT32(2000000000, out);
}

void test_str_to_int32_boundary_max(void) {
    int32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int32("2147483647", &out));
    TEST_ASSERT_EQUAL_INT32(INT32_MAX, out);
}

void test_str_to_int32_boundary_min(void) {
    int32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_int32("-2147483648", &out));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, out);
}

void test_str_to_int32_exceeds_max(void) {
    int32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_MAX,
        str_to_int32("2147483648", &out)
    );
}

void test_str_to_int32_exceeds_min(void) {
    int32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_MIN,
        str_to_int32("-2147483649", &out)
    );
}

void test_str_to_int32_invalid_non_numeric(void) {
    int32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_int32("nope", &out));
}


/* -------------------------------------------------------------------------
 * str_to_uint32
 * ------------------------------------------------------------------------- */

void test_str_to_uint32_valid(void) {
    uint32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint32("4000000000", &out));
    TEST_ASSERT_EQUAL_UINT32(4000000000u, out);
}

void test_str_to_uint32_boundary_max(void) {
    uint32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_uint32("4294967295", &out));
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, out);
}

void test_str_to_uint32_exceeds_max(void) {
    uint32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_MAX,
        str_to_uint32("4294967296", &out)
    );
}

void test_str_to_uint32_invalid_non_numeric(void) {
    uint32_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_uint32("nope", &out));
}


/* -------------------------------------------------------------------------
 * str_to_int64
 * ------------------------------------------------------------------------- */

void test_str_to_int64_valid(void) {
    int64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_OK,
        str_to_int64("9000000000000000000", &out)
    );
    TEST_ASSERT_EQUAL_INT64(9000000000000000000LL, out);
}

void test_str_to_int64_boundary_max(void) {
    int64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_OK,
        str_to_int64("9223372036854775807", &out)
    );
    TEST_ASSERT_EQUAL_INT64(INT64_MAX, out);
}

void test_str_to_int64_boundary_min(void) {
    int64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_OK,
        str_to_int64("-9223372036854775808", &out)
    );
    TEST_ASSERT_EQUAL_INT64(INT64_MIN, out);
}

void test_str_to_int64_exceeds_range(void) {
    int64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_RANGE,
        str_to_int64("99999999999999999999999999", &out)
    );
}

void test_str_to_int64_invalid_non_numeric(void) {
    int64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_int64("nope", &out));
}


/* -------------------------------------------------------------------------
 * str_to_uint64
 * ------------------------------------------------------------------------- */

void test_str_to_uint64_valid(void) {
    uint64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_OK,
        str_to_uint64("18000000000000000000", &out)
    );
    TEST_ASSERT_EQUAL_UINT64(18000000000000000000ULL, out);
}

void test_str_to_uint64_boundary_max(void) {
    uint64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_OK,
        str_to_uint64("18446744073709551615", &out)
    );
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, out);
}

void test_str_to_uint64_exceeds_range(void) {
    uint64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_RANGE,
        str_to_uint64("999999999999999999999999999", &out)
    );
}

void test_str_to_uint64_invalid_non_numeric(void) {
    uint64_t out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_uint64("nope", &out));
}


/* -------------------------------------------------------------------------
 * str_to_float
 * ------------------------------------------------------------------------- */

void test_str_to_float_valid_positive(void) {
    float out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_float("3.14", &out));
    TEST_ASSERT_EQUAL_FLOAT(3.14f, out);
}

void test_str_to_float_valid_negative(void) {
    float out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_float("-3.14", &out));
    TEST_ASSERT_EQUAL_FLOAT(-3.14f, out);
}

void test_str_to_float_valid_whole_number(void) {
    float out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_float("100", &out));
    TEST_ASSERT_EQUAL_FLOAT(100.0f, out);
}

void test_str_to_float_exceeds_range(void) {
    float out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_RANGE,
        str_to_float("1e999", &out)
    );
}

void test_str_to_float_invalid_non_numeric(void) {
    float out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_float("nope", &out));
}

void test_str_to_float_invalid_empty(void) {
    float out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_float("", &out));
}


/* -------------------------------------------------------------------------
 * str_to_double
 * ------------------------------------------------------------------------- */

void test_str_to_double_valid_positive(void) {
    double out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_double("3.14159", &out));
    TEST_ASSERT_EQUAL_DOUBLE(3.14159, out);
}

void test_str_to_double_valid_negative(void) {
    double out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_double("-3.14159", &out));
    TEST_ASSERT_EQUAL_DOUBLE(-3.14159, out);
}

void test_str_to_double_valid_whole_number(void) {
    double out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_OK, str_to_double("100", &out));
    TEST_ASSERT_EQUAL_DOUBLE(100.0, out);
}

void test_str_to_double_exceeds_range(void) {
    double out = 0;
    TEST_ASSERT_EQUAL_UINT8(
        NUM_CONV_EXCEEDS_RANGE,
        str_to_double("1e999", &out)
    );
}

void test_str_to_double_invalid_non_numeric(void) {
    double out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_double("nope", &out));
}

void test_str_to_double_invalid_empty(void) {
    double out = 0;
    TEST_ASSERT_EQUAL_UINT8(NUM_CONV_INVALID, str_to_double("", &out));
}


/* -------------------------------------------------------------------------
 * main
 * ------------------------------------------------------------------------- */

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_str_to_int8_valid_positive);
    RUN_TEST(test_str_to_int8_valid_negative);
    RUN_TEST(test_str_to_int8_boundary_max);
    RUN_TEST(test_str_to_int8_boundary_min);
    RUN_TEST(test_str_to_int8_exceeds_max);
    RUN_TEST(test_str_to_int8_exceeds_min);
    RUN_TEST(test_str_to_int8_exceeds_range);
    RUN_TEST(test_str_to_int8_invalid_non_numeric);
    RUN_TEST(test_str_to_int8_invalid_empty);

    RUN_TEST(test_str_to_uint8_valid);
    RUN_TEST(test_str_to_uint8_boundary_zero);
    RUN_TEST(test_str_to_uint8_boundary_max);
    RUN_TEST(test_str_to_uint8_exceeds_max);
    RUN_TEST(test_str_to_uint8_exceeds_range);
    RUN_TEST(test_str_to_uint8_invalid_non_numeric);
    RUN_TEST(test_str_to_uint8_invalid_empty);

    RUN_TEST(test_str_to_int16_valid);
    RUN_TEST(test_str_to_int16_boundary_max);
    RUN_TEST(test_str_to_int16_boundary_min);
    RUN_TEST(test_str_to_int16_exceeds_max);
    RUN_TEST(test_str_to_int16_exceeds_min);
    RUN_TEST(test_str_to_int16_invalid_non_numeric);

    RUN_TEST(test_str_to_uint16_valid);
    RUN_TEST(test_str_to_uint16_boundary_max);
    RUN_TEST(test_str_to_uint16_exceeds_max);
    RUN_TEST(test_str_to_uint16_invalid_non_numeric);

    RUN_TEST(test_str_to_int32_valid);
    RUN_TEST(test_str_to_int32_boundary_max);
    RUN_TEST(test_str_to_int32_boundary_min);
    RUN_TEST(test_str_to_int32_exceeds_max);
    RUN_TEST(test_str_to_int32_exceeds_min);
    RUN_TEST(test_str_to_int32_invalid_non_numeric);

    RUN_TEST(test_str_to_uint32_valid);
    RUN_TEST(test_str_to_uint32_boundary_max);
    RUN_TEST(test_str_to_uint32_exceeds_max);
    RUN_TEST(test_str_to_uint32_invalid_non_numeric);

    RUN_TEST(test_str_to_int64_valid);
    RUN_TEST(test_str_to_int64_boundary_max);
    RUN_TEST(test_str_to_int64_boundary_min);
    RUN_TEST(test_str_to_int64_exceeds_range);
    RUN_TEST(test_str_to_int64_invalid_non_numeric);

    RUN_TEST(test_str_to_uint64_valid);
    RUN_TEST(test_str_to_uint64_boundary_max);
    RUN_TEST(test_str_to_uint64_exceeds_range);
    RUN_TEST(test_str_to_uint64_invalid_non_numeric);

    RUN_TEST(test_str_to_float_valid_positive);
    RUN_TEST(test_str_to_float_valid_negative);
    RUN_TEST(test_str_to_float_valid_whole_number);
    RUN_TEST(test_str_to_float_exceeds_range);
    RUN_TEST(test_str_to_float_invalid_non_numeric);
    RUN_TEST(test_str_to_float_invalid_empty);

    RUN_TEST(test_str_to_double_valid_positive);
    RUN_TEST(test_str_to_double_valid_negative);
    RUN_TEST(test_str_to_double_valid_whole_number);
    RUN_TEST(test_str_to_double_exceeds_range);
    RUN_TEST(test_str_to_double_invalid_non_numeric);
    RUN_TEST(test_str_to_double_invalid_empty);

    return UNITY_END();
}
