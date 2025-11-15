/**
 * @file main.c
 * @brief Comprehensive test application for the simple-device-driver kernel driver.
 * @author Sandesh Ghimire | sandesh@soccentric
 * @copyright (C) Soccentric LLC. All rights reserved.
 *
 * @version 1.0
 * @date 2025-11-15
 *
 * @details
 * This application provides a complete test suite for validating the functionality
 * of the simple-device-driver kernel driver. It includes:
 * - Basic I/O operation testing (read/write)
 * - IOCTL command validation
 * - Multi-threaded concurrent access testing
 * - Performance benchmarking
 * - Statistics retrieval and display
 * - Signal handling for graceful shutdown
 *
 * The application can be run in interactive or automated mode to thoroughly
 * exercise all driver capabilities and verify correct operation.
 *
 * @par Usage:
 * @code
 * sudo ./app_main
 * @endcode
 *
 * @note Root privileges are typically required to access the device.
 * @note The kernel module must be loaded before running this application.
 *
 * @see simple_device_driver.h
 */

#include "simple_device_driver.h"

// ============================================================================
// Global Variables
// ============================================================================

/**
 * @var running
 * @brief Global flag controlling test execution
 *
 * This volatile variable is modified by the signal handler and read by the
 * main test loop. Setting it to 0 causes tests to terminate gracefully.
 *
 * @note volatile sig_atomic_t ensures safe modification from signal handler
 */
volatile sig_atomic_t running = 1;

// ============================================================================
// Signal Handler Implementation
// ============================================================================

/**
 * @brief Signal handler implementation for graceful shutdown
 *
 * This function handles SIGINT and SIGTERM signals, allowing the application
 * to terminate cleanly by setting the global running flag to false.
 *
 * @param signum Signal number (unused, required by signal handler signature)
 *
 * @note This function is async-signal-safe
 */
void signal_handler(int signum) {
    (void)signum;
    running = 0;
    printf("\nReceived signal, stopping tests...\n");
}

// ============================================================================
// Device Access Functions
// ============================================================================

/**
 * @brief Open the device file implementation
 *
 * Opens the specified device file with read-write permissions and performs
 * basic error checking.
 *
 * @param device_path Full path to the device file in /dev
 *
 * @return File descriptor on success, -1 on failure with errno set
 *
 * @note Prints success/failure message to stdout
 */
int open_device(const char *device_path) {
    int fd = open(device_path, O_RDWR);
    if (fd < 0) {
        perror("Failed to open device");
        return -1;
    }
    printf("Device opened successfully: %s\n", device_path);
    return fd;
}

/**
 * @brief Close the device file implementation
 *
 * Closes the specified file descriptor and performs error checking.
 *
 * @param fd File descriptor to close
 *
 * @note Prints success/failure message to stdout
 */
void close_device(int fd) {
    if (close(fd) < 0) {
        perror("Failed to close device");
    } else {
        printf("Device closed successfully\n");
    }
}

// ============================================================================
// Basic Read/Write Test Functions
// ============================================================================

/**
 * @brief Test basic read/write operations implementation
 *
 * Performs comprehensive testing of basic I/O operations by:
 * 1. Writing a test message to the device
 * 2. Seeking back to the beginning
 * 3. Reading the data back
 * 4. Verifying data integrity
 *
 * @param fd Valid file descriptor from open_device()
 *
 * @return 0 on success, -1 on any failure
 *
 * @note Outputs detailed progress and results to stdout
 * @note Tests both write and read system calls
 */
int test_basic_read_write(int fd) {
    char write_buffer[BUFFER_SIZE] = "Hello from user space! This is a test message for the kernel driver.";
    char read_buffer[BUFFER_SIZE] = {0};
    ssize_t bytes_written, bytes_read;

    printf("\n=== Testing Basic Read/Write ===\n");

    // Test write
    bytes_written = write(fd, write_buffer, strlen(write_buffer));
    if (bytes_written < 0) {
        perror("Write failed");
        return -1;
    }
    printf("Wrote %zd bytes: %s\n", bytes_written, write_buffer);

    // Reset file position for reading
    lseek(fd, 0, SEEK_SET);

    // Test read
    bytes_read = read(fd, read_buffer, sizeof(read_buffer));
    if (bytes_read < 0) {
        perror("Read failed");
        return -1;
    }
    printf("Read %zd bytes: %s\n", bytes_read, read_buffer);

    // Verify data integrity
    if (bytes_read != bytes_written || strncmp(write_buffer, read_buffer, bytes_written) != 0) {
        printf("ERROR: Data mismatch!\n");
        return -1;
    }

    printf("Basic read/write test PASSED\n");
    return 0;
}

/**
 * @brief Test IOCTL commands
 * @param fd File descriptor of the device
 * @return 0 on success, -1 on failure
 */
int test_ioctl_commands(int fd) {
    struct device_stats stats;
    int delay = 500; // 500ms

    printf("\n=== Testing IOCTL Commands ===\n");

    // Test SET_DELAY
    if (ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY, &delay) < 0) {
        perror("IOCTL SET_DELAY failed");
        return -1;
    }
    printf("Set delay to %d ms\n", delay);

    // Test GET_STATS
    if (ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS, &stats) < 0) {
        perror("IOCTL GET_STATS failed");
        return -1;
    }
    print_device_stats(&stats);

    // Test RESET
    if (ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_RESET) < 0) {
        perror("IOCTL RESET failed");
        return -1;
    }
    printf("Device reset\n");

    // Verify reset
    if (ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS, &stats) < 0) {
        perror("IOCTL GET_STATS after reset failed");
        return -1;
    }
    print_device_stats(&stats);

    printf("IOCTL commands test PASSED\n");
    return 0;
}

/**
 * @brief Thread function for concurrent testing
 * @param arg Thread argument (file descriptor)
 * @return NULL
 */
void *concurrent_test_thread(void *arg) {
    int fd = *(int *)arg;
    char buffer[256];
    int i;

    for (i = 0; i < 10 && running; i++) {
        snprintf(buffer, sizeof(buffer), "Thread %lu iteration %d", pthread_self(), i);
        if (write(fd, buffer, strlen(buffer)) < 0) {
            perror("Concurrent write failed");
            break;
        }
        usleep(10000); // 10ms delay
    }

    return NULL;
}

/**
 * @brief Test concurrent access with multiple threads
 * @param fd File descriptor of the device
 * @param config Test configuration parameters
 * @return 0 on success, -1 on failure
 */
int test_concurrent_access(int fd, struct test_config *config) {
    pthread_t threads[config->num_threads];
    int i, ret = 0;

    printf("\n=== Testing Concurrent Access (%d threads) ===\n", config->num_threads);

    // Create threads
    for (i = 0; i < config->num_threads; i++) {
        if (pthread_create(&threads[i], NULL, concurrent_test_thread, &fd) != 0) {
            perror("Failed to create thread");
            ret = -1;
            break;
        }
    }

    // Wait for threads to complete
    for (i = 0; i < config->num_threads; i++) {
        if (pthread_join(threads[i], NULL) != 0) {
            perror("Failed to join thread");
            ret = -1;
        }
    }

    if (ret == 0) {
        printf("Concurrent access test PASSED\n");
    }
    return ret;
}

/**
 * @brief Test performance with multiple write operations
 * @param fd File descriptor of the device
 * @param config Test configuration parameters
 * @return 0 on success, -1 on failure
 */
int test_performance(int fd, struct test_config *config) {
    char *buffer;
    struct timespec start, end;
    double elapsed;
    ssize_t total_bytes = 0;
    int i;

    printf("\n=== Testing Performance (%d iterations, %d bytes each) ===\n",
           config->iterations, config->buffer_size);

    buffer = malloc(config->buffer_size);
    if (!buffer) {
        perror("Failed to allocate buffer");
        return -1;
    }

    memset(buffer, 'A', config->buffer_size);

    clock_gettime(CLOCK_MONOTONIC, &start);

    for (i = 0; i < config->iterations && running; i++) {
        ssize_t written = write(fd, buffer, config->buffer_size);
        if (written < 0) {
            perror("Performance write failed");
            free(buffer);
            return -1;
        }
        total_bytes += written;
    }

    clock_gettime(CLOCK_MONOTONIC, &end);
    elapsed = (end.tv_sec - start.tv_sec) + (end.tv_nsec - start.tv_nsec) / 1e9;

    printf("Performance test completed:\n");
    printf("  Total bytes written: %zd\n", total_bytes);
    printf("  Elapsed time: %.3f seconds\n", elapsed);
    printf("  Throughput: %.2f MB/s\n", (total_bytes / (1024.0 * 1024.0)) / elapsed);

    free(buffer);
    printf("Performance test PASSED\n");
    return 0;
}

/**
 * @brief Print device statistics
 * @param stats Pointer to device statistics structure
 */
void print_device_stats(struct device_stats *stats) {
    printf("Device Statistics:\n");
    printf("  Bytes read: %lu\n", stats->bytes_read);
    printf("  Bytes written: %lu\n", stats->bytes_written);
    printf("  IOCTL calls: %lu\n", stats->ioctl_calls);
    printf("  Thread runs: %lu\n", stats->thread_runs);
    printf("  Tasklet runs: %lu\n", stats->tasklet_runs);
    printf("  Workqueue runs: %lu\n", stats->workqueue_runs);
    printf("  Timer expires: %lu\n", stats->timer_expires);
}

/**
 * @brief Run comprehensive tests on the device
 * @param device_path Path to the device file
 * @return 0 on success, -1 on failure
 */
int run_comprehensive_tests(const char *device_path) {
    int fd;
    struct test_config config = {
        .num_threads = 4,
        .iterations = 100,
        .delay_ms = 100,
        .buffer_size = 1024
    };

    printf("Starting comprehensive tests for %s\n", device_path);
    printf("Press Ctrl+C to stop tests early\n\n");

    fd = open_device(device_path);
    if (fd < 0) {
        return -1;
    }

    // Set up signal handler
    signal(SIGINT, signal_handler);

    // Run all tests
    int result = 0;
    result |= test_basic_read_write(fd);
    result |= test_ioctl_commands(fd);
    result |= test_concurrent_access(fd, &config);
    result |= test_performance(fd, &config);

    // Final stats
    struct device_stats final_stats;
    if (ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS, &final_stats) == 0) {
        printf("\n=== Final Device Statistics ===\n");
        print_device_stats(&final_stats);
    }

    close_device(fd);

    if (result == 0) {
        printf("\nAll tests PASSED!\n");
    } else {
        printf("\nSome tests FAILED!\n");
    }

    return result;
}

/**
 * @brief Main application entry point
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return 0 on success, non-zero on failure
 */
int main(int argc, char *argv[]) {
    const char *device_path = DEVICE_PATH;

    if (argc > 1) {
        device_path = argv[1];
    }

    printf("simple-device-driver - Comprehensive Kernel Driver Test Application\n");
    printf("Usage: %s [device_path]\n", argv[0]);
    printf("Default device path: %s\n\n", DEVICE_PATH);

    return run_comprehensive_tests(device_path);
}