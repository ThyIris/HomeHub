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
	{ 0x0b84d06c, "misc_deregister" },
	{ 0x5b8a6215, "devm_kmalloc" },
	{ 0x82565747, "gpiod_set_value" },
	{ 0x7f02188f, "__msecs_to_jiffies" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0x637493f3, "__wake_up" },
	{ 0xcffcaf4c, "__platform_register_drivers" },
	{ 0x3ec80fa0, "_raw_spin_unlock_bh" },
	{ 0xc38c83b8, "mod_timer" },
	{ 0x75cdd42a, "misc_register" },
	{ 0xdf237453, "timer_shutdown_sync" },
	{ 0x5bbe49f4, "__init_waitqueue_head" },
	{ 0x526c3a6c, "jiffies" },
	{ 0x80533419, "devm_gpiod_get" },
	{ 0xe7e4d52a, "_raw_spin_lock_bh" },
	{ 0xf9ddb5d9, "timer_init_key" },
	{ 0xd16b30af, "platform_unregister_drivers" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,beep");
MODULE_ALIAS("of:N*T*Clqf,beepC*");

MODULE_INFO(srcversion, "FA4EEF56A29625F1E8D52A5");
