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
	{ 0xc37335b0, "complete" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0x870d5a1c, "__init_swait_queue_head" },
	{ 0xc4160fea, "gpiod_to_irq" },
	{ 0xfe476039, "ktime_get_resolution_ns" },
	{ 0xfcec0987, "enable_irq" },
	{ 0xc3055d20, "usleep_range_state" },
	{ 0x76feea89, "gpiod_get_value" },
	{ 0xcffcaf4c, "__platform_register_drivers" },
	{ 0x92997ed8, "_printk" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x8e865d3c, "arm_delay_ops" },
	{ 0xefcb7611, "gpiod_direction_input" },
	{ 0x828ce6bb, "mutex_lock" },
	{ 0x33d8822b, "__devm_iio_device_register" },
	{ 0xde4bf88b, "__mutex_init" },
	{ 0xa31c5678, "devm_iio_device_alloc" },
	{ 0x5f754e5a, "memset" },
	{ 0x9618ede0, "mutex_unlock" },
	{ 0x03fba701, "wait_for_completion_killable_timeout" },
	{ 0x80533419, "devm_gpiod_get" },
	{ 0x0e774d25, "gpiod_direction_output" },
	{ 0xd16b30af, "platform_unregister_drivers" },
	{ 0xc4f0da12, "ktime_get_with_offset" },
	{ 0x3ce4ca6f, "disable_irq" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,dht11");
MODULE_ALIAS("of:N*T*Clqf,dht11C*");

MODULE_INFO(srcversion, "A503CE44214896183C589A3");
