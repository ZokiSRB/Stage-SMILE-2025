To test the application you simply need to insmod it and check dmesg to see the periodic message shown.
Also you can also type evl ps -l to see the kernel thread infomration (priority,status...) and if everything is fine.
You can also check /dev/evl/hello_task and /sys/class/thread/hello_task/