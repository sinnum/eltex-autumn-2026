# Hello World модуль

## описание

при загрузке модуля он пишет в лог ядра dmesg сообщение "Hello world!", а при выгрузке "Cleaning up module."

точки входа модуля зарегистрированы макросами module_init(hello_init) и module_exit(hello_cleanup)

## ход работы

1. установлены необходимые заголовочные файлы (sudo apt-get install build-essential linux-headers-$(uname -r))
2. написан исходный код модуля (hello.c)
3. написан Makefile

в Ubuntu 22.04 по умолчанию стоит gcc11, а kbuild требует gcc12, так как ядро собрано им

поэтому был установлен gcc12, а в Makefile добавлено явное указание использовать его

сборка, добавление и отключение:

![сборка добавление и отключение](ins-rm.png)

наш модуль в списке lsmod:

![наш модуль в списке lsmod](lsmod.png)
