# Описание

модуль ядра для обмена информацией с userspace через proc

# Ход работы

в исходный файл из https://pastebin.com/EfaYWKNL были внесены изменения (process.c):

1. изолированы переменные модуля

```
static int len,temp; // было не static
static char *msg; // было не stat
```
2. изолированы функции модуля

добавлен static ко всем функциям, что избавляет от 4 warning:

```
warning: no previous prototype for 'read_proc'
warning: no previous prototype for 'write_proc'
warning: no previous prototype for 'proc_init'
warning: no previous prototype for 'proc_cleanup'
```

3. устранен хардкод длины сообщения путём добавления константы N

```
static const int N = 10;
```

4. системные вызовы, выделения ресурсов и памяти обёрнуты в проверки

4.1

```
 		if (copy_to_user(buf, msg, count))
    		return -EFAULT;
		temp -= count;
```

copy_to_user возвращает число байт, которые не удалось скопировать, если оно не нулевой пробрасываем ошибку

4.2

```
if (copy_from_user(msg, buf, count)) 
 		return -EFAULT;
```
аналогично

4.3

```
if (count > (size_t)N) return -EINVAL;
```

count > N приведёт к переполнению буфера ядра

4.4

```
if (!msg) return -ENODEV;
```
проверяем msg на NULL

4.5 

```
 msg = kmalloc(N, GFP_KERNEL);
    if (!msg) {
        pr_err("proc: kmalloc failed\n");
        return -ENOMEM;
    }
```

в функции создания входа в proc первым ставим выделение памяти и добавляем проверку выделилась ли она

```
if (!proc_create(PROCCES, 0, NULL, &proc_fops)) {
        pr_err("proc: failed to create /proc/%s\n", PROCCES);
        kfree(msg);
        msg = NULL;
        return -ENOMEM;
    }
```
а также проверка на выделение ресурса

4.6

```
ret = create_new_proc_entry();
    if (ret) {
        pr_err("proc: failed to init, ret = %d\n", ret);
        return ret; 
    }
```

аналогичная проверка в init

5. добавлены выводы в лог dmesg при подключени и отключении модуля

init:

```
printk(KERN_INFO "proc module ins\n");
```

cleanup:

```
printk(KERN_INFO "Cleaning up module.\n");
```
6. Хардкод имени файла в proc заменен на define

```
#define PROCCES "process"
```

7. к объявлению буфера в аргументах добавлена __user аннотация
```
char __user *buf
```

т. к. это пользовательский указатель

8. в makefile явно указан компилятор CC=x86_64-linux-gnu-gcc-12, чтобы устранить даже этот warning

9. в исходном файле temp уменьшается до проверки результата, copy_to_user вернёт ошибку, temp уже изменён и состояние модуля испорчено, поэтому меняем порядок

```
 		if (copy_to_user(buf, msg, count))
    		return -EFAULT;
		temp -= count;
```

10. в write_proc добавлена проверка count чтобы избежать переполнения буфера:

```
 	if (!msg)
        return -ENODEV;
    if (count > (size_t)N)
        return -EINVAL;
```

# Сборка, подключение и проверка модуля

## Сборка и подключение

![подключение](ins.PNG)

## Проверка

![проверка](check.PNG)

попробуем записать сверх установленного лимита байтов N

![проверка2](check2.PNG)

благодаря добавленной проверке на длину сообщения, ядро вернуло ошибку -EINVAL и не перезаписало файл

посмотрим лог dmesg после отключения модуля:

![rm](rm.PNG)
