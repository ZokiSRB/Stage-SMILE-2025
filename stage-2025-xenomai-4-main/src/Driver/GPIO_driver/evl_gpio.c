#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/gpio.h>
#include <linux/err.h>
#include <linux/slab.h>
#include <linux/uaccess.h>    
#include <uapi/linux/gpio.h>      
#include <uapi/evl/devices/gpio.h> 
#include <evl/file.h>             

#define GPIO_LINE    533
#define DEVICE_NAME  "evl_gpio"
#define CLASS_NAME   "evl_gpio"

static dev_t devt;
static struct cdev cdev;
static struct class *cls;

struct my_priv {
    struct evl_file  efile;
};

static int      drv_open(struct inode *, struct file *);
static int      drv_release(struct inode *, struct file *);
static ssize_t  drv_read(struct file *, char __user *, size_t, loff_t *);
static ssize_t  drv_write(struct file *, const char __user *, size_t, loff_t *);
static long     drv_ioctl(struct file *, unsigned int, unsigned long);
static ssize_t  drv_oob_read(struct file *, char __user *, size_t);
static long     drv_oob_ioctl(struct file *, unsigned int, unsigned long);

static const struct file_operations fops = {
    .owner          = THIS_MODULE,
    .open           = drv_open,
    .release        = drv_release,
    .read           = drv_read,
    .write          = drv_write,
    .unlocked_ioctl = drv_ioctl,
    .oob_read       = drv_oob_read,
    .oob_ioctl      = drv_oob_ioctl,
};

static int __init evl_gpio_init(void)
{
    int ret;

    ret = alloc_chrdev_region(&devt, 0, 1, DEVICE_NAME);
    if (ret) {
        pr_err("alloc_chrdev_region failed: %d\n", ret);
        return ret;
    }

    cdev_init(&cdev, &fops);
    ret = cdev_add(&cdev, devt, 1);
    if (ret) {
        pr_err("cdev_add failed: %d\n", ret);
        goto err_unreg;
    }

    cls = class_create(CLASS_NAME);
    if (IS_ERR(cls)) {
        ret = PTR_ERR(cls);
        pr_err("class_create failed: %d\n", ret);
        goto err_cdev;
    }

    if (IS_ERR(device_create(cls, NULL, devt, NULL, DEVICE_NAME "%d", 0))) {
        pr_err("device_create failed\n");
        ret = -EINVAL;
        goto err_class;
    }

    ret = gpio_request(GPIO_LINE, DEVICE_NAME);
    if (ret) {
        pr_err("gpio_request failed: %d\n", ret);
        goto err_device;
    }

    ret = gpio_direction_output(GPIO_LINE, 0);
    if (ret) {
        pr_err("gpio_direction_output failed: %d\n", ret);
        goto err_gpio;
    }

    pr_info("%s ready (major=%d minor=%d)\n", DEVICE_NAME,
            MAJOR(devt), MINOR(devt));
    return 0;

    err_gpio:
        gpio_free(GPIO_LINE);
    err_device:
        device_destroy(cls, devt);
    err_class:
        class_destroy(cls);
    err_cdev:
        cdev_del(&cdev);
    err_unreg:
        unregister_chrdev_region(devt, 1);

    return ret;
}

static void __exit evl_gpio_exit(void)
{
    gpio_set_value(GPIO_LINE, 0);
    gpio_free(GPIO_LINE);
    device_destroy(cls, devt);
    class_destroy(cls);
    cdev_del(&cdev);
    unregister_chrdev_region(devt, 1);
    pr_info("%s removed\n", DEVICE_NAME);
}

static int drv_open(struct inode *inode, struct file *file)
{
    struct my_priv *priv;

    priv = kzalloc(sizeof(*priv), GFP_KERNEL);
    if (!priv)
        return -ENOMEM;
    evl_open_file(&priv->efile, file);
    file->private_data = priv;

    pr_info("%s open (OOB-enabled)\n", DEVICE_NAME);
    return 0;
}

static int drv_release(struct inode *inode, struct file *file)
{
    struct my_priv *priv = file->private_data;
    evl_release_file(&priv->efile);
    kfree(priv);

    pr_info("%s release\n", DEVICE_NAME);
    return 0;
}

static ssize_t drv_read(struct file *file, char __user *buf,
                        size_t len, loff_t *off)
{
    uint8_t val = gpio_get_value(GPIO_LINE);
    if (len && copy_to_user(buf, &val, 1))
        return -EFAULT;
    return 1;
}

static ssize_t drv_write(struct file *file, const char __user *buf,
                         size_t len, loff_t *off)
{
    char c;
    if (len < 1 || copy_from_user(&c, buf, 1))
        return -EFAULT;
    gpio_set_value(GPIO_LINE, (c == '1'));
    return len;
}

static long drv_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
    struct gpiohandle_data data;
    switch (cmd) {
    case GPIOHANDLE_SET_LINE_VALUES_IOCTL:
        if (copy_from_user(&data, (void __user *)arg, sizeof(data)))
            return -EFAULT;
        gpio_set_value(GPIO_LINE, data.values[0]);
        return 0;
    default:
        return -ENOTTY;
    }
}

static ssize_t drv_oob_read(struct file *file, char __user *buf, size_t len)
{
    return drv_read(file, buf, len, NULL);
}

static long drv_oob_ioctl(struct file *file,
                          unsigned int cmd, unsigned long arg)
{
    return drv_ioctl(file, cmd, arg);
}

module_init(evl_gpio_init);
module_exit(evl_gpio_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KRIVOKUCA ZORAN");
MODULE_DESCRIPTION("EVL GPIO driver for Raspberry Pi 4");
MODULE_VERSION("0.4");
