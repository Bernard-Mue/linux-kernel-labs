// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/string.h>

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Session 8 Lab 2: misc char device with custom file_operations");

#define BUF_SIZE 4096

static char device_buf[BUF_SIZE];
static size_t device_len;

/* Renamed to avoid collision with <linux/device.h> device_lock() */
static DEFINE_MUTEX(char_lab_lock);

static int char_lab_open(struct inode *inode, struct file *file)
{
    pr_info("char_lab: open by comm=%s pid=%d\n", current->comm, current->pid);
    return 0;
}

static ssize_t char_lab_read(struct file *file, char __user *ubuf,
                             size_t count, loff_t *ppos)
{
    size_t to_read;
    unsigned long ret;

    mutex_lock(&char_lab_lock);
    if (*ppos < 0 || *ppos >= (loff_t)device_len) {
        mutex_unlock(&char_lab_lock);
        return 0;   /* EOF */
    }
    to_read = min(count, device_len - (size_t)*ppos);
    ret = copy_to_user(ubuf, device_buf + *ppos, to_read);
    mutex_unlock(&char_lab_lock);

    if (ret)
        return -EFAULT;

    *ppos += to_read;
    pr_info("char_lab: read %zu bytes, pos now %lld\n", to_read, *ppos);
    return (ssize_t)to_read;
}

static ssize_t char_lab_write(struct file *file, const char __user *ubuf,
                              size_t count, loff_t *ppos)
{
    size_t to_write;
    unsigned long ret;

    mutex_lock(&char_lab_lock);
    if (*ppos < 0) {
        mutex_unlock(&char_lab_lock);
        return -EINVAL;
    }
    if (*ppos >= (loff_t)BUF_SIZE) {
        mutex_unlock(&char_lab_lock);
        return -ENOSPC;
    }
    to_write = min(count, (size_t)BUF_SIZE - (size_t)*ppos);
    ret = copy_from_user(device_buf + *ppos, ubuf, to_write);
    mutex_unlock(&char_lab_lock);

    if (ret)
        return -EFAULT;

    *ppos += to_write;
    if ((size_t)*ppos > device_len)
        device_len = (size_t)*ppos;

    pr_info("char_lab: wrote %zu bytes, pos=%lld, len=%zu\n",
            to_write, *ppos, device_len);
    return (ssize_t)to_write;
}

static int char_lab_release(struct inode *inode, struct file *file)
{
    pr_info("char_lab: release by comm=%s pid=%d\n", current->comm, current->pid);
    return 0;
}

static loff_t char_lab_llseek(struct file *file, loff_t offset, int whence)
{
    loff_t newpos = 0;

    mutex_lock(&char_lab_lock);
    switch (whence) {
    case SEEK_SET:
        newpos = offset;
        break;
    case SEEK_CUR:
        newpos = file->f_pos + offset;
        break;
    case SEEK_END:
        newpos = (loff_t)device_len + offset;
        break;
    default:
        mutex_unlock(&char_lab_lock);
        return -EINVAL;
    }

    if (newpos < 0 || newpos > (loff_t)BUF_SIZE) {
        mutex_unlock(&char_lab_lock);
        return -EINVAL;
    }

    file->f_pos = newpos;
    mutex_unlock(&char_lab_lock);
    pr_info("char_lab: llseek to %lld\n", newpos);
    return newpos;
}

static const struct file_operations char_lab_fops = {
    .owner   = THIS_MODULE,
    .open    = char_lab_open,
    .read    = char_lab_read,
    .write   = char_lab_write,
    .release = char_lab_release,
    .llseek  = char_lab_llseek,
};

static struct miscdevice char_lab_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "char_lab",
    .fops  = &char_lab_fops,
    .mode  = 0666,
};

static int __init char_lab_init(void)
{
    int ret = misc_register(&char_lab_dev);
    if (ret) {
        pr_err("char_lab: misc_register failed: %d\n", ret);
        return ret;
    }
    device_len = 0;
    memset(device_buf, 0, sizeof(device_buf));
    pr_info("char_lab: loaded, device=/dev/%s\n", char_lab_dev.name);
    return 0;
}

static void __exit char_lab_exit(void)
{
    misc_deregister(&char_lab_dev);
    pr_info("char_lab: unloaded\n");
}

module_init(char_lab_init);
module_exit(char_lab_exit);