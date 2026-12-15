/// @file etl_profile.h
/// @brief ETL (Embedded Template Library) configuration profile for NUCLEO-G474RE.
///
/// Auto-included by `<etl/platform.h>` via `__has_include("etl_profile.h")`.
/// Enforces zero-exception, zero-heap bare-metal behavior matching `-fno-exceptions -fno-rtti`.

#ifndef NUCLEO_G474RE_ETL_PROFILE_H_
#define NUCLEO_G474RE_ETL_PROFILE_H_

// Bare-metal ARM Cortex-M4F target without OS (GCC + C++20 auto-detected by ETL)
#define ETL_TARGET_DEVICE_ARM
#define ETL_TARGET_OS_NONE

// Block heavyweight/OS-dependent STL facilities while keeping freestanding STL
#define ETL_NO_STD_OSTREAM
#define ETL_NO_STD_MUTEX

// Keep exceptions disabled (do NOT define ETL_THROW_EXCEPTIONS).
// Route ETL assertions to etl::error_handler::error() instead of newlib assert()/fprintf().
#define ETL_LOG_ERRORS
#define ETL_CHECK_PUSH_POP

#endif // NUCLEO_G474RE_ETL_PROFILE_H_
