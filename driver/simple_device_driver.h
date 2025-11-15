/**
 * @file simple_device_driver.h
 * @brief Comprehensive header file for the simple-device-driver Linux kernel module.
 * @author Sandesh Ghimire | sandesh@soccentric
 * @copyright (C) Soccentric LLC. All rights reserved.
 *
 * @version 1.0
 * @date 2025-11-15
 *
 * @details
 * This header file contains all declarations, data structures, macros, and function
 * prototypes for the simple-device-driver character device driver. The driver implements
 * a comprehensive set of kernel features including:
 * - Character device operations (open, read, write, release, ioctl)
 * - Kernel thread management for background processing
 * - Tasklet handling for bottom-half processing
 * - Workqueue integration for deferred work
 * - Timer management for periodic operations
 * - Statistics tracking with proper locking
 * - Wait queue support for blocking operations
 *
 * @note This driver is designed for Linux kernel version 5.0 and above.
 * @note All functions marked as static are internal to the kernel module.
 *
 * @warning Improper use of IOCTL commands or concurrent access may lead to race conditions.
 *
 * @see kernel_thread_func(), tasklet_func(), workqueue_func(), timer_func()
 */

#ifndef SIMPLE_DEVICE_DRIVER_DRIVER_H
#define SIMPLE_DEVICE_DRIVER_DRIVER_H

// Linux kernel headers
#include <linux/init.h>       ///< Module initialization and cleanup macros
#include <linux/module.h>     ///< Core module support
#include <linux/kernel.h>     ///< Kernel logging and utility functions
#include <linux/fs.h>         ///< File operations structure
#include <linux/cdev.h>       ///< Character device structure and operations
#include <linux/device.h>     ///< Device class support
#include <linux/uaccess.h>    ///< User space access functions
#include <linux/slab.h>       ///< Memory allocation functions
#include <linux/kthread.h>    ///< Kernel thread support
#include <linux/interrupt.h>  ///< Tasklet support
#include <linux/workqueue.h>  ///< Workqueue support
#include <linux/timer.h>      ///< Timer support
#include <linux/jiffies.h>    ///< Time management
#include <linux/mutex.h>      ///< Mutex synchronization
#include <linux/spinlock.h>   ///< Spinlock synchronization
#include <linux/wait.h>       ///< Wait queue support
#include <linux/sched.h>      ///< Scheduler support
#include <linux/delay.h>      ///< Delay functions

// ============================================================================
// Device Constants and Configuration
// ============================================================================

/**
 * @def DEVICE_NAME
 * @brief Name of the character device as it appears in /dev/
 *
 * This macro defines the device node name that will be created in the
 * /dev directory. Applications use this name to open the device.
 */
#define DEVICE_NAME "simple_device_driver_dev"

/**
 * @def CLASS_NAME
 * @brief Name of the device class for automatic device node creation
 *
 * This macro defines the class name used for automatic device node creation
 * via udev. The class appears in /sys/class/.
 */
#define CLASS_NAME "simple_device_driver_class"

/**
 * @def BUFFER_SIZE
 * @brief Size of the internal kernel buffer in bytes
 *
 * This macro defines the maximum size of data that can be stored in the
 * driver's internal buffer. Read and write operations are limited by this size.
 *
 * @note Must be a power of 2 for optimal memory allocation
 */
#define BUFFER_SIZE 1024

// ============================================================================
// IOCTL Command Definitions
// ============================================================================

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_MAGIC
 * @brief Magic number for IOCTL commands to prevent conflicts
 *
 * This character serves as a unique identifier for this driver's IOCTL
 * commands, helping to prevent accidental conflicts with other drivers.
 *
 * @see Documentation/userspace-api/ioctl/ioctl-number.rst
 */
#define SIMPLE_DEVICE_DRIVER_IOC_MAGIC 'k'

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_RESET
 * @brief IOCTL command to reset device state
 *
 * This command resets the device to its initial state, clearing buffers
 * and statistics. No argument is required.
 *
 * @par Usage:
 * @code
 * ioctl(fd, SIMPLE_DEVICE_DRIVER_IOC_RESET);
 * @endcode
 */
#define SIMPLE_DEVICE_DRIVER_IOC_RESET _IO(SIMPLE_DEVICE_DRIVER_IOC_MAGIC, 0)

/**
 * @def SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY
 * @brief IOCTL command to set delay in milliseconds
 *
 * This command configures the delay used by the timer and kernel thread.
 * Requires an integer argument specifying the delay in milliseconds.
 *
 * @param arg Delay value in milliseconds (must be positive)
 *
 * @par Usage:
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
 * This command retrieves the current statistics from the device, including
 * byte counts and operation counts. Requires a pointer to device_stats structure.
 *
 * @param arg Pointer to struct device_stats to receive statistics
 *
 * @par Usage:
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
 * @brief Statistics tracking structure for device operations
 *
 * This structure maintains counters for various device operations, providing
 * insight into device usage and performance. All fields are protected by
 * the stats_lock spinlock in the device structure.
 *
 * @note All counters are unsigned long and may wrap around after ~4 billion operations
 * @note Access to this structure should be protected by appropriate locking
 *
 * @see simple_device_driver_device::stats_lock
 */
struct device_stats {
    unsigned long bytes_read;      ///< Total bytes read from device
    unsigned long bytes_written;   ///< Total bytes written to device
    unsigned long ioctl_calls;     ///< Total number of IOCTL operations
    unsigned long thread_runs;     ///< Number of kernel thread executions
    unsigned long tasklet_runs;    ///< Number of tasklet executions
    unsigned long workqueue_runs;  ///< Number of workqueue executions
    unsigned long timer_expires;   ///< Number of timer expirations
};

/**
 * @struct simple_device_driver_device
 * @brief Main device structure containing all driver state
 *
 * This structure encapsulates all state information for the character device,
 * including character device registration, synchronization primitives,
 * kernel thread/tasklet/workqueue/timer objects, and statistics.
 *
 * @invariant buffer must always point to valid memory of size BUFFER_SIZE
 * @invariant buffer_mutex must be held when accessing buffer or buffer_size
 * @invariant stats_lock must be held when accessing stats
 *
 * @note Only one instance of this structure exists globally (g_simple_device_driver_dev)
 *
 * @see device_stats
 */
struct simple_device_driver_device {
    struct cdev cdev;                    ///< Character device structure
    struct class *dev_class;             ///< Device class for sysfs
    struct device *dev;                  ///< Device structure
    dev_t dev_num;                       ///< Device number (major:minor)
    char *buffer;                        ///< Internal data buffer
    size_t buffer_size;                  ///< Current buffer size
    struct mutex buffer_mutex;           ///< Mutex protecting buffer access
    wait_queue_head_t read_queue;        ///< Wait queue for blocking reads
    wait_queue_head_t write_queue;       ///< Wait queue for blocking writes

    // Kernel thread resources
    struct task_struct *kthread;         ///< Pointer to kernel thread
    bool thread_should_stop;             ///< Flag to signal thread termination

    // Tasklet resources
    struct tasklet_struct tasklet;       ///< Tasklet for bottom-half processing

    // Workqueue resources
    struct workqueue_struct *workqueue;  ///< Dedicated workqueue
    struct work_struct work;             ///< Work structure for deferred work

    // Timer resources
    struct timer_list timer;             ///< Timer for periodic operations

    // Statistics and configuration
    struct device_stats stats;           ///< Device statistics
    spinlock_t stats_lock;               ///< Spinlock protecting statistics
    int delay_ms;                        ///< Delay configuration in milliseconds
};

// ============================================================================
// Module Initialization and Cleanup
// ============================================================================

/**
 * @brief Module initialization function
 *
 * This function is called when the module is loaded into the kernel. It performs
 * all necessary initialization including:
 * - Allocating device numbers
 * - Registering character device
 * - Creating device class and device node
 * - Initializing synchronization primitives
 * - Starting kernel thread
 * - Initializing tasklet, workqueue, and timer
 *
 * @return 0 on success, negative error code on failure
 * @retval 0 Successful initialization
 * @retval -ENOMEM Memory allocation failed
 * @retval -EBUSY Device number registration failed
 *
 * @pre Module must not already be loaded
 * @post All resources are allocated and device is ready for use
 *
 * @note This function is marked __init and is discarded after initialization
 * @warning If this function fails, cleanup is performed automatically
 *
 * @see simple_device_driver_driver_exit()
 */
static int __init simple_device_driver_driver_init(void);

/**
 * @brief Module cleanup function
 *
 * This function is called when the module is unloaded from the kernel. It performs
 * cleanup of all resources allocated during initialization:
 * - Stops and destroys kernel thread
 * - Cancels and removes timer
 * - Kills tasklet
 * - Flushes and destroys workqueue
 * - Unregisters character device
 * - Destroys device and device class
 * - Frees allocated memory
 *
 * @pre Module must be loaded
 * @post All resources are released and device is removed
 *
 * @note This function is marked __exit and is discarded if module is built-in
 * @note This function should never be called while device is in use
 *
 * @see simple_device_driver_driver_init()
 */
static void __exit simple_device_driver_driver_exit(void);

// ============================================================================
// Character Device File Operations
// ============================================================================

/**
 * @brief Open device file operation
 *
 * Called when a user-space process opens the device file. This function
 * performs any necessary per-open initialization.
 *
 * @param inode Pointer to inode structure representing the device file
 * @param file Pointer to file structure representing the open file instance
 *
 * @return 0 on success, negative error code on failure
 * @retval 0 Device opened successfully
 * @retval -ENOMEM Memory allocation failed
 *
 * @pre Device must be initialized
 * @post File private_data points to device structure
 *
 * @note Multiple processes can open the device concurrently
 * @note This function may sleep due to mutex operations
 *
 * @see device_release()
 */
static int device_open(struct inode *inode, struct file *file);

/**
 * @brief Release (close) device file operation
 *
 * Called when a user-space process closes the device file. This function
 * performs any necessary cleanup for this file instance.
 *
 * @param inode Pointer to inode structure representing the device file
 * @param file Pointer to file structure representing the open file instance
 *
 * @return 0 on success, negative error code on failure
 * @retval 0 Device closed successfully
 *
 * @pre Device must be open
 * @post File instance is cleaned up
 *
 * @note This function may sleep
 *
 * @see device_open()
 */
static int device_release(struct inode *inode, struct file *file);

/**
 * @brief Read from device file operation
 *
 * Transfers data from the kernel buffer to user-space. If no data is available,
 * the operation may block (depending on file flags) until data becomes available.
 *
 * @param file Pointer to file structure representing the open file instance
 * @param buffer User-space buffer to receive data
 * @param len Maximum number of bytes to read
 * @param offset Pointer to file position (updated on successful read)
 *
 * @return Number of bytes read on success, negative error code on failure
 * @retval >0 Number of bytes successfully transferred to user-space
 * @retval 0 End of data (no data available and non-blocking mode)
 * @retval -EFAULT Invalid user-space buffer
 * @retval -EINTR Read was interrupted by signal
 *
 * @pre Device must be open
 * @pre buffer must point to valid user-space memory of at least len bytes
 * @post Data is copied to user-space buffer
 * @post Statistics are updated
 *
 * @note This function may block if data is not available
 * @note This function may sleep
 *
 * @see device_write(), copy_to_user()
 */
static ssize_t device_read(struct file *file, char __user *buffer, size_t len, loff_t *offset);

/**
 * @brief Write to device file operation
 *
 * Transfers data from user-space to the kernel buffer. If the buffer is full,
 * the operation may block until space becomes available.
 *
 * @param file Pointer to file structure representing the open file instance
 * @param buffer User-space buffer containing data to write
 * @param len Number of bytes to write
 * @param offset Pointer to file position (updated on successful write)
 *
 * @return Number of bytes written on success, negative error code on failure
 * @retval >0 Number of bytes successfully transferred from user-space
 * @retval -EFAULT Invalid user-space buffer
 * @retval -EINVAL Invalid parameters
 * @retval -ENOMEM Memory allocation failed
 *
 * @pre Device must be open
 * @pre buffer must point to valid user-space memory of at least len bytes
 * @post Data is copied from user-space to kernel buffer
 * @post Statistics are updated
 *
 * @note This function may sleep
 *
 * @see device_read(), copy_from_user()
 */
static ssize_t device_write(struct file *file, const char __user *buffer, size_t len, loff_t *offset);

/**
 * @brief IOCTL device file operation
 *
 * Handles device-specific control operations including configuration changes
 * and statistics retrieval.
 *
 * @param file Pointer to file structure representing the open file instance
 * @param cmd IOCTL command code (see IOCTL command definitions)
 * @param arg Command-specific argument (typically a pointer to user-space data)
 *
 * @return 0 on success, negative error code on failure
 * @retval 0 Command executed successfully
 * @retval -EINVAL Invalid command or argument
 * @retval -EFAULT Failed to access user-space memory
 * @retval -ENOTTY Invalid IOCTL command for this device
 *
 * @pre Device must be open
 * @post Device state may be modified depending on command
 *
 * @note This function may sleep
 * @note Proper locking is used to ensure thread-safety
 *
 * @see SIMPLE_DEVICE_DRIVER_IOC_RESET, SIMPLE_DEVICE_DRIVER_IOC_SET_DELAY, SIMPLE_DEVICE_DRIVER_IOC_GET_STATS
 */
static long device_ioctl(struct file *file, unsigned int cmd, unsigned long arg);

// ============================================================================
// Kernel Thread, Tasklet, Workqueue, and Timer Functions
// ============================================================================

/**
 * @brief Kernel thread function for background processing
 *
 * This function runs in a dedicated kernel thread and performs periodic
 * background tasks. The thread runs until signaled to stop via the
 * thread_should_stop flag.
 *
 * @param data Pointer to device structure (cast from void*)
 *
 * @return 0 on normal termination
 * @retval 0 Thread terminated normally
 *
 * @pre Kernel thread must be created and started
 * @post Thread updates statistics and may modify device state
 *
 * @note This function runs in process context and can sleep
 * @note The thread periodically checks thread_should_stop flag
 *
 * @see kthread_create(), kthread_stop()
 */
static int kernel_thread_func(void *data);

/**
 * @brief Tasklet function for bottom-half interrupt processing
 *
 * This function is executed in softirq context when the tasklet is scheduled.
 * It performs quick, atomic operations that don't require sleeping.
 *
 * @param data Pointer to device structure (cast to unsigned long)
 *
 * @pre Tasklet must be initialized
 * @post Statistics are updated atomically
 *
 * @note This function runs in atomic context and CANNOT sleep
/**
 * @brief Tasklet function for bottom-half interrupt processing
 *
 * This function is executed in softirq context when the tasklet is scheduled.
 * It performs quick, atomic operations that don't require sleeping.
 *
 * @param data Pointer to device structure (cast to unsigned long)
 *
 * @pre Tasklet must be initialized
 * @post Statistics are updated atomically
 *
 * @note This function runs in atomic context and CANNOT sleep
 * @note Keep execution time minimal to avoid system delays
 * @warning Do not call any function that may sleep from this context
 *
 * @see tasklet_init(), tasklet_schedule()
 */
static void tasklet_func(unsigned long data);

/**
 * @brief Workqueue function for deferred work execution
 *
 * This function is executed by a worker thread when work is queued to the
 * workqueue. It can perform longer operations and is allowed to sleep.
 *
 * @param work Pointer to work structure (contains pointer to device structure)
 *
 * @pre Workqueue must be created and work must be initialized
 * @post Work is completed and statistics are updated
 *
 * @note This function runs in process context and CAN sleep
 * @note Use container_of to get device structure from work structure
 *
 * @see create_workqueue(), queue_work()
 */
static void workqueue_func(struct work_struct *work);

/**
 * @brief Timer callback function
 *
 * This function is called when the timer expires. It runs in softirq context
 * and must complete quickly without sleeping.
 *
 * @param t Pointer to timer_list structure
 *
 * @pre Timer must be initialized and armed
 * @post Timer may be re-armed for periodic execution
 * @post Statistics are updated
 *
 * @note This function runs in atomic context and CANNOT sleep
 * @note Timer is automatically re-armed for periodic operation
 *
 * @see timer_setup(), mod_timer()
 */
static void timer_func(struct timer_list *t);

// ============================================================================
// Helper Functions
// ============================================================================

/**
 * @brief Update device statistics
 *
 * This helper function safely updates the device statistics counters using
 * appropriate locking to ensure thread-safety.
 *
 * @param dev Pointer to device structure
 * @param operation String identifying the operation type for statistics tracking
 *                  ("read", "write", "ioctl", "open", "release", etc.)
 *
 * @pre dev must be a valid pointer to initialized device structure
 * @post Appropriate statistics counter is incremented
 *
 * @note This function uses spinlock for atomic updates
 * @note Can be called from any context (atomic or process)
 *
 * @see device_stats
 */
static void update_stats(struct simple_device_driver_device *dev, const char *operation);

/**
 * @brief Schedule tasklet for execution
 *
 * This helper function schedules the device's tasklet for execution,
 * demonstrating tasklet usage.
 *
 * @param dev Pointer to device structure
 *
 * @pre dev must be a valid pointer to initialized device structure
 * @pre Tasklet must be initialized
 * @post Tasklet is scheduled for execution
 *
 * @note Can be called from any context
 * @note Tasklet will execute at the next opportunity
 *
 * @see tasklet_func(), tasklet_schedule()
 */
static void schedule_tasklet_example(struct simple_device_driver_device *dev);

/**
 * @brief Schedule work on the workqueue
 *
 * This helper function queues work to the device's dedicated workqueue,
 * demonstrating workqueue usage.
 *
 * @param dev Pointer to device structure
 *
 * @pre dev must be a valid pointer to initialized device structure
 * @pre Workqueue must be created
 * @post Work is queued for execution by worker thread
 *
 * @note Can be called from any context
 * @note Work will be executed by the workqueue thread
 *
 * @see workqueue_func(), queue_work()
 */
static void schedule_work_example(struct simple_device_driver_device *dev);

/**
 * @brief Setup and start the periodic timer
 *
 * This helper function initializes and starts the device's timer for
 * periodic operations.
 *
 * @param dev Pointer to device structure
 *
 * @pre dev must be a valid pointer to initialized device structure
 * @post Timer is armed and will expire after configured delay
 *
 * @note Can be called from any context
 * @note Timer automatically re-arms for periodic execution
 *
 * @see timer_func(), mod_timer()
 */
static void setup_timer_example(struct simple_device_driver_device *dev);

// ============================================================================
// File Operations Structure
// ============================================================================

/**
 * @var fops
 * @brief File operations structure for the character device
 *
 * This structure defines the function pointers for all file operations
 * supported by this character device. It is registered with the kernel
 * during device initialization.
 *
 * @see device_open(), device_release(), device_read(), device_write(), device_ioctl()
 */
static const struct file_operations fops = {
    .owner = THIS_MODULE,           ///< Module owner
    .open = device_open,             ///< Open operation
    .release = device_release,       ///< Release (close) operation
    .read = device_read,             ///< Read operation
    .write = device_write,           ///< Write operation
    .unlocked_ioctl = device_ioctl,  ///< IOCTL operation
};

#endif // SIMPLE_DEVICE_DRIVER_DRIVER_H