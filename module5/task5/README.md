# Netlink модуль

## Описание

Модуль ядра, регистрирующий netlink-сокет (`NETLINK_USER = 31`) и отвечающий на сообщения из userspace. Userspace-часть (`nl_user`) шлёт запрос, ядро (`nl_chardev.ko`) отвечает

## Исправления (nl_user.c)

1. Предупреждения при сборке nl_user:

```
nl_user.c:28:23: warning: implicit declaration of function 'getpid' [-Wimplicit-function-declaration]
   28 |     src_addr.nl_pid = getpid(); /* self pid */
      |                       ^~~~~~
nl_user.c:59:40: warning: format '%s' expects argument of type 'char *', but argument 2 has type 'void *' [-Wformat=]
   59 |     printf("Received message payload: %s\n", NLMSG_DATA(nlh));
      |                                       ~^
      |                                        |
      |                                        char *
      |                                       %p
nl_user.c:60:5: warning: implicit declaration of function 'close'; did you mean 'pclose'? [-Wimplicit-function-declaration]
   60 |     close(sock_fd);
      |     ^~~~~
      |     pclose
```

исправлены включением библиотеки <unistd.h> и явным приведением к char в 60 строке:

```
printf("Received message payload: %s\n", (char *)NLMSG_DATA(nlh));
```

2. void функция main приведена к типу int:

```
int main(void)
{
	...
	close(sock_fd);
    return 0;
}
```

3. Проверка recvmsg()

```
n = recvmsg(sock_fd, &msg, 0);
if (n < 0) {
    perror("recvmsg");
    free(nlh);
    close(sock_fd);
    return 1;
}
printf("Received message payload: %s\n", (char *)NLMSG_DATA(nlh));
```

Возврат игнорировался и при незагруженном модуле или ошибке в ядре printf печатал своё же исходящее сообщение из буфера

4. Проверки socket(), bind(), malloc(), sendmsg()

```
sock_fd = socket(PF_NETLINK, SOCK_RAW, NETLINK_USER);
if (sock_fd < 0) {
    perror("socket");
    return 1;
}
...
if (bind(sock_fd, (struct sockaddr *)&src_addr, sizeof(src_addr)) < 0) {
    perror("bind");
    close(sock_fd);
    return 1;
}
...
nlh = (struct nlmsghdr *)malloc(NLMSG_SPACE(MAX_PAYLOAD));
if (!nlh) {
    perror("malloc");
    close(sock_fd);
    return 1;
}
...
if (sendmsg(sock_fd, &msg, 0) < 0) {
    perror("sendmsg");
    free(nlh);
    close(sock_fd);
    return 1;
}
```

Все вызовы обернули в if для проверки выделения ресурсов

5. nlmsg_len ровно NLMSG_LENGTH(plen) вместо 1024 байт

```
const char *payload = "ty menya slyshish?";
size_t plen = strlen(payload) + 1;   /* +1 — включить '\0' */

nlh->nlmsg_len = NLMSG_LENGTH(plen);
...
memcpy(NLMSG_DATA(nlh), payload, plen);
```

Раньше слали 1024 байта, несмотря сколько из них полезных (nlmsg_len = NLMSG_SPACE(MAX_PAYLOAD)), в хвосте шел мусор, теперь длина = заголовок + plen

6. Явный nlmsg_type вместо нулевого

```
#define MY_NL_MSG 0x10 /* user message type (>= NLMSG_MIN_TYPE) */
...
nlh->nlmsg_type = MY_NL_MSG;
```

После memset поле nlmsg_type было 0, что формально NLMSG_NOOP, теперь явный пользовательский тип ≥ NLMSG_MIN_TYPE

## Исправления (nl_chardev.c)

1. strlen(msg) -> strlen(msg) + 1

```
const char *msg = "yadro uslyshalo tebya, zhdi otvet.. vot on";
...
msg_size = strlen(msg) + 1;   /* +1 — включить '\0' */
...
memcpy(nlmsg_data(nlh), msg, msg_size);
```

2. Проверка nlmsg_put()

```
nlh = nlmsg_put(skb_out, 0, 0, MY_NL_MSG, msg_size, 0);
if (!nlh) {
    pr_err("Failed to put nlmsghdr\n");
    nlmsg_free(skb_out);
    return;
}
```

nlmsg_put() возвращает NULL, если в skb_out недостаточно места под заголовок. Раньше возврат не проверялся, теперь при NULL - pr_err 

3. NLMSG_DONE в пользовательский тип MY_NL_MSG

```
#define MY_NL_MSG 0x10
...
nlh = nlmsg_put(skb_out, 0, 0, MY_NL_MSG, msg_size, 0);
```

как и в nl_user меняем тип на свой пользовательский а не NLMSG_DONE (он служебный и зарезервирован ядром)

4. return -10 в -ENOMEM

```
if (!nl_sk) {
    pr_alert("Error creating socket\n");
    return -ENOMEM;
}
```

-10 - магическое число без семантики. netlink_kernel_create возвращает NULL при нехватке памяти или конфликте протокола, корректнее вернуть -ENOMEM

5. int pid в u32, strncpy в memcpy

```
u32 pid;
...
pid = nlh->nlmsg_pid;
```

nlmsg_pid имеет тип u32, int даёт signed/unsigned warning и может «сломать» pid

6. netlink_kernel_release() с проверкой в hello_exit

```
static void __exit hello_exit(void)
{
    pr_info("exiting hello module\n");
    if (nl_sk)
        netlink_kernel_release(nl_sk);
}
```

7. printk(KERN_*) в pr_*, __FUNCTION__ в __func__

```
pr_info("Entering: %s\n", __func__);
...
pr_err("Failed to allocate new skb\n");
...
pr_alert("Error creating socket\n");
```

Поменяли устарвешие алиасы и принты на актуальные

8. struct netlink_kernel_cfg cfg теперь статичная

```
static struct netlink_kernel_cfg cfg = {
    .groups = 1,
    .input  = hello_nl_recv_msg,
};
```

Без static символ cfg экспортируется из модуля (виден в kallsyms), что не нужно

## Использование

### Сборка

nl_chardev (kernelspace):

![make k](make_k.PNG)

nl_user (userspace):

![make u](make_u.PNG)

### Подключение и проверка

![ins](ins.PNG)

![check](check.PNG)
