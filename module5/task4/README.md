# Chardev модуль

## Описание

Символьный драйвер /dev/chardev для двустороннего обмена данными между userspace и ядром

major выделяется динамически (register_chrdev(0, ...)), узел создаётся через class_create + device_create.

Эксклюзивное открытие (atomic_cmpxchg) - второй процесс получает -EBUSY.

## Отличия от примера

1. Проверка device_create() в chardev_init

```
dev = device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
if (IS_ERR(dev)) {
    ret = PTR_ERR(dev);
    pr_alert("chardev: device_create failed: %d\n", ret);
    class_destroy(cls);
    unregister_chrdev(major, DEVICE_NAME);
    return ret;
}
```

Возврат игнорировался, при ошибке insmod рапортовал успех, /dev/chardev не появлялся, cls/major утекали

2. Проверка try_module_get() в device_open

```
if (!try_module_get(THIS_MODULE)) {
    atomic_set(&already_open, 0);
    return -ENODEV;
}
```

Теперь при отказе освобождается already_open (иначе вечный -EBUSY) и возврат -ENODEV

3. Проверка *offset < 0 в device_read

```
if (*offset < 0)
    return -EINVAL;

mutex_lock(&msg_lock);
if (*offset >= msg_len) {
    *offset = 0;
    mutex_unlock(&msg_lock);
    return 0;
}
```

*offset имеет знаковый тип loff_t, штатно он неотрицателен, но если появится .llseek или другой источник отрицательного offset, то приведение (size_t)*offset даст огромное число, msg_len - (size_t)*offset уйдёт в underflow, min() выберет length, и copy_to_user(buffer, msg + *offset, n) прочитает за пределами msg

4. Проверка возврата unregister_chrdev() в chardev_exit

```
ret = unregister_chrdev(major, DEVICE_NAME);
if (ret)
    pr_warn("chardev: unregister_chrdev returned %d\n", ret);
```

rmmod при refcount > 0 не вызовет exit, но если что-то пойдёт не так — будет видно в dmesg, а не проглочено молча

## Write

В исходном примере device_write был заглушкой, теперь echo "..." > /dev/chardev копирует данные из userspace в буфер ядра через copy_from_user(), ограничивает длину BUF_LEN - 1, сбрасывает *off, чтобы последующий read отдал новое содержимое с начала. Мьютекс защищает msg/msg_len от гонки между параллельными write/read

```
static ssize_t device_write(struct file *filp, const char __user *buff,
                            size_t len, loff_t *off)
{
    size_t to_copy;

    if (len == 0)
        return 0;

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
```

## Использование

### Сборка

warning-и отсутствуют

![make](make.PNG)

### Подключение, проверка и отключение

![ins](ins.PNG)

![check and rm](check.PNG)



