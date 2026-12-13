#include "device_file.h"
#include <linux/init.h>
#include <linux/module.h>

static int simple_driver_init(void)
{
    return register_device();
}

static void simple_driver_exit(void)
{
    unregister_device();
}

module_init(simple_driver_init);
module_exit(simple_driver_exit);
MODULE_LICENSE("GPL");
