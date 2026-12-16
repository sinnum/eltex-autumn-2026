#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
 
static int len,temp; // было не static
static char *msg; // было не static
static const int N = 10; // не было, был хардкод
#define PROCCES "process"
 
static ssize_t read_proc(struct file *filp, char __user *buf, size_t count, loff_t *offp ) { // static
    if(count > temp) {
 		count = temp;
    }
 	if (copy_to_user(buf, msg, count))
    	return -EFAULT;
	temp -= count;
    if(count == 0)
 		temp = len;
    return count;
}
 
static ssize_t write_proc(struct file *filp, const char __user *buf,
                          size_t count, loff_t *offp)
{
    if (!msg)
        return -ENODEV;

    if (count > (size_t)N)
        return -EINVAL;

    if (count == 0)
        return 0;

    if (copy_from_user(msg, buf, count))
        return -EFAULT;

    len = count;
    temp = len;
    return count;
}
 
static const struct proc_ops proc_fops = {
 	proc_read: read_proc,
 	proc_write: write_proc,
};
 
static int create_new_proc_entry(void)
{
    msg = kmalloc(N, GFP_KERNEL);
    if (!msg) {
        pr_err("proc: kmalloc failed\n");
        return -ENOMEM;
    }

    if (!proc_create(PROCCES, 0, NULL, &proc_fops)) {
        pr_err("proc: failed to create /proc/%s\n", PROCCES);
        kfree(msg);
        msg = NULL;
        return -ENOMEM;
    }

    return 0;
}
 
static int proc_init (void) {
 	int ret;

    ret = create_new_proc_entry();
    if (ret) {
        pr_err("proc: failed to init, ret = %d\n", ret);
        return ret; 
    }
 	printk(KERN_INFO "proc module ins\n");
    return 0;
}
 
static void proc_cleanup(void) {
 	remove_proc_entry(PROCCES, NULL); // было "hello"
 	kfree(msg);
 	msg = NULL;
 	printk(KERN_INFO "Cleaning up module.\n");
}
 
MODULE_LICENSE("SNM_PROC_LICENSE");
MODULE_AUTHOR("Paluhin A.A.");

module_init(proc_init);
module_exit(proc_cleanup);
