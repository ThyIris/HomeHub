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
	{ 0xc181b7a4, "devm_request_threaded_irq" },
	{ 0x5b8a6215, "devm_kmalloc" },
	{ 0x82565747, "gpiod_set_value" },
	{ 0xefd6cf06, "__aeabi_unwind_cpp_pr0" },
	{ 0x1d5b2084, "input_mt_report_slot_state" },
	{ 0x1afd92b1, "devm_input_allocate_device" },
	{ 0xc4160fea, "gpiod_to_irq" },
	{ 0x16ffd0a5, "input_unregister_device" },
	{ 0x92997ed8, "_printk" },
	{ 0x4643239d, "input_register_device" },
	{ 0x2ac0e02c, "__devm_regmap_init_i2c" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0xe26d72f3, "i2c_register_driver" },
	{ 0xb087e7b2, "input_mt_init_slots" },
	{ 0xefcb7611, "gpiod_direction_input" },
	{ 0xf97af95a, "input_event" },
	{ 0xe860f5a8, "input_set_abs_params" },
	{ 0x6a9682dc, "input_mt_report_pointer_emulation" },
	{ 0xdcd1ffd4, "regmap_read" },
	{ 0x80533419, "devm_gpiod_get" },
	{ 0xaee1c3de, "regmap_bulk_read" },
	{ 0xaec3672b, "i2c_del_driver" },
	{ 0xf9a482f9, "msleep" },
	{ 0xcd350c04, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Clqf,gt911");
MODULE_ALIAS("of:N*T*Clqf,gt911C*");

MODULE_INFO(srcversion, "404F31CB33B26752EB4FC87");
