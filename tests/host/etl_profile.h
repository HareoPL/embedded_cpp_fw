/// @file etl_profile.h
/// @brief ETL configuration profile for Host-Native Unit Tests (GoogleTest + GoogleMock).
///
/// Keeps exceptions disabled (matching MCU bare-metal behavior) and routes ETL
/// assertions through `etl::error_handler` with verbose error messages for diagnostics.

#ifndef HOST_TESTS_ETL_PROFILE_H_
#define HOST_TESTS_ETL_PROFILE_H_

#define ETL_IN_UNIT_TEST
#define ETL_LOG_ERRORS
#define ETL_VERBOSE_ERRORS
#define ETL_CHECK_PUSH_POP

#endif // HOST_TESTS_ETL_PROFILE_H_
