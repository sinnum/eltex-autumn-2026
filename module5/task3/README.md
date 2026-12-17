# Описание

Модуль ядра Linux, который мигает светодиодами клавиатуры (NumLock, CapsLock, ScrollLock). Управление миганием и выбором светодиодов через sysfs, пользователь пишет в файл число, интерпретируемое как битовая маска LED,модуль запускает/останавливает мигание

## Состояния

0 - 000 - остановить мигание

1 - 001 - scrolllock

2 - 010 - numlock

3 - 011 - scrolllock + numlock

4 - 100 - capslock

5 - 101 - capslock + scrolllock

6 - 110 - capslock + numlock

7 - 111 - все диоды

## Функции

```
get_active_tty()
```

Возвращает struct tty_struct * активной виртуальной консоли. Используется, чтобы на каждом тике адресовать LED-команду именно в текущую консоль

-----------

```
set_leds(int val)
```

отправляет KDSETLED(val) в tty->ops->ioctl активной консоли

-----------

```
my_timer_func(struct timer_list *t)
```

колбэк таймера: вызывает set_leds(phase ? 0 : led_mask), инвертирует phase, перевзводит таймер через mod_timer

-----------

```
foo_show(...)
```

Обработчик чтения файла /sys/kernel/systest/test. Возвращает текущую маску led_mask в текстовом виде

-----------

```
foo_store(...)
```

Обработчик записи в /sys/kernel/systest/test. Парсит целое через kstrtoint, проверяет диапазон 0-7. При 0 останавливает мигание и возвращает LEDs в штатный режим, при 1-7 запускает мигание (если ещё не запущено) или обновляет маску на лету

Возвращает count при успехе или -EINVAL при неверном вводе.

-----------

```
sys_init(void) (__init)
sys_exit(void) (__exit)
```

Точки входа модуля

sys_init создаёт kobject + sysfs-файл, инициализирует таймер

sys_exit - del_timer_sync, KDSETLED(0xFF), kobject_put

## Сборка/Запуск/Отключение
под root:

```
make
insmod kbleds_sysfs.ko
echo 6 | tee /sys/kernel/systest/test
rmmod kbleds_sysfs
```

# Ход работы

В примере фазы мигания изначально зависели от текущего состояния переключателей, теперь фазы сделаны led_mask <-> 0, чтобы LEDs принудительно гасли в «выключенной» фазе и мигание было детерминированным, независимо от того, какие переключатели включены на клавиатуре

Для капса не был привязан тригер поэтому привязали:

```
root@ns1:/home/vboxuser/Eltex2/m5/test/modules# echo kbd-capslock | sudo tee /sys/class/leds/input2::capslock/trigger
```
## Подключение и запуск

![подключение и тесты](ins.PNG)

При помощи evtest убедимся что на леды уходит сигнал:

```
Event: time 1797530112.701255, -------------- SYN_REPORT ------------
Event: time 1797530112.701255, type 17 (EV_LED), code 1 (LED_CAPSL), value 1
Event: time 1797530112.701255, type 17 (EV_LED), code 2 (LED_SCROLLL), value 0
Event: time 1797530112.701255, type 17 (EV_LED), code 0 (LED_NUML), value 0
Event: time 1797530112.701255, type 17 (EV_LED), code 1 (LED_CAPSL), value 0
Event: time 1797530112.701255, type 17 (EV_LED), code 2 (LED_SCROLLL), value 1
Event: time 1797530112.701255, type 17 (EV_LED), code 0 (LED_NUML), value 1
Event: time 1797530112.701255, type 17 (EV_LED), code 1 (LED_CAPSL), value 1
Event: time 1797530112.701255, type 17 (EV_LED), code 2 (LED_SCROLLL), value 0
```
видно, что при маске 7 события приходят для всех трёх LEDs: LED_NUML, LED_CAPSL, LED_SCROLLL


## Отключение:

![отключение](rm.PNG)
