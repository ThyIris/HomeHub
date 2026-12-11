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
	{ 0x08877a06, "regmap_write" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0x92997ed8, "_printk" },
	{ 0x2ac0e02c, "__devm_regmap_init_i2c" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xe26d72f3, "i2c_register_driver" },
	{ 0x8e865d3c, "arm_delay_ops" },
	{ 0x828ce6bb, "mutex_lock" },
	{ 0x33d8822b, "__devm_iio_device_register" },
	{ 0xde4bf88b, "__mutex_init" },
	{ 0x37befc70, "jiffies_to_msecs" },
	{ 0xa31c5678, "devm_iio_device_alloc" },
	{ 0x526c3a6c, "jiffies" },
	{ 0xdcd1ffd4, "regmap_read" },
	{ 0x9618ede0, "mutex_unlock" },
	{ 0xaec3672b, "i2c_del_driver" },
	{ 0xf9a482f9, "msleep" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,ap3216c");
MODULE_ALIAS("of:N*T*Clqf,ap3216cC*");

MODULE_INFO(srcversion, "288B46D98A4C51A42C68971");
