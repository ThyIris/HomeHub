#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0xe3ec2f2b, "alloc_chrdev_region" },
	{ 0x5b8a6215, "devm_kmalloc" },
	{ 0xd6dc2ce7, "devm_serdev_device_open" },
	{ 0x6e6f9e70, "serdev_device_set_baudrate" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0x49970de8, "finish_wait" },
	{ 0x5c41b04f, "kill_fasync" },
	{ 0x40a3206f, "class_destroy" },
	{ 0x9e268e76, "serdev_device_set_flow_control" },
	{ 0x9d669763, "memcpy" },
	{ 0x647af474, "prepare_to_wait_event" },
	{ 0x637493f3, "__wake_up" },
	{ 0xe9a01df2, "serdev_device_set_parity" },
	{ 0x01000e51, "schedule" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x6c95be43, "cdev_add" },
	{ 0xfe487975, "init_wait_entry" },
	{ 0x6c115f09, "device_create" },
	{ 0x27d606e1, "class_create" },
	{ 0x828ce6bb, "mutex_lock" },
	{ 0x72a3663c, "fasync_helper" },
	{ 0xa8d5e3b3, "driver_unregister" },
	{ 0x47f45697, "serdev_device_write_wakeup" },
	{ 0xe061cd2b, "serdev_device_write" },
	{ 0xde4bf88b, "__mutex_init" },
	{ 0xcedc99af, "mutex_lock_interruptible" },
	{ 0x7b3458cd, "__serdev_device_driver_register" },
	{ 0x5f754e5a, "memset" },
	{ 0x5bbe49f4, "__init_waitqueue_head" },
	{ 0x0fd0f592, "mutex_trylock" },
	{ 0x51a910c0, "arm_copy_to_user" },
	{ 0x6091b333, "unregister_chrdev_region" },
	{ 0x9618ede0, "mutex_unlock" },
	{ 0xae353d77, "arm_copy_from_user" },
	{ 0x508163d6, "device_destroy" },
	{ 0x9d534b84, "cdev_init" },
	{ 0xae93fee3, "cdev_del" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,asppro");
MODULE_ALIAS("of:N*T*Clqf,aspproC*");

MODULE_INFO(srcversion, "6747FBB4DEE92E9EBFA6000");
