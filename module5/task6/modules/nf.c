#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <linux/skbuff.h>
#include <linux/ip.h>
#include <linux/inet.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/spinlock.h>
#include <linux/capability.h>
#include <linux/string.h>
#include <net/net_namespace.h>

MODULE_AUTHOR("sinnnum");
MODULE_DESCRIPTION("Outgoing IPv4 packet filter");
MODULE_LICENSE("GPL");

#define PROC_NAME "nf_blacklist"
#define MAX_IPS 256
#define BUFFER_SIZE 64

/* Структура для регистрации обработчика Netfilter */
static struct nf_hook_ops nfout;

/* Файл в /proc */
static struct proc_dir_entry *proc_entry;

/* Массив заблокированных IP-адресов */
static __be32 blacklist[MAX_IPS];

/* Текущее количество адресов */
static unsigned int ip_count = 0;

/* Блокировка для защиты массива */
static DEFINE_SPINLOCK(blacklist_lock);


/* Поиск IP-адреса в черном списке.
 * Вызывается только при установленной блокировке.
 */
static int find_ip(__be32 ip)
{
    unsigned int i;

    for (i = 0; i < ip_count; i++)
    {
        if (blacklist[i] == ip)
            return i;
    }

    return -1;
}


/* Добавление IP-адреса */
static int add_ip(__be32 ip)
{
    int ret = 0;

    spin_lock_bh(&blacklist_lock);

    /* Проверяем, существует ли уже адрес */
    if (find_ip(ip) >= 0)
    {
        ret = -EEXIST;
        goto out;
    }

    /* Проверяем наличие свободного места */
    if (ip_count >= MAX_IPS)
    {
        ret = -ENOSPC;
        goto out;
    }

    blacklist[ip_count] = ip;
    ip_count++;

out:
    spin_unlock_bh(&blacklist_lock);

    return ret;
}


/* Удаление IP-адреса */
static int delete_ip(__be32 ip)
{
    int index;
    unsigned int i;
    int ret = 0;

    spin_lock_bh(&blacklist_lock);

    index = find_ip(ip);

    /* Проверяем наличие адреса */
    if (index < 0)
    {
        ret = -ENOENT;
        goto out;
    }

    /* Сдвигаем оставшиеся элементы массива */
    for (i = index; i + 1 < ip_count; i++)
    {
        blacklist[i] = blacklist[i + 1];
    }

    ip_count--;
    blacklist[ip_count] = 0;

out:
    spin_unlock_bh(&blacklist_lock);

    return ret;
}


/* Обработчик исходящих пакетов */
static unsigned int hook_func_out(
    void *priv,
    struct sk_buff *skb,
    const struct nf_hook_state *state)
{
    struct iphdr ip_buffer;
    const struct iphdr *ip_header;
    int index;

    /* Проверка указателя на пакет */
    if (!skb)
        return NF_DROP;

    /* Безопасно получаем IP-заголовок */
    ip_header = skb_header_pointer(
        skb,
        skb_network_offset(skb),
        sizeof(ip_buffer),
        &ip_buffer
    );

    /* Проверяем корректность заголовка */
    if (!ip_header)
        return NF_DROP;

    if (ip_header->version != 4 || ip_header->ihl < 5)
        return NF_DROP;

    /* Проверяем адрес назначения */
    spin_lock_bh(&blacklist_lock);

    index = find_ip(ip_header->daddr);

    spin_unlock_bh(&blacklist_lock);

    /* Если адрес найден, блокируем пакет */
    if (index >= 0)
        return NF_DROP;

    /* Иначе разрешаем отправку */
    return NF_ACCEPT;
}


/* Вывод содержимого черного списка */
static int blacklist_show(struct seq_file *m, void *v)
{
    unsigned int i;

    spin_lock_bh(&blacklist_lock);

    for (i = 0; i < ip_count; i++)
    {
        seq_printf(m, "%pI4\n", &blacklist[i]);

        /* При переполнении seq_file повторит вывод
         * с увеличенным буфером.
         */
        if (seq_has_overflowed(m))
            break;
    }

    spin_unlock_bh(&blacklist_lock);

    return 0;
}


/* Открытие файла /proc/nf_blacklist */
static int blacklist_open(struct inode *inode,
                          struct file *file)
{
    int ret;

    ret = single_open(file, blacklist_show, NULL);

    if (ret < 0)
    {
        printk(KERN_ERR "nf: single_open failed: %d\n", ret);
        return ret;
    }

    return 0;
}


/* Обработка команд добавления и удаления */
static ssize_t blacklist_write(
    struct file *file,
    const char __user *user_buffer,
    size_t count,
    loff_t *offset)
{
    char buffer[BUFFER_SIZE];
    char *command;
    char *ip_string;
    const char *end;
    __be32 ip;
    int ret;
    bool add;

    /* Проверка прав пользователя */
    if (!capable(CAP_NET_ADMIN))
        return -EPERM;

    /* Проверка размера входных данных */
    if (count == 0)
        return -EINVAL;

    if (count >= BUFFER_SIZE)
        return -E2BIG;

    /* Копирование данных из пользовательского пространства */
    if (copy_from_user(buffer, user_buffer, count) != 0)
        return -EFAULT;

    /* Проверка на встроенные нулевые символы */
    if (memchr(buffer, '\0', count))
        return -EINVAL;

    buffer[count] = '\0';

    /* Удаляем пробелы по краям и символ перевода строки */
    command = strim(buffer);

    /* Определяем команду */
    if (strncmp(command, "add ", 4) == 0)
    {
        add = true;
    }
    else if (strncmp(command, "del ", 4) == 0)
    {
        add = false;
    }
    else
    {
        return -EINVAL;
    }

    /* Получаем строку с IP-адресом */
    ip_string = skip_spaces(command + 4);

    if (*ip_string == '\0')
        return -EINVAL;

    /* Проверяем и преобразуем IPv4-адрес */
    if (!in4_pton(ip_string, -1, (u8 *)&ip, '\0', &end))
        return -EINVAL;

    /* Проверяем отсутствие лишних символов */
    if (*end != '\0')
        return -EINVAL;

    /* Выполняем выбранную команду */
    if (add)
        ret = add_ip(ip);
    else
        ret = delete_ip(ip);

    /* Проверяем результат выполнения */
    if (ret < 0)
        return ret;

    if (add)
    {
        printk(KERN_INFO "nf: IP %pI4 added\n", &ip);
    }
    else
    {
        printk(KERN_INFO "nf: IP %pI4 deleted\n", &ip);
    }

    return count;
}


/* Операции с файлом /proc/nf_blacklist */

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)

static const struct proc_ops blacklist_ops =
{
    .proc_open    = blacklist_open,
    .proc_read    = seq_read,
    .proc_write   = blacklist_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

#else

static const struct file_operations blacklist_ops =
{
    .owner   = THIS_MODULE,
    .open    = blacklist_open,
    .read    = seq_read,
    .write   = blacklist_write,
    .llseek  = seq_lseek,
    .release = single_release,
};

#endif


/* Инициализация модуля */
static int __init init_main(void)
{
    int ret;

    /* Настройка обработчика Netfilter */
    nfout.hook = hook_func_out;
    nfout.hooknum = NF_INET_LOCAL_OUT;
    nfout.pf = PF_INET;
    nfout.priority = NF_IP_PRI_LAST;

    /* Регистрация обработчика */
    ret = nf_register_net_hook(&init_net, &nfout);

    if (ret < 0)
    {
        printk(KERN_ERR
               "nf: hook registration failed: %d\n", ret);

        return ret;
    }

    /* Создание файла в /proc */
    proc_entry = proc_create(
        PROC_NAME,
        0600,
        NULL,
        &blacklist_ops
    );

    if (!proc_entry)
    {
        printk(KERN_ERR
               "nf: failed to create /proc/%s\n", PROC_NAME);

        /* Освобождаем ранее зарегистрированный обработчик */
        nf_unregister_net_hook(&init_net, &nfout);

        return -ENOMEM;
    }

    printk(KERN_INFO "nf: module loaded\n");

    return 0;
}


/* Выгрузка модуля */
static void __exit cleanup_main(void)
{
    /* Удаление файла из /proc */
    proc_remove(proc_entry);

    /* Удаление обработчика Netfilter */
    nf_unregister_net_hook(&init_net, &nfout);

    printk(KERN_INFO "nf: module unloaded\n");
}


module_init(init_main);
module_exit(cleanup_main);
