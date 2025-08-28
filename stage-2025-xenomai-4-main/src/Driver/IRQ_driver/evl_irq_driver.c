#include <linux/module.h>
#include <linux/init.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>      
#include <linux/irq_pipeline.h>   
#include <linux/err.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KRIVOKUCA ZORAN");
MODULE_DESCRIPTION("EVL OOB IRQ driver example");

#define DEFAULT_GPIO   529
static int gpio_nr = DEFAULT_GPIO;
module_param(gpio_nr, int, 0444);
MODULE_PARM_DESC(gpio_nr, "GPIO number to use");

static unsigned int irq_line;
static irqreturn_t evl_irq_handler(int irq, void *dev_id)
{
    pr_info("%s: Got IRQ on GPIO %d (line %u)\n",
            __func__, gpio_nr, irq);
    return IRQ_HANDLED;
}

static int __init evl_irq_init(void)
{
    int ret;
    ret = gpio_request(gpio_nr, KBUILD_MODNAME);
    if (ret) {
        if (ret == -EPROBE_DEFER) {
            pr_info("gpio_request(%d) returned -EPROBE_DEFER, will retry later\n", gpio_nr);
        } else {
            pr_err("gpio_request(%d) failed: %d\n", gpio_nr, ret);
        }
        return ret;
    }
    ret = gpio_direction_input(gpio_nr);
    if (ret) {
        pr_err("gpio_direction_input(%d) failed: %d\n", gpio_nr, ret);
        goto err_free_gpio;
    }
    irq_line = gpio_to_irq(gpio_nr);
    if (irq_line < 0) {
        pr_err("gpio_to_irq(%d) failed: %d\n", gpio_nr, irq_line);
        ret = irq_line;
        goto err_free_gpio;
    }
    irq_set_irq_type(irq_line, IRQF_TRIGGER_RISING);
    ret = request_irq(irq_line,
                      evl_irq_handler,
                      IRQF_TRIGGER_RISING | IRQF_OOB, // The flag IRQF_OOB is used to indicate that the handler is an out-of-band handler.
                      KBUILD_MODNAME,
                      NULL);
    if (ret) {
        pr_err("request_irq(%u) failed: %d\n", irq_line, ret);
        goto err_free_gpio;
    }
    pr_info("EVL IRQ driver loaded: GPIO %d → IRQ %u\n",
            gpio_nr, irq_line);
    return 0;

err_free_gpio:
    gpio_free(gpio_nr);
    return ret;
}

static void __exit evl_irq_exit(void)
{
    free_irq(irq_line, NULL);
    gpio_free(gpio_nr);
    pr_info("EVL IRQ driver unloaded\n");
}

module_init(evl_irq_init);
module_exit(evl_irq_exit);
