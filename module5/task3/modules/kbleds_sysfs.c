#include <linux/module.h>
#include <linux/printk.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/string.h>
#include <linux/tty.h>
#include <linux/kd.h>
#include <linux/vt.h>
#include <linux/console_struct.h>
#include <linux/vt_kern.h>
#include <linux/timer.h>

MODULE_DESCRIPTION("Blink keyboard LEDs with a mask via sysfs");
MODULE_LICENSE("GPL");

static struct kobject *example_kobject;
static struct timer_list my_timer;

static int  led_mask = 0;      // текущая маска (0-7) 
static bool blinking = false;  // таймер активно мигает
static int  phase    = 0;      // 0 -> mask, 1 -> 0 */

#define BLINK_DELAY   (HZ / 5)  // 200 ms
#define RESTORE_LEDS  0xFF

// tty активной VT-консоли (может быть NULL)
static struct tty_struct *get_active_tty(void)
{
    struct vc_data *vc = vc_cons[fg_console].d;
    if (!vc || !vc->port.tty)
        return NULL;
    return vc->port.tty;
}

// Отправить KDSETLED в драйвер активной консоли 
static void set_leds(int val)
{
    struct tty_struct *tty = get_active_tty();
    if (tty && tty->ops && tty->ops->ioctl)
        tty->ops->ioctl(tty, KDSETLED, val);
}

static void my_timer_func(struct timer_list *t)
{
    if (!blinking)
        return;

    set_leds(phase ? 0 : led_mask);
    phase = !phase;

    mod_timer(&my_timer, jiffies + BLINK_DELAY);
}

static ssize_t foo_show(struct kobject *kobj, struct kobj_attribute *attr,
                        char *buf)
{
    return sprintf(buf, "%d\n", led_mask);
}

static ssize_t foo_store(struct kobject *kobj, struct kobj_attribute *attr,
                         const char *buf, size_t count)
{
    int val;

    if (kstrtoint(buf, 10, &val) != 0)
        return -EINVAL;
    if (val < 0 || val > 7)
        return -EINVAL;

    led_mask = val;

    if (val == 0) {
        // остановить мигание и вернуть штатный режим 
        blinking = false;
        del_timer_sync(&my_timer);
        set_leds(RESTORE_LEDS);
    } else if (!blinking) {
        // запустить мигание 
        blinking = true;
        phase = 0;
        mod_timer(&my_timer, jiffies + BLINK_DELAY);
    }
    // если уже мигает - новый mask подхватится на следующем тике

    return count;
}

static struct kobj_attribute foo_attribute =
    __ATTR(test, 0660, foo_show, foo_store);

static int __init sys_init(void)
{
    int error;

    pr_info("kbleds_sysfs: loading\n");

    example_kobject = kobject_create_and_add("systest", kernel_kobj);
    if (!example_kobject)
        return -ENOMEM;

    error = sysfs_create_file(example_kobject, &foo_attribute.attr);
    if (error) {
        kobject_put(example_kobject);
        return error;
    }

    timer_setup(&my_timer, my_timer_func, 0);

    return 0;
}

static void __exit sys_exit(void)
{
    pr_info("kbleds_sysfs: unloading\n");

    blinking = false;
    del_timer_sync(&my_timer);
    set_leds(RESTORE_LEDS);

    kobject_put(example_kobject);
}

module_init(sys_init);
module_exit(sys_exit);
