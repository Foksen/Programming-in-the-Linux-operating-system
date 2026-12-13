#include "device_file.h"
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/cdev.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/err.h>

static const char g_s_Hello_World_string[] = "Hello world from kernel mode!\n";
static const ssize_t g_s_Hello_World_size = sizeof(g_s_Hello_World_string) - 1;

static ssize_t device_file_read(struct file *file_ptr,
                               char __user *user_buffer,
                               size_t count, loff_t *possition)
{
    if (*possition < 0)
        return -EINVAL;
    if (*possition >= g_s_Hello_World_size)
        return 0;
    if (count > g_s_Hello_World_size - *possition)
        count = g_s_Hello_World_size - *possition;
    if (copy_to_user(user_buffer,
                     g_s_Hello_World_string + *possition, count))
        return -EFAULT;
    *possition += count;
    return count;
}

static struct file_operations simple_driver_fops = {
    .owner = THIS_MODULE,
    .read = device_file_read,
};

static int device_file_major_number = 0;
static const char device_name[] = "Simple-driver";
static struct class *device_class;
static struct device *device_struct;
static dev_t device_number;

int register_device(void)
{
    int result = register_chrdev(0, device_name, &simple_driver_fops);

    if (result < 0)
        return result;
    device_file_major_number = result;
    printk(KERN_NOTICE "Simple-driver: registered major=%d\n", result);

    device_class = class_create(THIS_MODULE, device_name);
    if (IS_ERR(device_class)) {
        unregister_chrdev(device_file_major_number, device_name);
        return PTR_ERR(device_class);
    }
    device_number = MKDEV(device_file_major_number, 0);
    device_struct = device_create(device_class, NULL, device_number,
                                  NULL, "simple-driver");
    if (IS_ERR(device_struct)) {
        class_destroy(device_class);
        unregister_chrdev(device_file_major_number, device_name);
        return PTR_ERR(device_struct);
    }
    printk(KERN_NOTICE "Simple-driver: device created\n");
    return 0;
}

void unregister_device(void)
{
    device_destroy(device_class, device_number);
    class_destroy(device_class);
    if (device_file_major_number != 0)
        unregister_chrdev(device_file_major_number, device_name);
    printk(KERN_NOTICE "Simple-driver: unregistered\n");
}
