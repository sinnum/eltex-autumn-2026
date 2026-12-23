// chardev.c — двусторонний обмен с userspace через /dev/chardev
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/uaccess.h>
#include <linux/atomic.h>
#include <linux/mutex.h>
#include <linux/version.h>

#define DEVICE_NAME "chardev"
#define BUF_LEN     256

static int major;
static struct class *cls;
static atomic_t already_open = ATOMIC_INIT(0);

static char  msg[BUF_LEN];
static size_t msg_len;
static DEFINE_MUTEX(msg_lock);

static int device_open(struct inode *inode, struct file *file)
{
    if (atomic_cmpxchg(&already_open, 0, 1))
        return -EBUSY;
    try_module_get(THIS_MODULE);
    return 0;
}

static int device_release(struct inode *inode, struct file *file)
{
    atomic_set(&already_open, 0);
    module_put(THIS_MODULE);
    return 0;
}

/* userspace -> kernel */
static ssize_t device_write(struct file *filp, const char __user *buff,
                            size_t len, loff_t *off)
{
    size_t to_copy;

    mutex_lock(&msg_lock);
    to_copy = min(len, (size_t)(BUF_LEN - 1));
    if (copy_from_user(msg, buff, to_copy)) {
        mutex_unlock(&msg_lock);
        return -EFAULT;
    }
    msg[to_copy] = '\0';
    msg_len = to_copy;
    *off = 0;
    pr_info("chardev: got %zu bytes from userspace\n", to_copy);
    mutex_unlock(&msg_lock);
    return to_copy;
}

/* kernel -> userspace */
static ssize_t device_read(struct file *filp, char __user *buffer,
                           size_t length, loff_t *offset)
{
    ssize_t n;

    mutex_lock(&msg_lock);
    if (*offset >= msg_len) {
        *offset = 0;
        mutex_unlock(&msg_lock);
        return 0;                 /* EOF */
    }
    n = min(length, msg_len - (size_t)*offset);
    if (copy_to_user(buffer, msg + *offset, n)) {
        mutex_unlock(&msg_lock);
        return -EFAULT;
    }
    *offset += n;
    mutex_unlock(&msg_lock);
    return n;
}

static struct file_operations chardev_fops = {
    .owner   = THIS_MODULE,
    .read    = device_read,
    .write   = device_write,
    .open    = device_open,
    .release = device_release,
};

static int __init chardev_init(void)
{
    major = register_chrdev(0, DEVICE_NAME, &chardev_fops);
    if (major < 0) {
        pr_alert("chardev: register_chrdev failed: %d\n", major);
        return major;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    cls = class_create(DEVICE_NAME);          /* ядро 6.4+ */
#else
    cls = class_create(THIS_MODULE, DEVICE_NAME);
#endif
    if (IS_ERR(cls)) {
        unregister_chrdev(major, DEVICE_NAME);
        return PTR_ERR(cls);
    }

    device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
    pr_info("chardev: major=%d, /dev/%s ready\n", major, DEVICE_NAME);
    return 0;
}

static void __exit chardev_exit(void)
{
    device_destroy(cls, MKDEV(major, 0));
    class_destroy(cls);
    unregister_chrdev(major, DEVICE_NAME);
    pr_info("chardev: unloaded\n");
}

module_init(chardev_init);
module_exit(chardev_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("you");
MODULE_DESCRIPTION("Bidirectional char device example");
