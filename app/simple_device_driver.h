/**
 * @file simple_device_driver.h
 * @brief Header file for the simple-device-driver user-space test application.
 * @author Sandesh Ghimire | sandesh@soccentric
 * @copyright (C) Soccentric LLC. All rights reserved.
 *
 * @version 1.0
 * @date 2025-11-15
 *
 * @details
 * This header file contains all declarations, data structures, macros, and
 * function prototypes for the user-space test application that interacts with
 * the simple-device-driver kernel driver. The application provides:
 * - Basic read/write operation testing
 * - IOCTL command testing
 * - Concurrent access testing with multiple threads
 * - Performance measurement and benchmarking
 * - Statistics retrieval and display
 * - Signal handling for graceful shutdown
 *
 * @par Required Libraries:
 * - pthread (for multi-threading support)
 * - Standard C library
 *
 * @note This application must be run with appropriate permissions to access the device.
 * @note The kernel module must be loaded before running this application.
 *
 * @warning Ensure the device path matches the actual device node created by the driver.
 *
 * @see simple_device_driver.h
 */

#ifndef SIMPLE_DEVICE_DRIVER_APP_H
#define SIMPLE_DEVICE_DRIVER_APP_H

// ============================================================================
// Standard C Library Headers
// ============================================================================

#include <stdio.h>      ///< Standard I/O functions
#include <stdlib.h>     ///< Standard library functions
#include <fcntl.h>      ///< File control operations
#include <unistd.h>     ///< POSIX operating system API
#include <errno.h>      ///< Error number definitions
#include <string.h>     ///< String manipulation functions
#include <sys/ioctl.h>  ///< IOCTL system call
#include <pthread.h>    ///< POSIX threads
#include <signal.h>     ///< Signal handling
#include <time.h>       ///< Time functions
#include <sys/stat.h>   ///< File statistics
#include <sys/types.h>  ///< System data types

// ============================================================================
// Application Constants and Configuration
// ============================================================================

/**
 * @def DEVICE_PATH
 * @brief Path to the kernel driver device node
 *
 * This macro defines the full path to the device file in the /dev directory
 * that the application will use to communicate with the kernel driver.
 *
 * @note Must match the device name created by the kernel module
 */
#define DEVICE_PATH "/dev/simple_device_driver_dev"

/**
 * @def BUFFER_SIZE
 * @brief Maximum buffer size for read/write operations
 *
 * This macro defines the size of buffers used for data transfer between
 * user-space and kernel-space.
 *
 * @note Must match or be smaller than the kernel driver's buffer size
 */
#define BUFFER_SIZE 1024

// ============================================================================
// IOCTL Command Definitions (Must Match Kernel Driver)
// ============================================================================

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_MAGIC
 * @brief Magic number for IOCTL commands
 *
 * @note Must exactly match the driver's magic number
 * @warning Changing this value will break compatibility with the driver
 */
#define SIMPLE_DEVICE_DRIVER_IOC_MAGIC 'k'

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_RESET
 * @brief IOCTL command to reset the device
 *
 * Resets the device to its initial state, clearing all buffers and statistics.
 *
 * @par Example:
 * @code
 * ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_RESET);
 * @endcode
 */
#define SIMPLE_DEVICE_DRIVER_IOC_RESET _IO(SIMPLE_DEVICE_DRIVER_IOC_MAGIC, 0)

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY
 * @brief IOCTL command to set timer delay
 *
 * Sets the delay (in milliseconds) used by the kernel driver's timer.
 *
 * @par Example:
 * @code
 * int delay_ms = 100;
 * ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY, &delay_ms);
 * @endcode
 */
#define SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY _IOW(SIMPLE_DEVICE_DRIVER_IOC_MAGIC, 1, int)

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_GET_STATS
 * @brief IOCTL command to retrieve device statistics
 *
 * Retrieves current statistics from the kernel driver.
 *
 * @par Example:
 * @code
 * struct device_stats stats;
 * ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS, &stats);
 * @endcode
 */
#define SIMPLE_DEVICE_DRIVER_IOC_GET_STATS _IOR(SIMPLE_DEVICE_DRIVER_IOC_MAGIC, 2, struct device_stats)

// ============================================================================
// Data Structures
// ============================================================================

/**
 * @struct device_stats
 * @brief Device statistics structure (must match kernel driver)
 *
 * This structure holds various counters tracking device usage and operations.
 * The layout and member types must exactly match the kernel driver's definition.
 *
 * @note This structure is used with SIMPLE_DEVICE_DRIVER_IOC_GET_STATS IOCTL
 * @warning Any modification must be synchronized with the kernel driver
 *
 * @see SIMPLE_DEVICE_DRIVER_IOC_GET_STATS
 */
struct device_stats {
    unsigned long bytes_read;      ///< Total bytes read from device
    unsigned long bytes_written;   ///< Total bytes written to device
    unsigned long ioctl_calls;     ///< Total IOCTL operations performed
    unsigned long thread_runs;     ///< Number of kernel thread executions
    unsigned long tasklet_runs;    ///< Number of tasklet executions
    unsigned long workqueue_runs;  ///< Number of workqueue executions
    unsigned long timer_expires;   ///< Number of timer expirations
};

/**
 * @struct test_config
 * @brief Test configuration parameters
 *
 * This structure contains configuration parameters for various test scenarios,
 * allowing customization of test behavior.
 */
struct test_config {
    int num_threads;   ///< Number of concurrent threads for stress testing
    int iterations;    ///< Number of iterations per test
    int delay_ms;      ///< Delay between operations in milliseconds
    int buffer_size;   ///< Size of buffers to use in tests
};

// ============================================================================
// Function Declarations
// ============================================================================

/**
 * @brief Open the kernel driver device file
 *
 * Opens the device file for communication with the kernel driver using
 * read/write mode (O_RDWR).
 *
 * @param device_path Full path to the device file (typically DEVICE_PATH)
 *
 * @return File descriptor on success, -1 on failure
 * @retval >=0 Valid file descriptor
 * @retval -1 Failed to open device (check errno)
 *
 * @pre Device driver must be loaded
 * @pre device_path must be a valid, null-terminated string
 * @post File descriptor is ready for I/O operations
 *
 * @note Caller must close the file descriptor when done
 * @warning Requires appropriate permissions to access the device
 *
 * @see close_device()
 */
int open_device(const char *device_path);

/**
 * @brief Close the kernel driver device file
 *
 * Closes a previously opened device file descriptor and releases associated
 * resources.
 *
 * @param fd File descriptor to close
 *
 * @pre fd must be a valid file descriptor from open_device()
 * @post File descriptor is no longer valid
 *
 * @note Always call this function to properly cleanup resources
 *
 * @see open_device()
 */
void close_device(int fd);

/**
 * @brief Test basic read and write operations
 *
 * Performs comprehensive testing of basic device I/O operations including:
 * - Writing test data to the device
 * - Reading data back from the device
 * - Verifying data integrity
 *
 * @param fd Valid file descriptor from open_device()
 *
 * @return 0 on success, -1 on failure
 * @retval 0 All tests passed successfully
 * @retval -1 One or more tests failed
 *
 * @pre Device must be open
 * @post Test results are printed to stdout
 *
 * @note This function outputs progress and results to stdout
 *
 * @see open_device(), device_read(), device_write()
 */
int test_basic_read_write(int fd);

/**
 * @brief Test IOCTL command operations
 *
 * Tests all supported IOCTL commands including:
 * - Device reset
 * - Delay configuration
 * - Statistics retrieval
 *
 * @param fd Valid file descriptor from open_device()
 *
 * @return 0 on success, -1 on failure
 * @retval 0 All IOCTL tests passed
 * @retval -1 One or more IOCTL tests failed
 *
 * @pre Device must be open
 * @post Device configuration may be modified
 * @post Test results are printed to stdout
 *
 * @note This function outputs progress and results to stdout
 *
 * @see SIMPLE_DEVICE_DRIVER_IOC_RESET, SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS
 */
int test_ioctl_commands(int fd);

/**
 * @brief Test concurrent access with multiple threads
 *
 * Creates multiple threads that simultaneously access the device to test
 * thread-safety and proper synchronization in the kernel driver.
 *
 * @param fd Valid file descriptor from open_device()
 * @param config Pointer to test configuration structure
 *
 * @return 0 on success, -1 on failure
 * @retval 0 All concurrent tests passed
 * @retval -1 One or more concurrent tests failed
 *
 * @pre Device must be open
 * @pre config must point to valid test_config structure
 * @post Test results are printed to stdout
 *
 * @note This function creates multiple threads for testing
 * @note Thread count is specified in config->num_threads
 *
 * @see test_config, concurrent_test_thread()
 */
int test_concurrent_access(int fd, struct test_config *config);

/**
 * @brief Test performance with multiple operations
 *
 * Performs performance benchmarking by executing a large number of
 * read/write operations and measuring throughput and latency.
 *
 * @param fd Valid file descriptor from open_device()
 * @param config Pointer to test configuration structure
 *
 * @return 0 on success, -1 on failure
 * @retval 0 Performance tests completed successfully
 * @retval -1 Performance tests failed
 *
 * @pre Device must be open
 * @pre config must point to valid test_config structure
 * @post Performance metrics are printed to stdout
 *
 * @note Results include throughput, latency, and operation counts
 *
 * @see test_config
 */
int test_performance(int fd, struct test_config *config);

/**
 * @brief Print device statistics in formatted output
 *
 * Displays all device statistics in a human-readable format, including
 * byte counts, operation counts, and kernel feature usage.
 *
 * @param stats Pointer to device_stats structure containing current statistics
 *
 * @pre stats must point to valid device_stats structure
 * @post Statistics are printed to stdout
 *
 * @note Output is formatted for easy reading
 *
 * @see device_stats, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS
 */
void print_device_stats(struct device_stats *stats);

/**
 * @brief Signal handler for graceful shutdown
 *
 * Handles interrupt signals (SIGINT, SIGTERM) to allow graceful shutdown
 * of the test application.
 *
 * @param signum Signal number received
 *
 * @post Global running flag is set to 0
 * @post Message is printed to stdout
 *
 * @note This function is registered with signal() or sigaction()
 * @note Safe for use in signal handler context (async-signal-safe)
 *
 * @see signal(), sigaction()
 */
void signal_handler(int signum);

/**
 * @brief Thread function for concurrent device access testing
 *
 * This function is executed by multiple threads simultaneously to test
 * concurrent access to the device and verify proper synchronization.
 *
 * @param arg Pointer to file descriptor (cast to void*)
 *
 * @return Always returns NULL
 *
 * @pre arg must be a valid pointer to an int file descriptor
 * @post Thread performs multiple read/write operations
 *
 * @note This function is designed to be called via pthread_create()
 * @note Multiple instances run concurrently
 *
 * @see pthread_create(), test_concurrent_access()
 */
void *concurrent_test_thread(void *arg);

/**
 * @brief Run comprehensive test suite on the device
 *
 * Executes all available tests in sequence, providing complete validation
 * of the kernel driver functionality. This is the main testing entry point.
 *
 * @param device_path Full path to the device file
 *
 * @return 0 on success, -1 on failure
 * @retval 0 All tests passed successfully
 * @retval -1 One or more tests failed
 *
 * @pre Kernel driver must be loaded
 * @pre device_path must be a valid, null-terminated string
 * @post Complete test results are printed to stdout
 *
 * @note This function calls all individual test functions
 * @note Automatically opens and closes the device
 *
 * @see test_basic_read_write(), test_ioctl_commands(), test_concurrent_access(), test_performance()
 */
int run_comprehensive_tests(const char *device_path);

#endif // SIMPLE_DEVICE_DRIVER_APP_H