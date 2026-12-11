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
	{ 0xc181b7a4, "devm_request_threaded_irq" },
	{ 0x5b8a6215, "devm_kmalloc" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0x1afd92b1, "devm_input_allocate_device" },
	{ 0xc4160fea, "gpiod_to_irq" },
	{ 0x76feea89, "gpiod_get_value" },
	{ 0xcffcaf4c, "__platform_register_drivers" },
	{ 0x1ebd1ae3, "input_enable_softrepeat" },
	{ 0x4643239d, "input_register_device" },
	{ 0xc38c83b8, "mod_timer" },
	{ 0xdf237453, "timer_shutdown_sync" },
	{ 0xf97af95a, "input_event" },
	{ 0x526c3a6c, "jiffies" },
	{ 0x80533419, "devm_gpiod_get" },
	{ 0xf9ddb5d9, "timer_init_key" },
	{ 0xd16b30af, "platform_unregister_drivers" },
	{ 0x3ce4ca6f, "disable_irq" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,key");
MODULE_ALIAS("of:N*T*Clqf,keyC*");

MODULE_INFO(srcversion, "1BBF46763C2D8576179F3D5");
