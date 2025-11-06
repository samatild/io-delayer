#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/slab.h>
#include <linux/kprobes.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("IO Delayer");
MODULE_DESCRIPTION("Kernel module to demonstrate IO delays for performance testing");
MODULE_VERSION("0.1");

// Default delay in microseconds (0 = no delay)
static unsigned long io_delay_us = 0;
module_param(io_delay_us, ulong, 0644);
MODULE_PARM_DESC(io_delay_us, "IO delay in microseconds (default: 0)");

// Sysfs interface
static struct kobject *io_delayer_kobj;

// Apply delay using mdelay for ms part and udelay for remaining us
static void apply_io_delay(void)
{
    unsigned long total_us = io_delay_us;

    if (total_us == 0)
        return;

    if (total_us >= 1000) {
        mdelay(total_us / 1000);
        total_us = total_us % 1000;
    }

    if (total_us > 0)
        udelay(total_us);
}

// Kprobe pre-handlers
static int pre_handler_vfs_read(struct kprobe *p, struct pt_regs *regs)
{
    apply_io_delay();
    return 0;
}

static int pre_handler_vfs_write(struct kprobe *p, struct pt_regs *regs)
{
    apply_io_delay();
    return 0;
}

static int pre_handler_do_sys_open(struct kprobe *p, struct pt_regs *regs)
{
    apply_io_delay();
    return 0;
}

// Kprobe structures
static struct kprobe kp_vfs_read = {
    .symbol_name = "vfs_read",
    .pre_handler = pre_handler_vfs_read,
};

static struct kprobe kp_vfs_write = {
    .symbol_name = "vfs_write",
    .pre_handler = pre_handler_vfs_write,
};

static struct kprobe kp_do_sys_open = {
    .symbol_name = "do_sys_open",
    .pre_handler = pre_handler_do_sys_open,
};

// Sysfs show function
static ssize_t delay_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%lu\n", io_delay_us);
}

// Sysfs store function
static ssize_t delay_store(struct kobject *kobj, struct kobj_attribute *attr,
                          const char *buf, size_t count)
{
    unsigned long new_delay;

    if (kstrtoul(buf, 10, &new_delay) < 0)
        return -EINVAL;

    io_delay_us = new_delay;
    return count;
}

static struct kobj_attribute delay_attribute =
    __ATTR(delay_us, 0644, delay_show, delay_store);

static struct attribute *attrs[] = {
    &delay_attribute.attr,
    NULL,
};

static struct attribute_group attr_group = {
    .attrs = attrs,
};

static int __init io_delayer_init(void)
{
    int ret;

    pr_info("IO Delayer: Initializing module\n");

    // Create sysfs interface
    io_delayer_kobj = kobject_create_and_add("io_delayer", kernel_kobj);
    if (!io_delayer_kobj) {
        pr_err("IO Delayer: Failed to create kobject\n");
        return -ENOMEM;
    }

    ret = sysfs_create_group(io_delayer_kobj, &attr_group);
    if (ret) {
        pr_err("IO Delayer: Failed to create sysfs group\n");
        kobject_put(io_delayer_kobj);
        return ret;
    }

    // Register kprobes
    ret = register_kprobe(&kp_vfs_read);
    if (ret < 0) {
        pr_err("IO Delayer: Failed to register vfs_read kprobe: %d\n", ret);
        goto err_sysfs;
    }

    ret = register_kprobe(&kp_vfs_write);
    if (ret < 0) {
        pr_err("IO Delayer: Failed to register vfs_write kprobe: %d\n", ret);
        goto err_unreg_read;
    }

    ret = register_kprobe(&kp_do_sys_open);
    if (ret < 0) {
        pr_err("IO Delayer: Failed to register do_sys_open kprobe: %d\n", ret);
        goto err_unreg_write;
    }

    pr_info("IO Delayer: Module loaded successfully with delay=%lu us\n", io_delay_us);
    pr_info("IO Delayer: Hooked vfs_read, vfs_write, and do_sys_open\n");
    return 0;

err_unreg_write:
    unregister_kprobe(&kp_vfs_write);
err_unreg_read:
    unregister_kprobe(&kp_vfs_read);
err_sysfs:
    if (io_delayer_kobj) {
        sysfs_remove_group(io_delayer_kobj, &attr_group);
        kobject_put(io_delayer_kobj);
    }
    return ret;
}

static void __exit io_delayer_exit(void)
{
    pr_info("IO Delayer: Removing module\n");

    // Unregister kprobes
    unregister_kprobe(&kp_do_sys_open);
    unregister_kprobe(&kp_vfs_write);
    unregister_kprobe(&kp_vfs_read);

    // Remove sysfs interface
    if (io_delayer_kobj) {
        sysfs_remove_group(io_delayer_kobj, &attr_group);
        kobject_put(io_delayer_kobj);
    }

    pr_info("IO Delayer: Module removed successfully\n");
}

module_init(io_delayer_init);
module_exit(io_delayer_exit);
